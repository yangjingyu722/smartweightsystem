import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    color: "transparent"

    // 动态数据
    property real todaySales: 0.0
    property int todayOrders: 0
    property int todayAlarms: 0
    property string peakHour: "--"
    property real interceptedLoss: 0.0
    property var hourlyData: []
    property var dailyData: []
    property var salesRanking: []
    property var aiAdvice: ({})

    // 饼状图时段分组数据（由 hourlyData 计算）
    property var pieSegments: []

    Component.onCompleted: refreshAll()

    function refreshAll() {
        refreshStats()
        refreshCharts()
        refreshAIAdvice()
    }

    function refreshStats() {
        if (!asyncDbReader) return
        // 使用 MQTT 已同步的统计数据
        if (mqttClient) {
            todaySales = mqttClient.todaySales
            todayOrders = mqttClient.todayOrders
            todayAlarms = mqttClient.todayAlarms
        }

        // 异步加载小时数据（用于客流高峰和饼状图）
        var todayStr = new Date().toISOString().slice(0, 10)
        asyncDbReader.fetchHourlySales(todayStr)
        asyncDbReader.fetchSalesRanking(todayStr, 10)
        // 异步获取真实拦截损失
        asyncDbReader.fetchInterceptedLoss(todayStr)
    }

    function refreshCharts() {
        if (!asyncDbReader) return
        // 异步加载图表数据，避免阻塞 UI
        var todayStr = new Date().toISOString().slice(0, 10)
        asyncDbReader.fetchHourlySales(todayStr)
        asyncDbReader.fetchDailySales(7)
    }

    // 将小时数据分组为饼状图时段
    function computePieSegments(data) {
        // 时段定义: 上午(8-11), 中午(12-13), 下午(14-17), 晚间(18-20)
        var segments = [
            { label: qsTr("上午 8-12时"), count: 0, color: "#00E5FF" },
            { label: qsTr("中午 12-14时"), count: 0, color: "#F59E0B" },
            { label: qsTr("下午 14-18时"), count: 0, color: "#10B981" },
            { label: qsTr("晚间 18-20时"), count: 0, color: "#8B5CF6" }
        ]
        for (var i = 0; i < data.length; i++) {
            var h = parseInt(data[i].hour !== undefined ? data[i].hour : data[i].hr)
            var cnt = data[i].order_count || data[i].cnt || 0
            if (h >= 8 && h <= 11) segments[0].count += cnt
            else if (h >= 12 && h <= 13) segments[1].count += cnt
            else if (h >= 14 && h <= 17) segments[2].count += cnt
            else if (h >= 18 && h <= 20) segments[3].count += cnt
        }
        return segments
    }

    // 异步结果接收
    Connections {
        target: asyncDbReader
        function onHourlySalesResult(data) {
            root.hourlyData = data
            // 计算饼状图分组
            root.pieSegments = root.computePieSegments(data)
            // 从小时数据中找客流高峰
            var maxCount = 0
            var maxHour = -1
            for (var i = 0; i < data.length; i++) {
                var h = data[i]
                if (h.order_count > maxCount) {
                    maxCount = h.order_count
                    maxHour = h.hour
                }
            }
            root.peakHour = maxHour >= 0 ? (maxHour + ":00 - " + (maxHour + 1) + ":00") : "--"
        }
        function onDailySalesResult(data) {
            root.dailyData = data
        }
        function onSalesRankingResult(data) {
            root.salesRanking = data
        }
        function onInterceptedLossResult(loss) {
            root.interceptedLoss = loss
        }
    }

    function refreshAIAdvice() {
        if (!cloudService) return

        var storeData = {}
        storeData["sales_amount"] = todaySales
        storeData["order_count"] = todayOrders
        storeData["alarm_count"] = todayAlarms
        storeData["peak_hour"] = peakHour

        if (envService) {
            storeData["temperature"] = envService.temperature
            storeData["humidity"] = envService.humidity
        }

        if (cloudService.connected) {
            cloudService.analyzeStoreData(storeData)
        } else {
            aiAdvice = cloudService.getDefaultAdvice()
        }
    }

    // 监听云端建议返回
    Connections {
        target: cloudService
        function onAdviceReceived(advice) {
            aiAdvice = advice
        }
    }

    // 监听统计数据更新（来自 MQTT 心跳同步）
    Connections {
        target: mqttClient
        function onStatsUpdated() {
            todaySales = mqttClient.todaySales
            todayOrders = mqttClient.todayOrders
            todayAlarms = mqttClient.todayAlarms
            // 拦截损失由 AsyncDbReader 异步获取，此处不重复计算
            var todayStr = new Date().toISOString().slice(0, 10)
            if (asyncDbReader) asyncDbReader.fetchInterceptedLoss(todayStr)
        }
    }

    // 定时刷新（60秒）
    Timer {
        interval: 60000; running: true; repeat: true
        onTriggered: refreshAll()
    }

    // 可滚动容器
    ScrollView {
        anchors.fill: parent
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: parent.width
            spacing: 20

        // 统计卡片
        RowLayout {
            Layout.fillWidth: true; spacing: 20
            Repeater {
                model: ListModel {
                    ListElement { title: qsTr("今日营业额"); val: "¥ 0.00"; clr: "#00E5FF" }
                    ListElement { title: qsTr("拦截损失 (防损)"); val: "¥ 0.00"; clr: "#10B981" }
                    ListElement { title: qsTr("客流高峰时段"); val: "--"; clr: "#F59E0B" }
                }
                delegate: Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 130
                    radius: 12; color: window.theme.panelBg
                    border.color: window.theme.borderColor; border.width: 1
                    ColumnLayout {
                        anchors.centerIn: parent; spacing: 8
                        Label { text: model.title; font.pixelSize: 14; color: window.theme.textSub; Layout.alignment: Qt.AlignHCenter }
                        Label {
                            text: {
                                if (index === 0) return "¥ " + root.todaySales.toFixed(2)
                                if (index === 1) return "¥ " + root.interceptedLoss.toFixed(0)
                                if (index === 2) return root.peakHour
                                return model.val
                            }
                            font.pixelSize: 36; font.bold: true; color: model.clr
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }
        }

        // 两列图表
        RowLayout {
            Layout.fillWidth: true; Layout.preferredHeight: 320; spacing: 20

            // 客流时段（Canvas饼状图）
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true
                radius: 12; color: window.theme.panelBg
                border.color: window.theme.borderColor; border.width: 1

                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 16; spacing: 12
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: qsTr("客流时段统计"); font.pixelSize: 16; font.bold: true; color: window.theme.primaryColor }
                        Item { Layout.fillWidth: true }
                        Label { text: qsTr("今日订单: ") + root.todayOrders; font.pixelSize: 12; color: window.theme.textMuted }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    // 饼状图 + 图例
                    RowLayout {
                        Layout.fillWidth: true; Layout.fillHeight: true; spacing: 16

                        // 饼图 Canvas
                        Canvas {
                            id: pieCanvas
                            Layout.fillHeight: true
                            Layout.preferredWidth: pieCanvas.height > 0 ? pieCanvas.height : 200
                            property var segments: root.pieSegments
                            property color textColor: "#CBD5E1"

                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.reset()
                                var w = width, h = height
                                if (w <= 0 || h <= 0) return

                                var cx = w / 2, cy = h / 2
                                var radius = Math.min(w, h) / 2 - 10
                                if (radius < 10) return

                                var segs = segments
                                var total = 0
                                for (var i = 0; i < segs.length; i++) total += segs[i].count

                                if (total === 0) {
                                    // 空状态
                                    ctx.beginPath()
                                    ctx.arc(cx, cy, radius, 0, Math.PI * 2)
                                    ctx.strokeStyle = window.theme.borderColor
                                    ctx.lineWidth = 2
                                    ctx.stroke()
                                    ctx.fillStyle = textColor
                                    ctx.font = "13px sans-serif"
                                    ctx.textAlign = "center"
                                    ctx.fillText(qsTr("暂无数据"), cx, cy + 4)
                                    return
                                }

                                // 绘制饼图
                                var startAngle = -Math.PI / 2
                                for (var i = 0; i < segs.length; i++) {
                                    if (segs[i].count === 0) continue
                                    var angle = (segs[i].count / total) * Math.PI * 2
                                    var endAngle = startAngle + angle

                                    ctx.beginPath()
                                    ctx.moveTo(cx, cy)
                                    ctx.arc(cx, cy, radius, startAngle, endAngle)
                                    ctx.closePath()

                                    // 渐变填充
                                    var grad = ctx.createRadialGradient(cx, cy, radius * 0.3, cx, cy, radius)
                                    grad.addColorStop(0, segs[i].color)
                                    grad.addColorStop(1, Qt.rgba(
                                        parseInt(segs[i].color.substring(1, 3), 16) / 255 * 0.7,
                                        parseInt(segs[i].color.substring(3, 5), 16) / 255 * 0.7,
                                        parseInt(segs[i].color.substring(5, 7), 16) / 255 * 0.7,
                                        1.0
                                    ))
                                    ctx.fillStyle = grad
                                    ctx.fill()
                                    ctx.strokeStyle = window.theme.panelBg
                                    ctx.lineWidth = 2
                                    ctx.stroke()

                                    startAngle = endAngle
                                }

                                // 中心圆（环形效果）
                                ctx.beginPath()
                                ctx.arc(cx, cy, radius * 0.55, 0, Math.PI * 2)
                                ctx.fillStyle = window.theme.panelBg
                                ctx.fill()

                                // 中心文字
                                ctx.fillStyle = textColor
                                ctx.font = "bold 22px sans-serif"
                                ctx.textAlign = "center"
                                ctx.fillText(total, cx, cy - 2)
                                ctx.font = "11px sans-serif"
                                ctx.fillText(qsTr("总订单"), cx, cy + 18)
                            }
                            onSegmentsChanged: requestPaint()
                            onWidthChanged: requestPaint()
                            onHeightChanged: requestPaint()
                            Connections { target: root; function onPieSegmentsChanged() { pieCanvas.requestPaint() } }
                        }

                        // 图例列表
                        ColumnLayout {
                            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 10
                            Layout.alignment: Qt.AlignVCenter

                            Repeater {
                                model: root.pieSegments
                                delegate: RowLayout {
                                    Layout.fillWidth: true; spacing: 8
                                    Rectangle {
                                        width: 14; height: 14; radius: 3
                                        color: modelData.color
                                    }
                                    Label {
                                        text: modelData.label
                                        font.pixelSize: 12; color: window.theme.textSub
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: modelData.count + qsTr(" 笔")
                                        font.pixelSize: 12; font.bold: true
                                        color: window.theme.textMain
                                        Layout.preferredWidth: 50
                                        horizontalAlignment: Text.AlignRight
                                    }
                                    Label {
                                        text: {
                                            var total = 0
                                            for (var i = 0; i < root.pieSegments.length; i++)
                                                total += root.pieSegments[i].count
                                            return total > 0 ? Math.round(modelData.count / total * 100) + "%" : "0%"
                                        }
                                        font.pixelSize: 11; color: window.theme.textMuted
                                        Layout.preferredWidth: 40
                                        horizontalAlignment: Text.AlignRight
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }
                        }
                    }
                }
            }

            // 7日趋势（Canvas折线图）
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true
                radius: 12; color: window.theme.panelBg
                border.color: window.theme.borderColor; border.width: 1

                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 16; spacing: 12
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: qsTr("近7日销售趋势"); font.pixelSize: 16; font.bold: true; color: window.theme.primaryColor }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: {
                                var total = 0
                                for (var i = 0; i < root.dailyData.length; i++)
                                    total += parseFloat(root.dailyData[i].total_amount || 0)
                                return qsTr("7日总额: ¥") + total.toFixed(0)
                            }
                            font.pixelSize: 12; color: window.theme.textMuted
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    Canvas {
                        id: dailyCanvas
                        Layout.fillWidth: true; Layout.fillHeight: true
                        property var data: root.dailyData.length > 0 ? root.dailyData : root.defaultDailyModel
                        property color lineColor: "#10B981"
                        property color fillColor: Qt.rgba(0.06, 0.72, 0.51, 0.3)
                        property color gridColor: window.theme.borderColor
                        property color textColor: "#CBD5E1"

                        onPaint: {
                            var ctx = getContext("2d")
                            ctx.reset()
                            var w = width, h = height
                            if (w <= 0 || h <= 0) return

                            var d = data
                            if (!d || d.length === 0) return

                            var maxVal = 1
                            for (var i = 0; i < d.length; i++) {
                                var v = parseFloat(d[i].total_amount || d[i].amt || 0)
                                if (v > maxVal) maxVal = v
                            }
                            maxVal = maxVal * 1.15
                            if (maxVal < 10) maxVal = 10

                            var padL = 50, padR = 12, padT = 8, padB = 28
                            var chartW = w - padL - padR
                            var chartH = h - padT - padB
                            var stepX = d.length > 1 ? chartW / (d.length - 1) : chartW

                            // 网格线
                            ctx.strokeStyle = gridColor; ctx.lineWidth = 0.5
                            for (var g = 0; g <= 4; g++) {
                                var gy = padT + chartH * (1 - g / 4)
                                ctx.beginPath(); ctx.moveTo(padL, gy); ctx.lineTo(w - padR, gy); ctx.stroke()
                                ctx.fillStyle = textColor; ctx.font = "10px sans-serif"; ctx.textAlign = "right"
                                ctx.fillText("¥" + Math.round(maxVal * g / 4), padL - 4, gy + 3)
                            }

                            // 计算点
                            var points = []
                            for (var i = 0; i < d.length; i++) {
                                var val = parseFloat(d[i].total_amount || d[i].amt || 0)
                                var x = padL + i * stepX
                                var y = padT + chartH * (1 - val / maxVal)
                                points.push({x: x, y: y, val: val, date: d[i].date || "", day: d[i].day || ""})
                            }

                            // 填充区域
                            if (points.length > 1) {
                                ctx.beginPath()
                                ctx.moveTo(points[0].x, padT + chartH)
                                for (var i = 0; i < points.length; i++) {
                                    ctx.lineTo(points[i].x, points[i].y)
                                }
                                ctx.lineTo(points[points.length - 1].x, padT + chartH)
                                ctx.closePath()
                                var grad = ctx.createLinearGradient(0, padT, 0, padT + chartH)
                                grad.addColorStop(0, fillColor)
                                grad.addColorStop(1, "transparent")
                                ctx.fillStyle = grad; ctx.fill()
                            }

                            // 折线
                            if (points.length > 1) {
                                ctx.beginPath()
                                ctx.moveTo(points[0].x, points[0].y)
                                for (var i = 1; i < points.length; i++) {
                                    ctx.lineTo(points[i].x, points[i].y)
                                }
                                ctx.strokeStyle = lineColor; ctx.lineWidth = 2.5; ctx.stroke()
                            }

                            // 数据点 + 标签
                            for (var i = 0; i < points.length; i++) {
                                ctx.beginPath()
                                ctx.arc(points[i].x, points[i].y, 4, 0, Math.PI * 2)
                                ctx.fillStyle = lineColor; ctx.fill()
                                ctx.strokeStyle = "#FFFFFF"; ctx.lineWidth = 1.5; ctx.stroke()

                                ctx.fillStyle = textColor; ctx.font = "bold 10px sans-serif"; ctx.textAlign = "center"
                                ctx.fillText("¥" + Math.round(points[i].val), points[i].x, points[i].y - 10)

                                // X轴标签
                                var label = ""
                                if (points[i].date) {
                                    var parts = points[i].date.split("-")
                                    if (parts.length >= 3) {
                                        label = parts[1] + "/" + parts[2]
                                    } else {
                                        label = points[i].date
                                    }
                                } else if (points[i].day) {
                                    label = points[i].day
                                }
                                ctx.fillStyle = textColor; ctx.font = "11px sans-serif"
                                ctx.fillText(label, points[i].x, h - 4)
                            }
                        }
                        onDataChanged: requestPaint()
                        onWidthChanged: requestPaint()
                        onHeightChanged: requestPaint()
                        Connections { target: root; function onDailyDataChanged() { dailyCanvas.requestPaint() } }
                    }
                }
            }
        }

        // 今日销售排行榜
        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 220
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("今日热销商品排行")
                        font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: qsTr("TOP 10")
                        font.pixelSize: 13; color: window.theme.textMuted
                    }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                // 排行榜列表
                ListView {
                    id: rankingListView
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: root.salesRanking
                    spacing: 4

                    // 空状态
                    Label {
                        anchors.centerIn: parent
                        text: qsTr("暂无销售数据")
                        font.pixelSize: 14; color: window.theme.textMuted
                        visible: root.salesRanking.length === 0
                    }

                    delegate: Rectangle {
                        width: rankingListView.width; height: 36; radius: 6
                        color: index % 2 === 0 ? window.theme.inputBg : "transparent"

                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 8

                            // 排名
                            Rectangle {
                                width: 28; height: 28; radius: 14
                                color: index < 3 ? (index === 0 ? "#FFD700" : index === 1 ? "#C0C0C0" : "#CD7F32") : window.theme.borderColor
                                Label {
                                    anchors.centerIn: parent
                                    text: (index + 1)
                                    font.pixelSize: 14; font.bold: true
                                    color: index < 3 ? "#1a1a1a" : window.theme.textMain
                                }
                            }

                            Label {
                                text: modelData.goods_name || qsTr("未知商品")
                                font.pixelSize: 14; color: window.theme.textMain
                                Layout.fillWidth: true; elide: Text.ElideRight
                            }
                            Label {
                                text: (modelData.order_count || modelData.count || 0) + qsTr(" 笔")
                                font.pixelSize: 12; color: window.theme.textSub
                                Layout.preferredWidth: 60
                            }
                            Label {
                                text: "¥ " + (parseFloat(modelData.total_amount || modelData.total) || 0).toFixed(2)
                                font.pixelSize: 14; font.bold: true; color: window.theme.primaryColor
                                Layout.preferredWidth: 100; horizontalAlignment: Text.AlignRight
                            }
                        }
                    }
                }
            }
        }

        // AI 建议
        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 280
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("云端大模型经营决策建议 (MQTT 同步)")
                        font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle {
                        width: 80; height: 24; radius: 12
                        color: cloudService && cloudService.connected ? window.theme.successBg : window.theme.warningBg
                        Label {
                            anchors.centerIn: parent
                            text: cloudService && cloudService.connected ? qsTr("云端在线") : qsTr("离线模式")
                            font.pixelSize: 11; font.bold: true
                            color: cloudService && cloudService.connected ? window.theme.successColor : window.theme.warningColor
                        }
                    }
                    // 刷新按钮
                    Rectangle {
                        width: 24; height: 24; radius: 4
                        color: refreshBtnMouse.containsMouse ? window.theme.hoverBg : "transparent"
                        Label { anchors.centerIn: parent; text: "🔄"; font.pixelSize: 14 }
                        MouseArea {
                            id: refreshBtnMouse; anchors.fill: parent
                            hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: refreshAIAdvice()
                        }
                    }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                // 2x2 网格
                GridLayout {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    columns: 2; columnSpacing: 12; rowSpacing: 12

                    Repeater {
                        model: ListModel {
                            ListElement { icon: "📦"; title: qsTr("商品补货建议"); key: "replenish" }
                            ListElement { icon: "💰"; title: qsTr("定价优化建议"); key: "pricing" }
                            ListElement { icon: "👥"; title: qsTr("人力调配建议"); key: "staffing" }
                            ListElement { icon: "🛡️"; title: qsTr("防损风控建议"); key: "risk_control" }
                        }
                        delegate: Rectangle {
                            Layout.fillWidth: true; Layout.fillHeight: true
                            radius: 8; color: window.theme.inputBg
                            border.color: window.theme.borderColor; border.width: 1

                            RowLayout {
                                anchors.fill: parent; anchors.margins: 12; spacing: 10
                                Label { text: model.icon; font.pixelSize: 28 }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 4
                                    Label {
                                        text: model.title; font.pixelSize: 15; font.bold: true; color: window.theme.textMain
                                    }
                                    Label {
                                        text: root.aiAdvice[model.key] || qsTr("等待云端分析...")
                                        font.pixelSize: 13; color: window.theme.textSub
                                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                                        maximumLineCount: 3; elide: Text.ElideRight
                                    }
                                }
                            }
                        }
                    }
                }
            }
        } // end ColumnLayout
    } // end ScrollView

    // 默认7日数据（数据库无数据时使用）
    property var defaultDailyModel: [
        { day: qsTr("周一"), amt: 0 }, { day: qsTr("周二"), amt: 0 },
        { day: qsTr("周三"), amt: 0 }, { day: qsTr("周四"), amt: 0 },
        { day: qsTr("周五"), amt: 0 }, { day: qsTr("周六"), amt: 0 },
        { day: qsTr("周日"), amt: 0 }
    ]
}

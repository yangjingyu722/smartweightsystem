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

    Component.onCompleted: refreshAll()

    function refreshAll() {
        refreshStats()
        refreshCharts()
        refreshAIAdvice()
    }

    function refreshStats() {
        if (!asyncDbReader) return
        // 使用 MQTT 已同步的统计数据（避免同步 DB 调用阻塞 UI）
        if (mqttClient) {
            todaySales = mqttClient.todaySales
            todayOrders = mqttClient.todayOrders
            todayAlarms = mqttClient.todayAlarms
        }

        // 异步加载小时数据（用于客流高峰和排行榜）
        var todayStr = new Date().toISOString().slice(0, 10)
        asyncDbReader.fetchHourlySales(todayStr)
        asyncDbReader.fetchSalesRanking(todayStr, 10)

        // 拦截损失估算（告警数 * 平均单笔金额）
        interceptedLoss = todayAlarms * 35.0
    }

    function refreshCharts() {
        if (!asyncDbReader) return
        // 异步加载图表数据，避免阻塞 UI
        var todayStr = new Date().toISOString().slice(0, 10)
        asyncDbReader.fetchHourlySales(todayStr)
        asyncDbReader.fetchDailySales(7)
    }

    // 异步结果接收
    Connections {
        target: asyncDbReader
        function onHourlySalesResult(data) {
            root.hourlyData = data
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
            interceptedLoss = todayAlarms * 35.0
        }
    }

    // 定时刷新（60秒）
    Timer {
        interval: 60000; running: true; repeat: true
        onTriggered: refreshAll()
    }

    ColumnLayout {
        anchors.fill: parent; spacing: 20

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
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 20

            // 客流时段（Canvas柱状图）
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

                    Canvas {
                        id: hourlyCanvas
                        Layout.fillWidth: true; Layout.fillHeight: true
                        property var data: root.hourlyData.length > 0 ? root.hourlyData : root.defaultHourlyModel
                        property color barColor: window.theme.primaryColor
                        property color gridColor: window.theme.borderColor
                        property color textColor: "#CBD5E1"

                        onPaint: {
                            var ctx = getContext("2d")
                            ctx.reset()
                            var w = width, h = height
                            if (w <= 0 || h <= 0) return

                            var d = data
                            var maxVal = 1
                            for (var i = 0; i < d.length; i++) {
                                var v = d[i].order_count || d[i].cnt || 0
                                if (v > maxVal) maxVal = v
                            }

                            var padL = 36, padR = 8, padT = 8, padB = 28
                            var chartW = w - padL - padR
                            var chartH = h - padT - padB
                            var barW = Math.max(2, (chartW / d.length) * 0.6)
                            var gap = chartW / d.length

                            // 网格线
                            ctx.strokeStyle = gridColor
                            ctx.lineWidth = 0.5
                            for (var g = 0; g <= 4; g++) {
                                var gy = padT + chartH * (1 - g / 4)
                                ctx.beginPath(); ctx.moveTo(padL, gy); ctx.lineTo(w - padR, gy); ctx.stroke()
                                ctx.fillStyle = textColor; ctx.font = "10px sans-serif"; ctx.textAlign = "right"
                                ctx.fillText(Math.round(maxVal * g / 4), padL - 4, gy + 3)
                            }

                            // 柱状图
                            for (var i = 0; i < d.length; i++) {
                                var val = d[i].order_count || d[i].cnt || 0
                                var barH = (val / maxVal) * chartH
                                var x = padL + i * gap + (gap - barW) / 2
                                var y = padT + chartH - barH

                                var grad = ctx.createLinearGradient(x, y, x, y + barH)
                                grad.addColorStop(0, barColor)
                                grad.addColorStop(1, Qt.rgba(barColor.r, barColor.g, barColor.b, 0.2))
                                ctx.fillStyle = grad
                                ctx.beginPath()
                                ctx.moveTo(x + 2, y); ctx.lineTo(x + barW - 2, y)
                                ctx.quadraticCurveTo(x + barW, y, x + barW, y + 2)
                                ctx.lineTo(x + barW, y + barH)
                                ctx.lineTo(x, y + barH)
                                ctx.lineTo(x, y + 2)
                                ctx.quadraticCurveTo(x, y, x + 2, y)
                                ctx.fill()

                                // X轴标签
                                if (i % 2 === 0) {
                                    ctx.fillStyle = textColor; ctx.font = "10px sans-serif"; ctx.textAlign = "center"
                                    ctx.fillText((d[i].hour || d[i].hr || i) + ":00", x + barW / 2, h - 4)
                                }
                                // 数值标签
                                if (val > 0) {
                                    ctx.fillStyle = textColor; ctx.font = "bold 10px sans-serif"; ctx.textAlign = "center"
                                    ctx.fillText(val, x + barW / 2, y - 4)
                                }
                            }
                        }
                        onDataChanged: requestPaint()
                        onWidthChanged: requestPaint()
                        onHeightChanged: requestPaint()
                        Connections { target: root; function onHourlyDataChanged() { hourlyCanvas.requestPaint() } }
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
                    Label { text: qsTr("近7日销售趋势"); font.pixelSize: 16; font.bold: true; color: window.theme.primaryColor }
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

        // AI 建议
        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 260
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
        }
    }

    // 默认客流数据（数据库无数据时使用）
    property var defaultHourlyModel: [
        { hr: 8, cnt: 0 }, { hr: 9, cnt: 0 }, { hr: 10, cnt: 0 },
        { hr: 11, cnt: 0 }, { hr: 12, cnt: 0 }, { hr: 13, cnt: 0 },
        { hr: 14, cnt: 0 }, { hr: 15, cnt: 0 }, { hr: 16, cnt: 0 },
        { hr: 17, cnt: 0 }, { hr: 18, cnt: 0 }, { hr: 19, cnt: 0 }
    ]

    // 默认7日数据
    property var defaultDailyModel: [
        { day: qsTr("周一"), amt: 0 }, { day: qsTr("周二"), amt: 0 },
        { day: qsTr("周三"), amt: 0 }, { day: qsTr("周四"), amt: 0 },
        { day: qsTr("周五"), amt: 0 }, { day: qsTr("周六"), amt: 0 },
        { day: qsTr("周日"), amt: 0 }
    ]

    function getMaxHourlyCount() {
        var max = 1
        for (var i = 0; i < hourlyData.length; i++) {
            var cnt = hourlyData[i].order_count || 0
            if (cnt > max) max = cnt
        }
        return max
    }

    function getMaxDailyAmount() {
        var max = 1
        for (var i = 0; i < dailyData.length; i++) {
            var amt = dailyData[i].total_amount || 0
            if (amt > max) max = amt
        }
        return max
    }
}

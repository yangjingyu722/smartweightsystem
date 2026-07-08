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
    property var envData: []
    property real avgTemp: 0.0
    property real avgHumidity: 0.0
    property real minTemp: 0.0
    property real maxTemp: 0.0
    property real minHumidity: 0.0
    property real maxHumidity: 0.0

    // 饼状图时段分组数据（由 hourlyData 计算）
    property var pieSegments: []

    Component.onCompleted: refreshAll()

    function refreshAll() {
        refreshStats()
        refreshEnvironment()
        refreshCharts()
        refreshAIAdvice()
    }

    function safeNumber(value, fallback) {
        var n = parseFloat(value)
        return isNaN(n) ? (fallback !== undefined ? fallback : 0) : n
    }

    function formatTimeLabel(dateTimeStr) {
        if (!dateTimeStr)
            return "--:--"
        var s = dateTimeStr.toString()
        var parts = s.split(" ")
        if (parts.length < 2)
            return s.length >= 5 ? s.slice(-5) : s
        return parts[1].slice(0, 5)
    }

    function refreshEnvironment() {
        if (!envService) {
            envData = []
            avgTemp = 0
            avgHumidity = 0
            minTemp = 0
            maxTemp = 0
            minHumidity = 0
            maxHumidity = 0
            return
        }

        var data = envService.getTodayData()
        envData = data

        if (!data || data.length === 0) {
            var currentTemp = safeNumber(envService.temperature, 0)
            var currentHumidity = safeNumber(envService.humidity, 0)
            avgTemp = currentTemp
            avgHumidity = currentHumidity
            minTemp = currentTemp
            maxTemp = currentTemp
            minHumidity = currentHumidity
            maxHumidity = currentHumidity
            return
        }

        var tempSum = 0
        var humSum = 0
        var tempMin = safeNumber(data[0].temperature, 0)
        var tempMax = tempMin
        var humMin = safeNumber(data[0].humidity, 0)
        var humMax = humMin

        for (var i = 0; i < data.length; i++) {
            var t = safeNumber(data[i].temperature, 0)
            var h = safeNumber(data[i].humidity, 0)
            tempSum += t
            humSum += h
            if (t < tempMin) tempMin = t
            if (t > tempMax) tempMax = t
            if (h < humMin) humMin = h
            if (h > humMax) humMax = h
        }

        avgTemp = tempSum / data.length
        avgHumidity = humSum / data.length
        minTemp = tempMin
        maxTemp = tempMax
        minHumidity = humMin
        maxHumidity = humMax
    }

    // 将十六进制颜色转为 Canvas 可用的 rgba 字符串
    // QML Canvas 的 addColorStop/fillStyle 要求 CSS 颜色字符串，不能直接用 Qt.rgba()
    function hexToRgba(hex, alpha) {
        var r = parseInt(hex.substring(1, 3), 16)
        var g = parseInt(hex.substring(3, 5), 16)
        var b = parseInt(hex.substring(5, 7), 16)
        return "rgba(" + r + "," + g + "," + b + "," + alpha + ")"
    }

    function refreshStats() {
        if (!asyncDbReader) return
        // 使用 MQTT 已同步的统计数据
        if (mqttClient) {
            todaySales = mqttClient.todaySales
            todayOrders = mqttClient.todayOrders
            todayAlarms = mqttClient.todayAlarms
        }

        // 异步加载小时数据（用于客流高峰和饼状图）+ 排行榜 + 拦截损失
        var todayStr = new Date().toISOString().slice(0, 10)
        asyncDbReader.fetchHourlySales(todayStr)
        asyncDbReader.fetchSalesRanking(todayStr, 10)
        asyncDbReader.fetchInterceptedLoss(todayStr)
    }

    function refreshCharts() {
        if (!asyncDbReader) return
        // fetchHourlySales 已在 refreshStats 中调用，此处仅加载7日趋势数据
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

    Connections {
        target: envService
        function onDataUpdated() {
            root.refreshEnvironment()
            root.refreshAIAdvice()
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
        id: scrollView
        anchors.fill: parent
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: scrollView.availableWidth > 0 ? scrollView.availableWidth : scrollView.width
            spacing: 16

            // ======================== 第一行：统计卡片 ========================
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 16
                spacing: 16

                Repeater {
                    model: ListModel {
                        ListElement { title: qsTr("今日营业额"); val: "¥ 0.00"; clr: "#00E5FF"; icon: "💰" }
                        ListElement { title: qsTr("拦截损失 (防损)"); val: "¥ 0.00"; clr: "#10B981"; icon: "🛡️" }
                        ListElement { title: qsTr("客流高峰时段"); val: "--"; clr: "#F59E0B"; icon: "📈" }
                    }
                    delegate: Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 110
                        radius: 12
                        color: window.theme.panelBg
                        border.color: window.theme.borderColor
                        border.width: 1

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 12

                            // 图标圆形背景
                            Rectangle {
                                width: 48; height: 48; radius: 24
                                color: Qt.rgba(1, 1, 1, 0.08)
                                Layout.alignment: Qt.AlignVCenter

                                Label {
                                    anchors.centerIn: parent
                                    text: model.icon
                                    font.pixelSize: 24
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Label {
                                    text: model.title
                                    font.pixelSize: 13
                                    color: window.theme.textSub
                                }
                                Label {
                                    text: {
                                        if (index === 0) return "¥ " + root.todaySales.toFixed(2)
                                        if (index === 1) return "¥ " + root.interceptedLoss.toFixed(0)
                                        if (index === 2) return root.peakHour
                                        return model.val
                                    }
                                    font.pixelSize: 28
                                    font.bold: true
                                    color: model.clr
                                }
                            }
                        }
                    }
                }
            }

            // ======================== 第二行：环境趋势图 ========================
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.preferredHeight: 320
                spacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: window.theme.panelBg
                    border.color: window.theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("温度趋势图")
                                font.pixelSize: 15
                                font.bold: true
                                color: window.theme.primaryColor
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("当前 ") + root.safeNumber(envService ? envService.temperature : 0, 0).toFixed(1) + "℃"
                                font.pixelSize: 12
                                color: window.theme.textMuted
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                        Canvas {
                            id: tempCanvas
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            property var data: root.envData

                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.reset()
                                var w = width, h = height
                                if (w <= 0 || h <= 0) return

                                var d = data
                                if (!d || d.length === 0) {
                                    ctx.fillStyle = "#CBD5E1"
                                    ctx.font = "13px sans-serif"
                                    ctx.textAlign = "center"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(qsTr("暂无环境数据"), w / 2, h / 2)
                                    return
                                }

                                var minVal = root.safeNumber(d[0].temperature, 0)
                                var maxVal = minVal
                                for (var i = 0; i < d.length; i++) {
                                    var value = root.safeNumber(d[i].temperature, 0)
                                    if (value < minVal) minVal = value
                                    if (value > maxVal) maxVal = value
                                }
                                minVal = Math.floor(minVal - 2)
                                maxVal = Math.ceil(maxVal + 2)
                                if (maxVal <= minVal) maxVal = minVal + 4

                                var padL = 48, padR = 14, padT = 10, padB = 30
                                var chartW = w - padL - padR
                                var chartH = h - padT - padB
                                var stepX = d.length > 1 ? chartW / (d.length - 1) : 0

                                ctx.strokeStyle = window.theme.borderColor
                                ctx.lineWidth = 0.5
                                for (var g = 0; g <= 4; g++) {
                                    var gy = padT + chartH * (g / 4)
                                    ctx.beginPath()
                                    ctx.moveTo(padL, gy)
                                    ctx.lineTo(w - padR, gy)
                                    ctx.stroke()
                                    var tick = maxVal - (maxVal - minVal) * g / 4
                                    ctx.fillStyle = "#CBD5E1"
                                    ctx.font = "10px sans-serif"
                                    ctx.textAlign = "right"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(tick.toFixed(0) + "℃", padL - 4, gy)
                                }

                                var points = []
                                for (var i = 0; i < d.length; i++) {
                                    var temp = root.safeNumber(d[i].temperature, 0)
                                    var x = d.length > 1 ? padL + i * stepX : padL + chartW / 2
                                    var y = padT + chartH * (1 - (temp - minVal) / (maxVal - minVal))
                                    points.push({ x: x, y: y, value: temp, time: root.formatTimeLabel(d[i].created_at) })
                                }

                                if (points.length > 0) {
                                    ctx.beginPath()
                                    ctx.moveTo(points[0].x, padT + chartH)
                                    for (var j = 0; j < points.length; j++) {
                                        ctx.lineTo(points[j].x, points[j].y)
                                    }
                                    ctx.lineTo(points[points.length - 1].x, padT + chartH)
                                    ctx.closePath()
                                    var fill = ctx.createLinearGradient(0, padT, 0, padT + chartH)
                                    fill.addColorStop(0, "rgba(0,229,255,0.28)")
                                    fill.addColorStop(1, "rgba(0,229,255,0)")
                                    ctx.fillStyle = fill
                                    ctx.fill()
                                }

                                if (points.length > 1) {
                                    ctx.beginPath()
                                    ctx.moveTo(points[0].x, points[0].y)
                                    for (var k = 1; k < points.length; k++) {
                                        ctx.lineTo(points[k].x, points[k].y)
                                    }
                                    ctx.strokeStyle = "#00E5FF"
                                    ctx.lineWidth = 2.5
                                    ctx.stroke()
                                }

                                for (var m = 0; m < points.length; m++) {
                                    ctx.beginPath()
                                    ctx.arc(points[m].x, points[m].y, 3.5, 0, Math.PI * 2)
                                    ctx.fillStyle = "#00E5FF"
                                    ctx.fill()
                                    if (m === 0 || m === points.length - 1 || m === Math.floor(points.length / 2)) {
                                        ctx.fillStyle = "#CBD5E1"
                                        ctx.font = "10px sans-serif"
                                        ctx.textAlign = "center"
                                        ctx.textBaseline = "top"
                                        ctx.fillText(points[m].time, points[m].x, h - padB + 6)
                                    }
                                }
                            }

                            onDataChanged: requestPaint()
                            onWidthChanged: requestPaint()
                            onHeightChanged: requestPaint()
                            Connections { target: root; function onEnvDataChanged() { tempCanvas.requestPaint() } }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: window.theme.panelBg
                    border.color: window.theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("湿度趋势图")
                                font.pixelSize: 15
                                font.bold: true
                                color: window.theme.primaryColor
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("当前 ") + root.safeNumber(envService ? envService.humidity : 0, 0).toFixed(1) + "%"
                                font.pixelSize: 12
                                color: window.theme.textMuted
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                        Canvas {
                            id: humidityCanvas
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            property var data: root.envData

                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.reset()
                                var w = width, h = height
                                if (w <= 0 || h <= 0) return

                                var d = data
                                if (!d || d.length === 0) {
                                    ctx.fillStyle = "#CBD5E1"
                                    ctx.font = "13px sans-serif"
                                    ctx.textAlign = "center"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(qsTr("暂无环境数据"), w / 2, h / 2)
                                    return
                                }

                                var maxVal = 100
                                var minVal = 0
                                var padL = 48, padR = 14, padT = 10, padB = 30
                                var chartW = w - padL - padR
                                var chartH = h - padT - padB
                                var barW = Math.max(8, Math.min(20, chartW / Math.max(d.length, 1) * 0.55))
                                var gap = d.length > 0 ? chartW / d.length : 0

                                ctx.strokeStyle = window.theme.borderColor
                                ctx.lineWidth = 0.5
                                for (var g = 0; g <= 4; g++) {
                                    var gy = padT + chartH * (g / 4)
                                    ctx.beginPath()
                                    ctx.moveTo(padL, gy)
                                    ctx.lineTo(w - padR, gy)
                                    ctx.stroke()
                                    var tick = maxVal - (maxVal - minVal) * g / 4
                                    ctx.fillStyle = "#CBD5E1"
                                    ctx.font = "10px sans-serif"
                                    ctx.textAlign = "right"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(tick.toFixed(0) + "%", padL - 4, gy)
                                }

                                for (var i = 0; i < d.length; i++) {
                                    var humidity = root.safeNumber(d[i].humidity, 0)
                                    var x = padL + i * gap + gap / 2 - barW / 2
                                    var barH = chartH * humidity / (maxVal - minVal)
                                    var y = padT + chartH - barH
                                    ctx.fillStyle = humidity >= 80 ? "#F59E0B" : "#10B981"
                                    ctx.fillRect(x, y, barW, barH)

                                    if (i === 0 || i === d.length - 1 || i === Math.floor(d.length / 2)) {
                                        ctx.fillStyle = "#CBD5E1"
                                        ctx.font = "10px sans-serif"
                                        ctx.textAlign = "center"
                                        ctx.textBaseline = "top"
                                        ctx.fillText(root.formatTimeLabel(d[i].created_at), x + barW / 2, h - padB + 6)
                                    }
                                }
                            }

                            onDataChanged: requestPaint()
                            onWidthChanged: requestPaint()
                            onHeightChanged: requestPaint()
                            Connections { target: root; function onEnvDataChanged() { humidityCanvas.requestPaint() } }
                        }
                    }
                }
            }

            // ======================== 第三行：环境对比图表 ========================
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.preferredHeight: 260
                spacing: 16

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: window.theme.panelBg
                    border.color: window.theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("环境对比图表")
                                font.pixelSize: 15
                                font.bold: true
                                color: window.theme.primaryColor
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("当前值 vs 今日均值")
                                font.pixelSize: 12
                                color: window.theme.textMuted
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                        Canvas {
                            id: compareCanvas
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.reset()
                                var w = width, h = height
                                if (w <= 0 || h <= 0) return

                                var tempCurrent = root.safeNumber(envService ? envService.temperature : 0, 0)
                                var humCurrent = root.safeNumber(envService ? envService.humidity : 0, 0)
                                var rows = [
                                    {
                                        title: qsTr("温度"),
                                        unit: "℃",
                                        current: tempCurrent,
                                        average: root.avgTemp,
                                        safe: 35,
                                        currentColor: "#00E5FF",
                                        avgColor: "#60A5FA"
                                    },
                                    {
                                        title: qsTr("湿度"),
                                        unit: "%",
                                        current: humCurrent,
                                        average: root.avgHumidity,
                                        safe: 90,
                                        currentColor: "#10B981",
                                        avgColor: "#34D399"
                                    }
                                ]

                                var left = 84
                                var right = 18
                                var top = 24
                                var rowGap = 72
                                var barMaxW = w - left - right

                                for (var i = 0; i < rows.length; i++) {
                                    var row = rows[i]
                                    var y = top + i * rowGap
                                    var maxScale = Math.max(row.current, row.average, row.safe, 1)

                                    ctx.fillStyle = "#CBD5E1"
                                    ctx.font = "bold 13px sans-serif"
                                    ctx.textAlign = "left"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(row.title, 12, y + 16)

                                    ctx.fillStyle = window.theme.borderColor
                                    ctx.fillRect(left, y, barMaxW, 12)
                                    ctx.fillRect(left, y + 26, barMaxW, 12)

                                    ctx.fillStyle = row.currentColor
                                    ctx.fillRect(left, y, barMaxW * row.current / maxScale, 12)
                                    ctx.fillStyle = row.avgColor
                                    ctx.fillRect(left, y + 26, barMaxW * row.average / maxScale, 12)

                                    ctx.fillStyle = "#CBD5E1"
                                    ctx.font = "11px sans-serif"
                                    ctx.fillText(qsTr("当前 ") + row.current.toFixed(1) + row.unit, left, y - 8)
                                    ctx.fillText(qsTr("均值 ") + row.average.toFixed(1) + row.unit, left, y + 48)
                                    ctx.textAlign = "right"
                                    ctx.fillText(qsTr("建议上限 ") + row.safe.toFixed(0) + row.unit, w - 4, y + 16)
                                }
                            }

                            Connections {
                                target: root
                                function onAvgTempChanged() { compareCanvas.requestPaint() }
                                function onAvgHumidityChanged() { compareCanvas.requestPaint() }
                            }
                            Connections {
                                target: envService
                                function onDataUpdated() { compareCanvas.requestPaint() }
                            }
                            onWidthChanged: requestPaint()
                            onHeightChanged: requestPaint()
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 12
                    color: window.theme.panelBg
                    border.color: window.theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 10

                        Label {
                            text: qsTr("今日环境摘要")
                            font.pixelSize: 15
                            font.bold: true
                            color: window.theme.primaryColor
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                        Repeater {
                            model: [
                                { name: qsTr("当前温度"), value: root.safeNumber(envService ? envService.temperature : 0, 0).toFixed(1) + "℃", color: "#00E5FF" },
                                { name: qsTr("温度均值"), value: root.avgTemp.toFixed(1) + "℃", color: "#60A5FA" },
                                { name: qsTr("温度范围"), value: root.minTemp.toFixed(1) + "℃ ~ " + root.maxTemp.toFixed(1) + "℃", color: "#93C5FD" },
                                { name: qsTr("当前湿度"), value: root.safeNumber(envService ? envService.humidity : 0, 0).toFixed(1) + "%", color: "#10B981" },
                                { name: qsTr("湿度均值"), value: root.avgHumidity.toFixed(1) + "%", color: "#34D399" },
                                { name: qsTr("湿度范围"), value: root.minHumidity.toFixed(1) + "% ~ " + root.maxHumidity.toFixed(1) + "%", color: "#6EE7B7" }
                            ]

                            delegate: Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 28
                                radius: 6
                                color: index % 2 === 0 ? window.theme.inputBg : "transparent"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8

                                    Rectangle {
                                        width: 8
                                        height: 8
                                        radius: 4
                                        color: modelData.color
                                    }
                                    Label {
                                        text: modelData.name
                                        font.pixelSize: 12
                                        color: window.theme.textSub
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: modelData.value
                                        font.pixelSize: 12
                                        font.bold: true
                                        color: window.theme.textMain
                                    }
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }

            // ======================== 第四行：饼状图 + 折线图 ========================
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.preferredHeight: 300
                spacing: 16

                // 客流时段（Canvas饼状图）
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumWidth: 200
                    radius: 12
                    color: window.theme.panelBg
                    border.color: window.theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("客流时段统计")
                                font.pixelSize: 15; font.bold: true
                                color: window.theme.primaryColor
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("今日订单: ") + root.todayOrders
                                font.pixelSize: 12
                                color: window.theme.textMuted
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                        // 饼状图 + 图例
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 12

                            // 饼图 Canvas
                            Canvas {
                                id: pieCanvas
                                Layout.fillHeight: true
                                Layout.preferredWidth: Math.max(pieCanvas.height, 140)
                                property var segments: root.pieSegments
                                property string textColor: "#CBD5E1"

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
                                        ctx.beginPath()
                                        ctx.arc(cx, cy, radius, 0, Math.PI * 2)
                                        ctx.strokeStyle = window.theme.borderColor
                                        ctx.lineWidth = 2
                                        ctx.stroke()
                                        ctx.fillStyle = textColor
                                        ctx.font = "13px sans-serif"
                                        ctx.textAlign = "center"
                                        ctx.textBaseline = "middle"
                                        ctx.fillText(qsTr("暂无数据"), cx, cy)
                                        return
                                    }

                                    // 绘制饼图扇区
                                    var startAngle = -Math.PI / 2
                                    for (var i = 0; i < segs.length; i++) {
                                        if (segs[i].count === 0) continue
                                        var angle = (segs[i].count / total) * Math.PI * 2
                                        var endAngle = startAngle + angle

                                        ctx.beginPath()
                                        ctx.moveTo(cx, cy)
                                        ctx.arc(cx, cy, radius, startAngle, endAngle)
                                        ctx.closePath()

                                        // 使用 rgba 字符串替代 Qt.rgba()，确保 Canvas 兼容
                                        var grad = ctx.createRadialGradient(cx, cy, radius * 0.3, cx, cy, radius)
                                        grad.addColorStop(0, segs[i].color)
                                        grad.addColorStop(1, root.hexToRgba(segs[i].color, 0.75))
                                        ctx.fillStyle = grad
                                        ctx.fill()
                                        ctx.strokeStyle = window.theme.panelBg
                                        ctx.lineWidth = 2
                                        ctx.stroke()

                                        // 在扇区上绘制百分比标签
                                        var pct = Math.round(segs[i].count / total * 100)
                                        if (pct > 0) {
                                            var midAngle = startAngle + angle / 2
                                            var labelR = radius * 0.72
                                            var lx = cx + Math.cos(midAngle) * labelR
                                            var ly = cy + Math.sin(midAngle) * labelR
                                            ctx.fillStyle = "#FFFFFF"
                                            ctx.font = "bold 11px sans-serif"
                                            ctx.textAlign = "center"
                                            ctx.textBaseline = "middle"
                                            ctx.fillText(pct + "%", lx, ly)
                                        }

                                        startAngle = endAngle
                                    }

                                    // 中心圆（环形效果）
                                    ctx.beginPath()
                                    ctx.arc(cx, cy, radius * 0.55, 0, Math.PI * 2)
                                    ctx.fillStyle = window.theme.panelBg
                                    ctx.fill()
                                    ctx.strokeStyle = window.theme.borderColor
                                    ctx.lineWidth = 1
                                    ctx.stroke()

                                    // 中心文字
                                    ctx.fillStyle = textColor
                                    ctx.font = "bold 22px sans-serif"
                                    ctx.textAlign = "center"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(total, cx, cy - 8)
                                    ctx.font = "10px sans-serif"
                                    ctx.fillText(qsTr("总订单"), cx, cy + 12)
                                }
                                onSegmentsChanged: requestPaint()
                                onWidthChanged: requestPaint()
                                onHeightChanged: requestPaint()
                                Connections { target: root; function onPieSegmentsChanged() { pieCanvas.requestPaint() } }
                            }

                            // 图例列表
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 8
                                Layout.alignment: Qt.AlignVCenter

                                Repeater {
                                    model: root.pieSegments
                                    delegate: RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 6
                                        Rectangle {
                                            width: 12; height: 12; radius: 3
                                            color: modelData.color
                                        }
                                        Label {
                                            text: modelData.label
                                            font.pixelSize: 11
                                            color: window.theme.textSub
                                            Layout.fillWidth: true
                                        }
                                        Label {
                                            text: modelData.count + qsTr(" 笔")
                                            font.pixelSize: 11; font.bold: true
                                            color: window.theme.textMain
                                            Layout.preferredWidth: 45
                                            horizontalAlignment: Text.AlignRight
                                        }
                                        Label {
                                            text: {
                                                var total = 0
                                                for (var i = 0; i < root.pieSegments.length; i++)
                                                    total += root.pieSegments[i].count
                                                return total > 0 ? Math.round(modelData.count / total * 100) + "%" : "0%"
                                            }
                                            font.pixelSize: 10
                                            color: window.theme.textMuted
                                            Layout.preferredWidth: 35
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
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumWidth: 200
                    radius: 12
                    color: window.theme.panelBg
                    border.color: window.theme.borderColor
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("近7日销售趋势")
                                font.pixelSize: 15; font.bold: true
                                color: window.theme.primaryColor
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: {
                                    var total = 0
                                    for (var i = 0; i < root.dailyData.length; i++)
                                        total += parseFloat(root.dailyData[i].total_amount || 0)
                                    return qsTr("7日总额: ¥") + total.toFixed(0)
                                }
                                font.pixelSize: 12
                                color: window.theme.textMuted
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                        Canvas {
                            id: dailyCanvas
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            property var data: root.dailyData
                            // 使用 string 类型避免 Qt.rgba() 返回的 QColor 在 Canvas 中不兼容
                            property string lineColor: "#10B981"
                            property string fillColor: "rgba(15,185,129,0.25)"
                            property string gridColor: window.theme.borderColor
                            property string textColor: "#CBD5E1"

                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.reset()
                                var w = width, h = height
                                if (w <= 0 || h <= 0) return

                                var d = data
                                if (!d || d.length === 0) {
                                    ctx.fillStyle = textColor
                                    ctx.font = "13px sans-serif"
                                    ctx.textAlign = "center"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText(qsTr("暂无数据"), w / 2, h / 2)
                                    return
                                }

                                var maxVal = 1
                                for (var i = 0; i < d.length; i++) {
                                    var v = parseFloat(d[i].total_amount || d[i].amt || 0)
                                    if (v > maxVal) maxVal = v
                                }
                                maxVal = maxVal * 1.15
                                if (maxVal < 10) maxVal = 10

                                var padL = 50, padR = 16, padT = 10, padB = 28
                                var chartW = w - padL - padR
                                var chartH = h - padT - padB
                                if (chartW < 10 || chartH < 10) return
                                var stepX = d.length > 1 ? chartW / (d.length - 1) : 0

                                // 网格线
                                ctx.strokeStyle = gridColor; ctx.lineWidth = 0.5
                                for (var g = 0; g <= 4; g++) {
                                    var gy = padT + chartH * (1 - g / 4)
                                    ctx.beginPath(); ctx.moveTo(padL, gy); ctx.lineTo(w - padR, gy); ctx.stroke()
                                    ctx.fillStyle = textColor; ctx.font = "10px sans-serif"; ctx.textAlign = "right"
                                    ctx.textBaseline = "middle"
                                    ctx.fillText("¥" + Math.round(maxVal * g / 4), padL - 4, gy)
                                }

                                // 计算点
                                var points = []
                                for (var i = 0; i < d.length; i++) {
                                    var val = parseFloat(d[i].total_amount || d[i].amt || 0)
                                    var x = d.length > 1 ? padL + i * stepX : padL + chartW / 2
                                    var y = padT + chartH * (1 - val / maxVal)
                                    points.push({x: x, y: y, val: val, date: d[i].date || "", day: d[i].day || ""})
                                }

                                // 填充区域（单点时画一条竖线填充）
                                if (points.length >= 1) {
                                    ctx.beginPath()
                                    ctx.moveTo(points[0].x, padT + chartH)
                                    for (var i = 0; i < points.length; i++) {
                                        ctx.lineTo(points[i].x, points[i].y)
                                    }
                                    ctx.lineTo(points[points.length - 1].x, padT + chartH)
                                    ctx.closePath()
                                    var grad = ctx.createLinearGradient(0, padT, 0, padT + chartH)
                                    grad.addColorStop(0, fillColor)
                                    grad.addColorStop(1, "rgba(15,185,129,0)")
                                    ctx.fillStyle = grad; ctx.fill()
                                }

                                // 折线（至少2个点才画线）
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

                                    // 数值标签（显示在点上方）
                                    ctx.fillStyle = textColor; ctx.font = "bold 10px sans-serif"; ctx.textAlign = "center"
                                    ctx.textBaseline = "bottom"
                                    ctx.fillText("¥" + Math.round(points[i].val), points[i].x, points[i].y - 6)

                                    // X轴日期标签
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
                                    ctx.textBaseline = "top"
                                    ctx.fillText(label, points[i].x, h - padB + 6)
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

            // ======================== 第五行：今日销售排行榜 ========================
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.preferredHeight: 240
                radius: 12
                color: window.theme.panelBg
                border.color: window.theme.borderColor
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("今日热销商品排行")
                            font.pixelSize: 16; font.bold: true
                            color: window.theme.primaryColor
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("TOP 10")
                            font.pixelSize: 12
                            color: window.theme.textMuted
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    // 排行榜列表
                    ListView {
                        id: rankingListView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.salesRanking
                        spacing: 4

                        // 空状态
                        Label {
                            anchors.centerIn: parent
                            text: qsTr("暂无销售数据")
                            font.pixelSize: 14
                            color: window.theme.textMuted
                            visible: root.salesRanking.length === 0
                        }

                        delegate: Rectangle {
                            width: rankingListView.width
                            height: 34
                            radius: 6
                            color: index % 2 === 0 ? window.theme.inputBg : "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 8

                                // 排名
                                Rectangle {
                                    width: 26; height: 26; radius: 13
                                    color: index < 3 ? (index === 0 ? "#FFD700" : index === 1 ? "#C0C0C0" : "#CD7F32") : window.theme.borderColor
                                    Label {
                                        anchors.centerIn: parent
                                        text: (index + 1)
                                        font.pixelSize: 13; font.bold: true
                                        color: index < 3 ? "#1a1a1a" : window.theme.textMain
                                    }
                                }

                                Label {
                                    text: modelData.goods_name || qsTr("未知商品")
                                    font.pixelSize: 13
                                    color: window.theme.textMain
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: (modelData.order_count || modelData.count || 0) + qsTr(" 笔")
                                    font.pixelSize: 12
                                    color: window.theme.textSub
                                    Layout.preferredWidth: 55
                                }
                                Label {
                                    text: "¥ " + (parseFloat(modelData.total_amount || modelData.total) || 0).toFixed(2)
                                    font.pixelSize: 13; font.bold: true
                                    color: window.theme.primaryColor
                                    Layout.preferredWidth: 90
                                    horizontalAlignment: Text.AlignRight
                                }
                            }
                        }
                    }
                }
            }

            // ======================== 第六行：AI 经营决策建议 ========================
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.bottomMargin: 16
                Layout.preferredHeight: 380
                radius: 12
                color: window.theme.panelBg
                border.color: window.theme.borderColor
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    // 标题栏
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                            text: qsTr("云端大模型经营决策建议")
                            font.pixelSize: 16; font.bold: true
                            color: window.theme.primaryColor
                        }
                        Item { Layout.fillWidth: true }

                        // 连接状态徽章
                        Rectangle {
                            width: 76; height: 22; radius: 11
                            color: cloudService && cloudService.connected ? window.theme.successBg : window.theme.warningBg
                            Label {
                                anchors.centerIn: parent
                                text: cloudService && cloudService.connected ? qsTr("云端在线") : qsTr("离线模式")
                                font.pixelSize: 10; font.bold: true
                                color: cloudService && cloudService.connected ? window.theme.successColor : window.theme.warningColor
                            }
                        }
                        // 刷新按钮
                        Rectangle {
                            width: 22; height: 22; radius: 4
                            color: refreshBtnMouse.containsMouse ? window.theme.hoverBg : "transparent"
                            Label { anchors.centerIn: parent; text: "🔄"; font.pixelSize: 13 }
                            MouseArea {
                                id: refreshBtnMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: refreshAIAdvice()
                            }
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    // 2x2 建议网格
                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 2
                        columnSpacing: 10
                        rowSpacing: 10

                        Repeater {
                            model: ListModel {
                                ListElement { icon: "📦"; title: qsTr("商品补货建议"); key: "replenish" }
                                ListElement { icon: "💰"; title: qsTr("定价优化建议"); key: "pricing" }
                                ListElement { icon: "👥"; title: qsTr("人力调配建议"); key: "staffing" }
                                ListElement { icon: "🛡️"; title: qsTr("防损风控建议"); key: "risk_control" }
                            }
                            delegate: Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: 8
                                color: window.theme.inputBg
                                border.color: window.theme.borderColor
                                border.width: 1

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 12
                                    spacing: 6

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 8

                                        Label {
                                            text: model.icon
                                            font.pixelSize: 22
                                        }
                                        Label {
                                            text: model.title
                                            font.pixelSize: 14; font.bold: true
                                            color: window.theme.textMain
                                            Layout.fillWidth: true
                                        }
                                    }

                                    Label {
                                        text: root.aiAdvice[model.key] || qsTr("等待云端分析...")
                                        font.pixelSize: 12
                                        color: window.theme.textSub
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        wrapMode: Text.WordWrap
                                        verticalAlignment: Text.AlignTop
                                    }
                                }
                            }
                        }
                    }
                }
            }
        } // end ColumnLayout
    } // end ScrollView

}

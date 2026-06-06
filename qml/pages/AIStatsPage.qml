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
        if (!dbManager) return
        todaySales = dbManager.getTodaySalesAmount()
        todayOrders = dbManager.getTodayOrderCount()
        todayAlarms = dbManager.getAlarmCountToday()

        // 从小时数据中找客流高峰
        var hourly = dbManager.getHourlySales(new Date().toISOString().slice(0, 10))
        var maxCount = 0
        var maxHour = -1
        for (var i = 0; i < hourly.length; i++) {
            var h = hourly[i]
            if (h.order_count > maxCount) {
                maxCount = h.order_count
                maxHour = h.hour
            }
        }
        peakHour = maxHour >= 0 ? (maxHour + ":00 - " + (maxHour + 2) + ":00") : "--"

        // 拦截损失估算（告警数 * 平均单笔金额）
        interceptedLoss = todayAlarms * 35.0

        // 排行榜
        salesRanking = dbManager.getSalesRanking(new Date().toISOString().slice(0, 10), 10)
    }

    function refreshCharts() {
        if (!dbManager) return

        // 客流时段数据
        var hourly = dbManager.getHourlySales(new Date().toISOString().slice(0, 10))
        hourlyData = hourly

        // 7日趋势数据
        var daily = dbManager.getDailySales(7)
        dailyData = daily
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

            // 客流时段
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

                    RowLayout {
                        Layout.fillWidth: true; Layout.fillHeight: true; spacing: 4
                        Repeater {
                            model: root.hourlyData.length > 0 ? root.hourlyData : defaultHourlyModel
                            delegate: ColumnLayout {
                                Layout.fillWidth: true; Layout.fillHeight: true; spacing: 4
                                Label {
                                    text: modelData.order_count || modelData.cnt || 0
                                    font.pixelSize: 12; color: "#CBD5E1"
                                    Layout.alignment: Qt.AlignHCenter
                                    visible: (modelData.order_count || modelData.cnt || 0) > 0
                                }
                                Item { Layout.fillHeight: true }
                                Rectangle {
                                    Layout.fillWidth: true
                                    property int maxVal: getMaxHourlyCount()
                                    Layout.preferredHeight: Math.max(4, ((modelData.order_count || modelData.cnt || 0) / Math.max(1, maxVal)) * parent.height * 0.7)
                                    radius: 3; color: window.theme.chartBar
                                }
                                Label {
                                    text: (modelData.hour || modelData.hr || 0) + ":00"
                                    font.pixelSize: 11; color: "#CBD5E1"; Layout.alignment: Qt.AlignHCenter
                                }
                            }
                        }
                    }
                }
            }

            // 7日趋势
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true
                radius: 12; color: window.theme.panelBg
                border.color: window.theme.borderColor; border.width: 1

                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 16; spacing: 12
                    Label { text: qsTr("近7日销售趋势"); font.pixelSize: 16; font.bold: true; color: window.theme.primaryColor }
                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    RowLayout {
                        Layout.fillWidth: true; Layout.fillHeight: true; spacing: 8
                        Repeater {
                            model: root.dailyData.length > 0 ? root.dailyData : defaultDailyModel
                            delegate: ColumnLayout {
                                Layout.fillWidth: true; Layout.fillHeight: true; spacing: 4
                                Label {
                                    text: modelData.total_amount ? "¥" + parseFloat(modelData.total_amount).toFixed(0) : ("¥" + (modelData.amt || 0))
                                    font.pixelSize: 12; color: "#CBD5E1"; Layout.alignment: Qt.AlignHCenter
                                }
                                Item { Layout.fillHeight: true }
                                Rectangle {
                                    Layout.fillWidth: true
                                    property real maxVal: getMaxDailyAmount()
                                    Layout.preferredHeight: Math.max(4, ((modelData.total_amount || modelData.amt || 0) / Math.max(1, maxVal)) * 80)
                                    radius: 4; color: window.theme.chartBar
                                }
                                Label {
                                    text: {
                                        if (modelData.date) {
                                            var d = new Date(modelData.date)
                                            return ["周日","周一","周二","周三","周四","周五","周六"][d.getDay()]
                                        }
                                        return modelData.day || ""
                                    }
                                    font.pixelSize: 13; color: "#CBD5E1"; Layout.alignment: Qt.AlignHCenter
                                }
                            }
                        }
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

import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "pages"
import "style"

ApplicationWindow {
    id: window
    visible: true
    width: 1024
    height: 600
    title: "SmartRetail-AI 智能收银终端"
    color: theme.bgMain

    property int currentPage: 0
    property alias theme: themeObj

    // 登录状态
    property bool loggedIn: false
    property int operatorId: 0
    property string operatorName: ""
    property string operatorRole: ""

    Theme { id: themeObj }

    // ===== 登录页面 =====
    LoginPage {
        anchors.fill: parent
        visible: !window.loggedIn
        z: 100
        onLoginSuccess: {
            window.operatorId = operatorId
            window.operatorName = realName
            window.operatorRole = role
            window.loggedIn = true
        }
    }

    // ===== 主界面 =====
    RowLayout {
        anchors.fill: parent
        spacing: 0
        visible: window.loggedIn

        // ===== 侧边栏 =====
        Rectangle {
            Layout.preferredWidth: 200
            Layout.fillHeight: true
            color: theme.sidebarBg

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                // Logo
                Item {
                    Layout.fillWidth: true; Layout.preferredHeight: 90
                    ColumnLayout {
                        anchors.centerIn: parent; spacing: 4
                        Label {
                            text: "SmartRetail-AI"
                            font.pixelSize: 16; font.bold: true
                            color: theme.primaryColor
                            Layout.alignment: Qt.AlignHCenter
                        }
                        Label {
                            text: "K1 NPU Powered"
                            font.pixelSize: 10; color: theme.textSub
                            Layout.alignment: Qt.AlignHCenter
                        }
                        Label {
                            text: "v1.0.0 · SQLite 本地存储"
                            font.pixelSize: 9; color: theme.textMuted
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: theme.borderColor }

                // 操作员信息
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 36
                    color: "transparent"
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 20; spacing: 6
                        Label { text: "👤"; font.pixelSize: 12 }
                        Label {
                            text: window.operatorName
                            font.pixelSize: 12; color: theme.textSub
                        }
                        Label {
                            text: "[" + (window.operatorRole === "admin" ? qsTr("管理员") : qsTr("操作员")) + "]"
                            font.pixelSize: 10; color: theme.textMuted
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: theme.borderColor }

                // 收银
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 50
                    color: nav1Area.containsMouse || currentPage === 0 ? theme.hoverBg : "transparent"
                    Rectangle {
                        anchors.right: parent.right; width: 3; height: parent.height
                        color: currentPage === 0 ? theme.primaryColor : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: "🛒"; font.pixelSize: 16 }
                        Label {
                            text: qsTr("实时收银"); font.pixelSize: 14
                            color: currentPage === 0 ? theme.primaryColor : theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                    MouseArea {
                        id: nav1Area; anchors.fill: parent
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: window.currentPage = 0
                    }
                }

                // 防损
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 50
                    color: nav2Area.containsMouse || currentPage === 1 ? theme.hoverBg : "transparent"
                    Rectangle {
                        anchors.right: parent.right; width: 3; height: parent.height
                        color: currentPage === 1 ? theme.primaryColor : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: "🛡️"; font.pixelSize: 16 }
                        Label {
                            text: qsTr("异常防损"); font.pixelSize: 14
                            color: currentPage === 1 ? theme.primaryColor : theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                    MouseArea {
                        id: nav2Area; anchors.fill: parent
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: window.currentPage = 1
                    }
                }

                // 运营
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 50
                    color: nav3Area.containsMouse || currentPage === 2 ? theme.hoverBg : "transparent"
                    Rectangle {
                        anchors.right: parent.right; width: 3; height: parent.height
                        color: currentPage === 2 ? theme.primaryColor : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: "📈"; font.pixelSize: 16 }
                        Label {
                            text: qsTr("AI门店决策"); font.pixelSize: 14
                            color: currentPage === 2 ? theme.primaryColor : theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                    MouseArea {
                        id: nav3Area; anchors.fill: parent
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: window.currentPage = 2
                    }
                }

                // 仓库
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 50
                    color: nav4Area.containsMouse || currentPage === 3 ? theme.hoverBg : "transparent"
                    Rectangle {
                        anchors.right: parent.right; width: 3; height: parent.height
                        color: currentPage === 3 ? theme.primaryColor : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: "📦"; font.pixelSize: 16 }
                        Label {
                            text: qsTr("仓库管理"); font.pixelSize: 14
                            color: currentPage === 3 ? theme.primaryColor : theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                    MouseArea {
                        id: nav4Area; anchors.fill: parent
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: window.currentPage = 3
                    }
                }

                // 历史销售
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 50
                    color: nav5Area.containsMouse || currentPage === 4 ? theme.hoverBg : "transparent"
                    Rectangle {
                        anchors.right: parent.right; width: 3; height: parent.height
                        color: currentPage === 4 ? theme.primaryColor : "transparent"
                    }
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: "📋"; font.pixelSize: 16 }
                        Label {
                            text: qsTr("历史销售"); font.pixelSize: 14
                            color: currentPage === 4 ? theme.primaryColor : theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                    MouseArea {
                        id: nav5Area; anchors.fill: parent
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: window.currentPage = 4
                    }
                }

                Item { Layout.fillHeight: true }

                // 登出按钮
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 44
                    color: logoutArea.containsMouse ? theme.dangerBg : "transparent"

                    MouseArea {
                        id: logoutArea; anchors.fill: parent; z: 10
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            window.loggedIn = false
                            window.operatorId = 0
                            window.operatorName = ""
                            window.operatorRole = ""
                        }
                    }

                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: "🚪"; font.pixelSize: 16 }
                        Label {
                            text: qsTr("退出登录")
                            font.pixelSize: 13; color: logoutArea.containsMouse ? theme.dangerColor : theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                // 主题切换
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 44
                    color: themeToggle.containsMouse ? theme.hoverBg : "transparent"

                    MouseArea {
                        id: themeToggle; anchors.fill: parent; z: 10
                        hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                        onClicked: theme.darkMode = !theme.darkMode
                    }

                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 25; spacing: 10
                        Label { text: theme.darkMode ? "🌙" : "☀️"; font.pixelSize: 16 }
                        Label {
                            text: theme.darkMode ? qsTr("暗色模式") : qsTr("亮色模式")
                            font.pixelSize: 13; color: theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                // 环境数据
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 36
                    color: "transparent"
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 20; spacing: 10
                        Label { text: "🌡️"; font.pixelSize: 12 }
                        Label {
                            text: envService ? envService.temperature.toFixed(1) + "℃" : "--℃"
                            font.pixelSize: 12; color: theme.textSub
                        }
                        Label { text: "💧"; font.pixelSize: 12 }
                        Label {
                            text: envService ? envService.humidity.toFixed(1) + "%" : "--%"
                            font.pixelSize: 12; color: theme.textSub
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                // 连接状态
                ColumnLayout {
                    Layout.fillWidth: true; Layout.margins: 15; spacing: 8
                    RowLayout {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4
                            color: sensorComm && sensorComm.connected ? theme.successColor : theme.dangerColor }
                        Label {
                            text: sensorComm && sensorComm.connected ? qsTr("传感器已连接") : qsTr("传感器断开")
                            font.pixelSize: 10; color: theme.textMuted
                        }
                    }
                    RowLayout {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4
                            color: visionComm && visionComm.connected ? theme.successColor : theme.dangerColor }
                        Label {
                            text: visionComm && visionComm.connected ? qsTr("视觉AI已连接") : qsTr("视觉AI断开")
                            font.pixelSize: 10; color: theme.textMuted
                        }
                    }
                    RowLayout {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4
                            color: antiFraudComm && antiFraudComm.connected ? theme.successColor : theme.dangerColor }
                        Label {
                            text: antiFraudComm && antiFraudComm.connected ? qsTr("防损模块已连接") : qsTr("防损模块断开")
                            font.pixelSize: 10; color: theme.textMuted
                        }
                    }
                    RowLayout {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4
                            color: mqttClient && mqttClient.connected ? theme.successColor : theme.dangerColor }
                        Label {
                            text: mqttClient && mqttClient.connected ? qsTr("云端已连接") : qsTr("云端断开")
                            font.pixelSize: 10; color: theme.textMuted
                        }
                    }
                }
            }
        }

        // ===== 主内容区 =====
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent; spacing: 0

                StackLayout {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    Layout.margins: 20
                    currentIndex: window.currentPage

                    CheckoutPage {}
                    AlarmPage {}
                    AIStatsPage {}
                    WarehousePage {}
                    SalesHistoryPage {}
                }

                // 底部状态栏
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 28
                    color: theme.panelBg
                    border.color: theme.borderColor; border.width: 0

                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                        spacing: 16

                        Label {
                            text: "🟢 " + (mqttClient && mqttClient.connected ? qsTr("云端在线") : qsTr("云端离线"))
                            font.pixelSize: 11; color: theme.textMuted
                        }
                        Label {
                            text: "📊 " + qsTr("今日: ") + (mqttClient ? mqttClient.todayOrders : 0) + qsTr("单")
                                   + " | ¥" + (mqttClient ? mqttClient.todaySales.toFixed(2) : "0.00")
                            font.pixelSize: 11; color: theme.textMuted
                        }
                        Label {
                            text: "⚖️ " + (sensorComm && sensorComm.connected
                                   ? qsTr("称重: ") + sensorComm.currentWeight.toFixed(3) + "kg"
                                   : qsTr("称重: 离线"))
                            font.pixelSize: 11; color: theme.textMuted
                        }
                        Label {
                            text: "📏 " + (sensorComm && sensorComm.connected
                                   ? (sensorComm.currentDistance > 0
                                      ? qsTr("测距: ") + sensorComm.currentDistance.toFixed(0) + "mm"
                                      : qsTr("测距: 无数据"))
                                   : qsTr("测距: 离线"))
                            font.pixelSize: 11; color: theme.textMuted
                        }
                        Label {
                            text: "🤖 " + (visionComm && visionComm.connected ? qsTr("AI视觉: 在线") : qsTr("AI视觉: 离线"))
                            font.pixelSize: 11; color: theme.textMuted
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            id: clockLabel
                            text: "🕐 " + Qt.formatDateTime(new Date(), "HH:mm:ss")
                            font.pixelSize: 11; color: theme.textMuted
                        }

                        Timer {
                            interval: 1000; running: true; repeat: true
                            onTriggered: clockLabel.text = "🕐 " + Qt.formatDateTime(new Date(), "HH:mm:ss")
                        }
                    }
                }
            }
        }
    }

    // 告警弹窗
    Popup {
        id: alarmPopup
        x: (window.width - width) / 2; y: 30
        width: 380; height: 80
        closePolicy: Popup.CloseOnPressOutside

        property string alarmType: ""
        property double riskScore: 0.0

        background: Rectangle {
            radius: 10; color: theme.dangerBg
            border.color: theme.dangerColor; border.width: 1
        }

        Timer { interval: 5000; running: alarmPopup.visible; onTriggered: alarmPopup.close() }

        RowLayout {
            anchors.centerIn: parent; spacing: 12
            Label { text: "⚠"; font.pixelSize: 28; color: theme.dangerColor }
            ColumnLayout {
                Label {
                    text: qsTr("异常告警: ") + alarmPopup.alarmType
                    font.pixelSize: 14; font.bold: true; color: theme.textMain
                }
                Label {
                    text: qsTr("风险分数: ") + alarmPopup.riskScore.toFixed(1)
                    font.pixelSize: 12; color: theme.dangerColor
                }
            }
        }
    }

    Connections {
        target: alarmService
        function onNewAlarm(alarmId, type, riskScore) {
            alarmPopup.alarmType = type; alarmPopup.riskScore = riskScore; alarmPopup.open()
        }
    }
}

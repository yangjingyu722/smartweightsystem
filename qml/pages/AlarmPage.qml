import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    color: "transparent"

    property var alarmsList: []

    Component.onCompleted: refreshAlarms()

    function getAlarmTypeText(type) {
        var map = {
            "underweight": qsTr("称重不足"),
            "overweight": qsTr("超重异常"),
            "hand_cover": qsTr("遮挡秤盘"),
            "foreign_object": qsTr("异物检测"),
            "rfid_mismatch": qsTr("RFID不匹配"),
            "multi_modal": qsTr("多模态高风险"),
            "weight_anomaly": qsTr("重量时序异常"),
            "model_disconnect": qsTr("模块断连"),
            "distance_anomaly": qsTr("测距异常")
        }
        return map[type] || type || qsTr("未知类型")
    }

    function refreshAlarms() {
        if (asyncDbReader) {
            asyncDbReader.fetchRecentAlarms(50)
        }
    }

    // 异步结果接收
    Connections {
        target: asyncDbReader
        function onRecentAlarmsResult(alarms) {
            root.alarmsList = alarms
        }
    }

    // 监听新告警
    Connections {
        target: alarmService
        function onNewAlarm(alarmId, type, riskScore) {
            refreshAlarms()
        }
    }

    // 定时刷新（30秒）
    Timer {
        interval: 30000; running: true; repeat: true
        onTriggered: refreshAlarms()
    }

    ColumnLayout {
        anchors.fill: parent; spacing: 20

        // WVDMR 模型面板
        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 180
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 20; spacing: 16

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("WVDMR多模态融合防损模型")
                        font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
                    }
                    Item { Layout.fillWidth: true }
                    // 风险得分
                    Rectangle {
                        id: riskScoreCard
                        width: 120; height: 40; radius: 8
                        property real score: antiFraudComm ? antiFraudComm.riskScore / 100.0 : 0.0
                        color: score < 0.5 ? window.theme.successBg : score < 0.8 ? window.theme.warningBg : window.theme.dangerBg
                        RowLayout {
                            anchors.centerIn: parent; spacing: 6
                            Label { text: "S:"; font.pixelSize: 14; color: window.theme.textSub }
                            Label {
                                text: riskScoreCard.score.toFixed(2)
                                font.pixelSize: 22; font.bold: true
                                color: riskScoreCard.score < 0.5 ? window.theme.successColor : riskScoreCard.score < 0.8 ? window.theme.warningColor : window.theme.dangerColor
                            }
                            Rectangle {
                                id: riskLevelBadge
                                width: 50; height: 24; radius: 12
                                property real score: riskScoreCard.score
                                color: score < 0.5 ? window.theme.successBg : score < 0.8 ? window.theme.warningBg : window.theme.dangerBg
                                Label {
                                    anchors.centerIn: parent
                                    text: riskLevelBadge.score < 0.5 ? qsTr("安全") : riskLevelBadge.score < 0.8 ? qsTr("警告") : qsTr("危险")
                                    font.pixelSize: 12; font.bold: true
                                    color: riskLevelBadge.score < 0.5 ? window.theme.successColor : riskLevelBadge.score < 0.8 ? window.theme.warningColor : window.theme.dangerColor
                                }
                            }
                        }
                    }
                }

                // 五大特征横向卡片
                RowLayout {
                    Layout.fillWidth: true; Layout.fillHeight: true; spacing: 12

                    Repeater {
                        model: ListModel {
                            ListElement { dim: "W"; name: qsTr("重量时序"); scoreProp: "weightScore" }
                            ListElement { dim: "V"; name: qsTr("视觉异常"); scoreProp: "visionScore" }
                            ListElement { dim: "D"; name: qsTr("ToF测距"); scoreProp: "distanceScore" }
                            ListElement { dim: "M"; name: qsTr("运动检测"); scoreProp: "motionScore" }
                            ListElement { dim: "R"; name: qsTr("RFID标签"); scoreProp: "rfidScore" }
                        }
                        delegate: Rectangle {
                            id: dimCard
                            Layout.fillWidth: true; Layout.fillHeight: true
                            radius: 8; color: window.theme.inputBg
                            property real dimScore: antiFraudComm ? antiFraudComm[model.scoreProp] / 100.0 : 0.0
                            property string stType: dimScore < 0.5 ? "ok" : dimScore < 0.8 ? "warn" : "danger"
                            border.color: stType === "ok" ? window.theme.successColor : stType === "warn" ? window.theme.warningColor : window.theme.dangerColor
                            border.width: 1

                            ColumnLayout {
                                anchors.centerIn: parent; spacing: 6
                                Rectangle {
                                    width: 36; height: 36; radius: 18; Layout.alignment: Qt.AlignHCenter
                                    color: dimCard.stType === "ok" ? window.theme.successBg : dimCard.stType === "warn" ? window.theme.warningBg : window.theme.dangerBg
                                    Label {
                                        anchors.centerIn: parent; text: dim
                                        font.pixelSize: 16; font.bold: true
                                        color: dimCard.stType === "ok" ? window.theme.successColor : dimCard.stType === "warn" ? window.theme.warningColor : window.theme.dangerColor
                                    }
                                }
                                Label { text: name; font.pixelSize: 12; color: window.theme.textSub; Layout.alignment: Qt.AlignHCenter }
                                Rectangle {
                                    width: 60; height: 22; radius: 11; Layout.alignment: Qt.AlignHCenter
                                    color: dimCard.stType === "ok" ? window.theme.successBg : dimCard.stType === "warn" ? window.theme.warningBg : window.theme.dangerBg
                                    Label {
                                        anchors.centerIn: parent
                                        text: dimCard.dimScore.toFixed(2)
                                        font.pixelSize: 11; font.bold: true
                                        color: dimCard.stType === "ok" ? window.theme.successColor : dimCard.stType === "warn" ? window.theme.warningColor : window.theme.dangerColor
                                    }
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    spacing: 8
                    Label { text: qsTr("综合判定:"); font.pixelSize: 15; color: window.theme.textSub }
                    Rectangle {
                        id: fraudStatusBadge
                        width: 100; height: 30; radius: 15
                        property bool fraud: antiFraudComm ? antiFraudComm.isFraud : false
                        color: fraud ? window.theme.dangerBg : window.theme.successBg
                        Label {
                            anchors.centerIn: parent
                            text: fraudStatusBadge.fraud ? qsTr("异常告警") : qsTr("合法通行")
                            font.pixelSize: 14; font.bold: true
                            color: fraudStatusBadge.fraud ? window.theme.dangerColor : window.theme.successColor
                        }
                    }
                    Label { text: qsTr("(阈值 < 0.75)"); font.pixelSize: 13; color: window.theme.textMuted }
                    Item { Layout.fillWidth: true }
                }
            }
        }

        // 告警记录
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("历史异常告警拦截记录")
                        font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: qsTr("今日: ") + (alarmService ? alarmService.todayAlarmCount : 0) + qsTr(" 条")
                        font.pixelSize: 14; color: window.theme.textMuted
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                // 表头
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    Label { text: qsTr("时间"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                    Label { text: qsTr("异常类型"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 160 }
                    Label { text: qsTr("风险得分"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 100 }
                    Label { text: qsTr("描述"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.fillWidth: true }
                    Label { text: qsTr("处理状态"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 100 }
                    Label { text: qsTr("操作"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 140 }
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: root.alarmsList

                    // 空状态提示
                    Label {
                        anchors.centerIn: parent
                        text: "✅ " + qsTr("暂无告警记录，系统运行正常")
                        font.pixelSize: 15; color: window.theme.textMuted
                        visible: root.alarmsList.length === 0
                    }

                    delegate: Rectangle {
                        id: alarmRow
                        width: parent.width; height: 64
                        color: index % 2 === 0 ? window.theme.inputBg : "transparent"

                        property var alarmData: modelData
                        property real riskScore: parseFloat(alarmData.risk_score) || 0
                        property int alarmStatus: alarmData.status || 0

                        RowLayout {
                            anchors.fill: parent; anchors.margins: 6; spacing: 10

                            Label {
                                text: {
                                    var dt = alarmData.created_at || ""
                                    return dt.length > 10 ? dt.substring(11, 16) : dt
                                }
                                font.pixelSize: 14; color: window.theme.textMuted; Layout.preferredWidth: 80
                            }

                            Rectangle {
                                Layout.preferredWidth: 160; height: 34; radius: 6
                                color: alarmRow.riskScore > 75 ? window.theme.dangerBg : window.theme.warningBg
                                Label {
                                    anchors.centerIn: parent; text: root.getAlarmTypeText(alarmData.alarm_type)
                                    font.pixelSize: 14; font.bold: true
                                    color: window.theme.darkMode ? "#FFFFFF" : (alarmRow.riskScore > 75 ? window.theme.dangerColor : window.theme.warningColor)
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 100; height: 34; radius: 6
                                color: alarmRow.riskScore > 75 ? window.theme.dangerBg : alarmRow.riskScore > 50 ? window.theme.warningBg : window.theme.successBg
                                Label {
                                    anchors.centerIn: parent; text: alarmRow.riskScore.toFixed(1)
                                    font.pixelSize: 16; font.bold: true
                                    color: window.theme.darkMode ? "#FFFFFF" : (alarmRow.riskScore > 75 ? window.theme.dangerColor : alarmRow.riskScore > 50 ? window.theme.warningColor : window.theme.successColor)
                                }
                            }

                            Label {
                                text: alarmData.description || ""; font.pixelSize: 14; color: window.theme.textSub
                                elide: Text.ElideRight; Layout.fillWidth: true
                            }

                            Rectangle {
                                Layout.preferredWidth: 100; height: 34; radius: 6
                                color: alarmRow.alarmStatus === 0 ? window.theme.warningBg : alarmRow.alarmStatus === 1 ? window.theme.successBg : window.theme.inputBg
                                Label {
                                    anchors.centerIn: parent
                                    text: alarmRow.alarmStatus === 0 ? qsTr("未处理") : alarmRow.alarmStatus === 1 ? qsTr("已处理") : qsTr("已忽略")
                                    font.pixelSize: 14; font.bold: true
                                    color: window.theme.darkMode ? "#FFFFFF" : (alarmRow.alarmStatus === 0 ? window.theme.warningColor : alarmRow.alarmStatus === 1 ? window.theme.successColor : window.theme.textMuted)
                                }
                            }

                            RowLayout {
                                Layout.preferredWidth: 140; spacing: 4
                                visible: alarmRow.alarmStatus === 0

                                Button {
                                    text: qsTr("处理"); Layout.preferredWidth: 60; height: 34; font.pixelSize: 13
                                    background: Rectangle { radius: 6; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                                    contentItem: Label {
                                        text: parent.text; color: window.theme.btnPrimaryText; font.pixelSize: 13; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: {
                                        if (alarmService) {
                                            alarmService.handleAlarm(alarmData.id, 1)
                                            refreshAlarms()
                                        }
                                    }
                                }
                                Button {
                                    text: qsTr("忽略"); Layout.preferredWidth: 60; height: 34; font.pixelSize: 13
                                    background: Rectangle { radius: 6; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                                    contentItem: Label {
                                        text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 13
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: {
                                        if (alarmService) {
                                            alarmService.handleAlarm(alarmData.id, 2)
                                            refreshAlarms()
                                        }
                                    }
                                }
                            }

                            // 已处理的告警显示状态标签
                            Label {
                                visible: alarmRow.alarmStatus !== 0
                                text: "—"; font.pixelSize: 14; color: window.theme.textMuted
                                Layout.preferredWidth: 140
                                horizontalAlignment: Text.AlignHCenter
                            }
                        }
                    }
                }
            }
        }
    }
}

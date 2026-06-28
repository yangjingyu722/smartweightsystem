import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    color: window.theme.bgMain

    property string errorMessage: ""
    property bool loggingIn: false

    // 登录成功信号
    signal loginSuccess(int operatorId, string realName, string role)

    function doLogin() {
        if (usernameField.text.length === 0) {
            errorMessage = qsTr("请输入用户名")
            return
        }
        if (passwordField.text.length === 0) {
            errorMessage = qsTr("请输入密码")
            return
        }

        loggingIn = true
        errorMessage = ""

        if (!dbManager) {
            errorMessage = qsTr("数据库服务未初始化")
            loggingIn = false
            return
        }

        if (!dbManager.isDatabaseConnected()) {
            errorMessage = qsTr("数据库未连接，请检查本地数据库文件 (smartretail.db)")
            loggingIn = false
            return
        }

        try {
            var user = dbManager.authenticateUser(usernameField.text, passwordField.text)
            if (user && user.id) {
                loginSuccess(user.id, user.real_name || user.username, user.role || "operator")
            } else {
                errorMessage = qsTr("用户名或密码错误")
            }
        } catch(e) {
            errorMessage = qsTr("登录异常: ") + e
        }
        loggingIn = false
    }

    // 居中登录卡片
    Rectangle {
        width: 400; height: 460
        anchors.centerIn: parent
        radius: 16; color: window.theme.panelBg
        border.color: window.theme.borderColor; border.width: 1

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 40; spacing: 20

            // Logo
            ColumnLayout {
                Layout.alignment: Qt.AlignHCenter; spacing: 8
                Label {
                    text: "SmartRetail-AI"
                    font.pixelSize: 28; font.bold: true; color: window.theme.primaryColor
                    Layout.alignment: Qt.AlignHCenter
                }
                Label {
                    text: qsTr("智能收银终端系统")
                    font.pixelSize: 14; color: window.theme.textSub
                    Layout.alignment: Qt.AlignHCenter
                }
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

            // 用户名
            ColumnLayout {
                Layout.fillWidth: true; spacing: 6
                Label { text: qsTr("用户名"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: usernameField
                    Layout.fillWidth: true; height: 44; font.pixelSize: 15
                    placeholderText: qsTr("请输入用户名")
                    color: window.theme.textMain
                    background: Rectangle {
                        radius: 8; color: window.theme.inputBg
                        border.color: usernameField.activeFocus ? window.theme.primaryColor : window.theme.borderColor
                        border.width: 1
                    }
                    Keys.onReturnPressed: passwordField.forceActiveFocus()
                }
            }

            // 密码
            ColumnLayout {
                Layout.fillWidth: true; spacing: 6
                Label { text: qsTr("密码"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: passwordField
                    Layout.fillWidth: true; height: 44; font.pixelSize: 15
                    placeholderText: qsTr("请输入密码")
                    echoMode: TextInput.Password
                    color: window.theme.textMain
                    background: Rectangle {
                        radius: 8; color: window.theme.inputBg
                        border.color: passwordField.activeFocus ? window.theme.primaryColor : window.theme.borderColor
                        border.width: 1
                    }
                    Keys.onReturnPressed: doLogin()
                }
            }

            // 错误提示
            Label {
                text: root.errorMessage
                font.pixelSize: 13; color: window.theme.dangerColor
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                visible: root.errorMessage.length > 0
            }

            // 登录按钮
            Button {
                Layout.fillWidth: true; height: 48
                enabled: !root.loggingIn
                background: Rectangle {
                    radius: 10
                    color: parent.enabled ? (parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary) : window.theme.borderColor
                }
                contentItem: Label {
                    text: root.loggingIn ? qsTr("登录中...") : qsTr("登 录")
                    font.pixelSize: 17; font.bold: true
                    color: window.theme.btnPrimaryText
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                onClicked: doLogin()
            }

            // 提示
            Label {
                text: qsTr("默认账号: admin / admin123")
                font.pixelSize: 11; color: window.theme.textMuted
                Layout.alignment: Qt.AlignHCenter
            }
        }
    }

    // 底部版本信息
    Label {
        anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 20
        text: "SmartRetail-AI v1.0.0 | K1 NPU Powered"
        font.pixelSize: 11; color: window.theme.textMuted
    }
}

import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"
import "../components"

Rectangle {
    id: root
    color: "transparent"

    // 优化：添加节流定时器，减少UI更新频率
    property string weightText: "0.000"
    property string priceText: "¥ 0.00 / kg"
    property string totalText: "¥ 0.00"
    property string goodsNameText: "-"
    
    Timer {
        id: uiUpdateTimer
        interval: 100  // 每100ms更新一次UI
        repeat: true
        running: true
        onTriggered: {
            if (checkoutService) {
                // 只在值变化时更新UI
                var newWeight = checkoutService.currentWeight.toFixed(3)
                var newPrice = "¥ " + checkoutService.unitPrice.toFixed(2) + " / kg"
                var newTotal = "¥ " + checkoutService.totalAmount.toFixed(2)
                var newName = checkoutService.hasActiveOrder ? checkoutService.currentGoodsName : "-"
                
                if (root.weightText !== newWeight) root.weightText = newWeight
                if (root.priceText !== newPrice) root.priceText = newPrice
                if (root.totalText !== newTotal) root.totalText = newTotal
                if (root.goodsNameText !== newName) root.goodsNameText = newName
            }
        }
    }

    property bool cameraEnabled: true
    property int selectedPayMethod: 0  // 0=cash, 1=wechat, 2=alipay
    property var payMethods: ["cash", "wechat", "alipay"]
    property var payMethodNames: [qsTr("现金"), qsTr("微信"), qsTr("支付宝")]
    property var payMethodIcons: ["💵", "💬", "🔷"]

    RowLayout {
        anchors.fill: parent; spacing: 20

        // 左侧：视频
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 16

            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true
                radius: 12; color: window.theme.panelBg
                border.color: window.theme.borderColor; border.width: 1

                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 16; spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("实时视觉推理 (YOLOv8 NPU)")
                            font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
                        }
                        Item { Layout.fillWidth: true }
                        Rectangle {
                            width: 72; height: 26; radius: 13; color: cameraCapture && cameraCapture.active ? window.theme.successBg : window.theme.dangerBg
                            Label {
                                anchors.centerIn: parent
                                text: cameraCapture && cameraCapture.active ? "ONLINE" : "OFFLINE"
                                font.pixelSize: 13; font.bold: true
                                color: cameraCapture && cameraCapture.active ? window.theme.successColor : window.theme.dangerColor
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true; Layout.fillHeight: true
                        radius: 8; color: window.theme.codeBg
                        border.color: window.theme.borderLight; border.width: 1

                        // 摄像头（使用 V4L2 直接捕获，无需 QtMultimedia）
                        Loader {
                            id: cameraLoader
                            anchors.fill: parent; anchors.margins: 2
                            active: true
                            source: "../components/CameraView.qml"
                            onStatusChanged: {
                                if (status === Loader.Error) {
                                    console.log("[CheckoutPage] CameraView 加载失败，使用离线模式")
                                    cameraFallback.visible = true
                                }
                            }
                        }

                        // 摄像头离线时的替代显示（默认隐藏，CameraView 内部处理离线提示）
                        Rectangle {
                            id: cameraFallback
                            anchors.fill: parent; anchors.margins: 2
                            visible: false
                            color: "transparent"
                        }

                        // AI 检测框
                        Rectangle {
                            visible: false
                            x: parent.width * 0.3; y: parent.height * 0.15
                            width: parent.width * 0.35; height: parent.height * 0.55
                            color: "transparent"; border.color: window.theme.successColor; border.width: 2
                            Rectangle {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.topMargin: -26
                                width: aiLabel.width + 14; height: 24; radius: 4; color: window.theme.successColor
                                Label {
                                    id: aiLabel; anchors.centerIn: parent
                                    text: checkoutService && checkoutService.hasActiveOrder
                                          ? checkoutService.currentGoodsName + " 98.5%" : qsTr("等待识别")
                                    font.pixelSize: 13; font.bold: true; color: "#FFFFFF"
                                }
                            }
                        }

                        Rectangle {
                            anchors.top: parent.top; anchors.left: parent.left; anchors.margins: 8
                            width: 32; height: 32; radius: 6; color: "#80000000"
                            Label { anchors.centerIn: parent; text: "⚙"; color: window.theme.textSub; font.pixelSize: 16 }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: cameraConfigPopup.open() }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true; spacing: 20
                        Label { text: qsTr("重量采样率: 100Hz"); font.pixelSize: 13; color: window.theme.textMuted }
                        Label { text: qsTr("全局延迟: 85ms"); font.pixelSize: 13; color: window.theme.textMuted }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
        }

        // 右侧：结算面板
        Rectangle {
            Layout.preferredWidth: 380; Layout.fillHeight: true
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                anchors.topMargin: 14; anchors.bottomMargin: 10; spacing: 10

                // ① 重量显示
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 52; radius: 8
                    color: window.theme.inputBg; border.color: window.theme.primaryColor; border.width: 1
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                        Label { text: qsTr("称重:"); font.pixelSize: 14; color: window.theme.textMuted }
                        Item { Layout.fillWidth: true }
                        Label {
                            id: weightDisplay
                            text: root.weightText
                            font.pixelSize: 32; font.bold: true; color: window.theme.primaryColor
                            font.family: "Consolas, monospace"
                        }
                        Label { text: "kg"; font.pixelSize: 14; color: window.theme.textMuted; Layout.alignment: Qt.AlignBottom; Layout.bottomMargin: 4 }
                    }
                }

                // ② 商品信息 + 应付总计
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 110; radius: 8
                    color: window.theme.inputBg; border.color: window.theme.borderColor; border.width: 1
                    ColumnLayout {
                        anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14
                        anchors.topMargin: 10; anchors.bottomMargin: 10; spacing: 6
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("商品"); font.pixelSize: 13; color: window.theme.textSub }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: root.goodsNameText
                                font.pixelSize: 15; font.bold: true; color: window.theme.textMain
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("单价"); font.pixelSize: 13; color: window.theme.textSub }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: root.priceText
                                font.pixelSize: 14; color: window.theme.warningColor
                            }
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("应付总计"); font.pixelSize: 15; font.bold: true; color: window.theme.textSub }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: root.totalText
                                font.pixelSize: 30; font.bold: true; color: window.theme.primaryColor
                            }
                        }
                    }
                }

                // ③ 操作按钮行
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    Button {
                        text: qsTr("去皮"); Layout.fillWidth: true; height: 30
                        background: Rectangle { radius: 6; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: { if (sensorComm) sensorComm.tareWeight() }
                    }
                    Button {
                        text: qsTr("重置"); Layout.fillWidth: true; height: 30
                        background: Rectangle { radius: 6; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: { if (checkoutService) { checkoutService.reset(); cartModel.clear() } }
                    }
                    Button {
                        text: qsTr("+ 添加"); Layout.preferredWidth: 76; height: 30
                        background: Rectangle { radius: 6; color: parent.pressed ? "#059669" : window.theme.successColor }
                        contentItem: Label {
                            text: parent.text; color: "#FFFFFF"; font.pixelSize: 12; font.bold: true
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            addName.text = ""; addQty.text = ""; addPrice.text = ""
                            addUnit.currentIndex = 0; addItemPopup.open()
                        }
                    }
                }

                // ④ 购物清单
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 80
                    radius: 8; color: window.theme.inputBg
                    border.color: window.theme.borderColor; border.width: 1
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 8; spacing: 4

                        Label { text: qsTr("购物清单"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted }

                        RowLayout {
                            Layout.fillWidth: true; spacing: 4
                            Label { text: qsTr("商品"); font.pixelSize: 11; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 90 }
                            Label { text: qsTr("数量"); font.pixelSize: 11; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                            Label { text: qsTr("小计"); font.pixelSize: 11; font.bold: true; color: window.theme.textMuted; Layout.fillWidth: true }
                        }

                        ListView {
                            Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                            model: ListModel { id: cartModel }
                            delegate: Rectangle {
                                width: parent.width; height: 26; radius: 3
                                color: index % 2 === 0 ? window.theme.panelBg : "transparent"
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 4; anchors.rightMargin: 4; spacing: 4
                                    Label { text: name; font.pixelSize: 12; color: window.theme.textMain; Layout.preferredWidth: 90; elide: Text.ElideRight }
                                    Label { text: qty; font.pixelSize: 12; color: window.theme.textSub; Layout.preferredWidth: 80 }
                                    Label { text: subTotal; font.pixelSize: 12; font.bold: true; color: window.theme.primaryColor; Layout.fillWidth: true }
                                }
                            }
                        }
                    }
                }

                // ⑤ 支付方式选择
                RowLayout {
                    Layout.fillWidth: true; spacing: 6
                    Label { text: qsTr("支付:"); font.pixelSize: 13; color: window.theme.textMuted }
                    Repeater {
                        model: 3
                        delegate: Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 32; radius: 6
                            property bool selected: root.selectedPayMethod === index
                            color: selected ? window.theme.primaryColor : window.theme.inputBg
                            border.color: selected ? window.theme.primaryColor : window.theme.borderColor
                            border.width: 1
                            Label {
                                anchors.centerIn: parent
                                text: root.payMethodIcons[index] + " " + root.payMethodNames[index]
                                font.pixelSize: 12; font.bold: selected
                                color: selected ? "#0F172A" : window.theme.textSub
                            }
                            MouseArea {
                                anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedPayMethod = index
                            }
                        }
                    }
                }

                // ⑥ 确认结算
                Button {
                    text: qsTr("确认结算"); Layout.fillWidth: true; height: 44
                    font.pixelSize: 17; font.bold: true
                    enabled: checkoutService && checkoutService.hasActiveOrder && checkoutService.currentWeight > 0
                    background: Rectangle {
                        radius: 8
                        color: parent.enabled ? (parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary) : window.theme.borderColor
                    }
                    contentItem: Label {
                        text: parent.text
                        color: parent.enabled ? window.theme.btnPrimaryText : window.theme.textMuted
                        font: parent.font
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (!checkoutService) return
                        cartModel.append({
                            "name": checkoutService.currentGoodsName,
                            "qty": checkoutService.currentWeight.toFixed(3) + " kg",
                            "subTotal": "¥" + checkoutService.totalAmount.toFixed(2)
                        })
                        checkoutService.checkout(window.operatorId || 1, root.payMethods[root.selectedPayMethod])
                        // 根据支付方式显示对应二维码
                        paymentPopup.showPayment(root.selectedPayMethod, checkoutService.totalAmount)
                    }
                }

                // ⑥ 取消订单
                Button {
                    text: qsTr("取消订单"); Layout.fillWidth: true; height: 28; font.pixelSize: 12
                    visible: checkoutService && checkoutService.hasActiveOrder
                    background: Rectangle { radius: 6; color: parent.pressed ? "#991B1B" : window.theme.dangerBg }
                    contentItem: Label {
                        text: parent.text; color: window.theme.dangerColor; font: parent.font
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: { if (checkoutService) checkoutService.cancelOrder() }
                }
            }
        }
    }

    // 手动添加商品弹窗
    Popup {
        id: addItemPopup
        x: (root.width - width) / 2; y: (root.height - height) / 2
        width: 380; height: 340
        modal: true; closePolicy: Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.successColor; border.width: 2
        }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 20; spacing: 14

            Label {
                text: qsTr("手动添加商品")
                font.pixelSize: 18; font.bold: true; color: window.theme.successColor
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

            ColumnLayout { spacing: 4
                Label { text: qsTr("商品名称"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: addName; Layout.fillWidth: true; height: 36; font.pixelSize: 14
                    placeholderText: qsTr("如：苹果"); color: window.theme.textMain
                    background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: addName.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                }
            }

            RowLayout { spacing: 12
                ColumnLayout { Layout.fillWidth: true; spacing: 4
                    Label { text: qsTr("数量/重量"); font.pixelSize: 13; color: window.theme.textSub }
                    TextField {
                        id: addQty; Layout.fillWidth: true; height: 36; font.pixelSize: 14
                        placeholderText: "0.00"; color: window.theme.textMain
                        inputMethodHints: Qt.ImhDigitsOnly
                        background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: addQty.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                    }
                }
                ColumnLayout { Layout.fillWidth: true; spacing: 4
                    Label { text: qsTr("单位"); font.pixelSize: 13; color: window.theme.textSub }
                    ComboBox {
                        id: addUnit; Layout.fillWidth: true; height: 36
                        model: ["kg", qsTr("个")]
                        font.pixelSize: 14
                    }
                }
            }

            ColumnLayout { spacing: 4
                Label { text: qsTr("单价 (元)"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: addPrice; Layout.fillWidth: true; height: 36; font.pixelSize: 14
                    placeholderText: "0.00"; color: window.theme.textMain
                    inputMethodHints: Qt.ImhDigitsOnly
                    background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: addPrice.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout { spacing: 12
                Button {
                    text: qsTr("添加到清单"); Layout.fillWidth: true; height: 40
                    background: Rectangle { radius: 8; color: parent.pressed ? "#059669" : window.theme.successColor }
                    contentItem: Label {
                        text: parent.text; color: "#FFFFFF"; font.pixelSize: 15; font.bold: true
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        var n = addName.text; var q = parseFloat(addQty.text); var p = parseFloat(addPrice.text)
                        if (n.length === 0 || isNaN(q) || isNaN(p)) return
                        var unitStr = addUnit.currentIndex === 0 ? " kg" : " 个"
                        var sub = q * p
                        if (checkoutService) {
                            checkoutService.addManualItem(n, q, p)
                        }
                        cartModel.append({
                            "name": n,
                            "qty": q.toFixed(addUnit.currentIndex === 0 ? 3 : 0) + unitStr,
                            "subTotal": "¥" + sub.toFixed(2)
                        })
                        addItemPopup.close()
                    }
                }
                Button {
                    text: qsTr("取消"); Layout.fillWidth: true; height: 40
                    background: Rectangle { radius: 8; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                    contentItem: Label {
                        text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 15
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: addItemPopup.close()
                }
            }
        }
    }

    // 摄像头配置弹窗
    Popup {
        id: cameraConfigPopup
        x: (root.width - width) / 2; y: (root.height - height) / 2
        width: 380; height: 240
        modal: true; closePolicy: Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1
        }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 20; spacing: 16
            Label { text: qsTr("摄像头配置"); font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor }
            Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

            RowLayout {
                Layout.fillWidth: true; spacing: 8
                Label { text: qsTr("摄像头:"); font.pixelSize: 14; color: window.theme.textSub; Layout.preferredWidth: 80 }
                Switch {
                    id: cameraSwitch
                    checked: root.cameraEnabled
                    onCheckedChanged: root.cameraEnabled = checked
                }
                Label {
                    text: root.cameraEnabled ? qsTr("已开启") : qsTr("已关闭")
                    font.pixelSize: 14; color: root.cameraEnabled ? window.theme.successColor : window.theme.dangerColor
                }
            }

            Label {
                text: root.cameraEnabled
                      ? qsTr("正在使用系统默认摄像头")
                      : qsTr("摄像头已关闭，点击开关开启")
                font.pixelSize: 12; color: window.theme.textMuted
                Layout.fillWidth: true
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true; spacing: 12
                Button {
                    text: qsTr("确定"); Layout.fillWidth: true; height: 38
                    background: Rectangle { radius: 8; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                    contentItem: Label {
                        text: parent.text; color: window.theme.btnPrimaryText; font.pixelSize: 14; font.bold: true
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: cameraConfigPopup.close()
                }
            }
        }
    }

    // 支付二维码弹窗
    Popup {
        id: paymentPopup
        x: (root.width - width) / 2
        y: (root.height - height) / 2
        width: 320
        height: 420
        modal: true
        closePolicy: Popup.NoAutoClose

        property int payMethod: 0
        property real payAmount: 0
        property bool showSuccess: false

        function showPayment(method, amount) {
            payMethod = method
            payAmount = amount
            showSuccess = false
            open()
            // 3秒后显示支付成功，然后关闭
            successTimer.start()
        }

        background: Rectangle {
            radius: 16
            color: window.theme.panelBg
            border.color: window.theme.primaryColor
            border.width: 2
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 16

            // 标题
            Label {
                text: paymentPopup.showSuccess ? qsTr("支付成功") : (paymentPopup.payMethod === 0 ? qsTr("现金支付") : (paymentPopup.payMethod === 1 ? qsTr("微信支付") : qsTr("支付宝支付")))
                font.pixelSize: 20
                font.bold: true
                color: paymentPopup.showSuccess ? window.theme.successColor : window.theme.primaryColor
                Layout.alignment: Qt.AlignHCenter
            }

            // 金额显示
            Label {
                text: "¥ " + paymentPopup.payAmount.toFixed(2)
                font.pixelSize: 36
                font.bold: true
                color: window.theme.primaryColor
                Layout.alignment: Qt.AlignHCenter
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 12
                color: "white"

                // 二维码图片或成功图标
                Image {
                    anchors.centerIn: parent
                    width: 200
                    height: 200
                    fillMode: Image.PreserveAspectFit
                    visible: !paymentPopup.showSuccess && paymentPopup.payMethod > 0
                    source: {
                        if (paymentPopup.payMethod === 1) return "qrc:/wechatpaycode.jpg"
                        if (paymentPopup.payMethod === 2) return "qrc:/ZhiFuBaoPayCode.jpg"
                        return ""
                    }
                }

                // 现金支付提示
                Label {
                    anchors.centerIn: parent
                    visible: !paymentPopup.showSuccess && paymentPopup.payMethod === 0
                    text: "💵\n" + qsTr("请支付现金")
                    font.pixelSize: 18
                    color: window.theme.textMain
                    horizontalAlignment: Text.AlignHCenter
                }

                // 支付成功图标
                Column {
                    anchors.centerIn: parent
                    visible: paymentPopup.showSuccess
                    spacing: 10

                    Label {
                        text: "✅"
                        font.pixelSize: 64
                        anchors.horizontalCenter: parent.horizontalCenter
                    }

                    Label {
                        text: qsTr("支付成功！")
                        font.pixelSize: 22
                        font.bold: true
                        color: window.theme.successColor
                        anchors.horizontalCenter: parent.horizontalCenter
                    }

                    Label {
                        text: qsTr("感谢您的购买")
                        font.pixelSize: 14
                        color: window.theme.textMuted
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }

            // 关闭按钮
            Button {
                text: paymentPopup.showSuccess ? qsTr("完成") : qsTr("取消")
                Layout.fillWidth: true
                height: 40
                background: Rectangle {
                    radius: 8
                    color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary
                }
                contentItem: Label {
                    text: parent.text
                    color: window.theme.btnPrimaryText
                    font.pixelSize: 15
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    paymentPopup.close()
                    if (paymentPopup.showSuccess) {
                        checkoutService.reset()
                        cartModel.clear()
                    }
                }
            }
        }

        // 3秒后显示支付成功
        Timer {
            id: successTimer
            interval: 3000
            repeat: false
            onTriggered: {
                paymentPopup.showSuccess = true
            }
        }
    }
}

import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"
import "../components"

Rectangle {
    id: root
    color: "transparent"

    // 优化：移除 100ms 轮询定时器，改用信号驱动的属性绑定
    property string weightText: checkoutService ? checkoutService.currentWeight.toFixed(3) : "0.000"
    property string priceText: checkoutService ? ("¥ " + checkoutService.unitPrice.toFixed(2) + " / kg") : "¥ 0.00 / kg"
    property string totalText: checkoutService ? ("¥ " + checkoutService.totalAmount.toFixed(2)) : "¥ 0.00"
    property string goodsNameText: (checkoutService && checkoutService.hasActiveOrder) ? checkoutService.currentGoodsName : "-"

    // 结算状态提示
    property string checkoutStatusText: ""
    property bool checkoutStatusIsError: false

    function showCheckoutStatus(msg, isError) {
        checkoutStatusText = msg
        checkoutStatusIsError = isError
        checkoutStatusToast.visible = true
        checkoutStatusTimer.restart()
    }

    // 优化：监听 checkoutSuccess 信号，异步处理结算成功后的 UI 更新
    Connections {
        target: checkoutService
        function onCheckoutStarted() {
            // 结算开始时显示加载状态
            root.showCheckoutStatus(qsTr("正在结算..."), false)
        }
        function onCheckoutSuccess(orderNo, amount) {
            // 结算成功后更新购物清单和弹窗
            var payMethod = root.payMethods[root.selectedPayMethod]
            cartModel.append({
                "name": checkoutService.currentGoodsName,
                "qty": checkoutService.currentWeight.toFixed(3) + " kg",
                "subTotal": "¥" + amount.toFixed(2)
            })
            if (payMethod === "cash") {
                cashSuccessPopup.open()
            } else {
                paymentPopup.showPayment(root.selectedPayMethod, amount)
            }
        }
        function onCheckoutFailed(reason) {
            root.showCheckoutStatus(qsTr("结算失败: ") + reason, true)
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

                        // AI 识别状态标签（检测框由 CameraView 内部动态渲染）
                        Rectangle {
                            visible: visionComm && visionComm.connected && visionComm.hasDetection
                            anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 8
                            width: aiBadgeLabel.contentWidth + 16; height: 28; radius: 6
                            color: visionComm && visionComm.handDetected ? window.theme.dangerColor : window.theme.successColor

                            Label {
                                id: aiBadgeLabel; anchors.centerIn: parent
                                text: visionComm && visionComm.handDetected
                                     ? qsTr("⚠ 检测到手部!")
                                     : (visionComm && visionComm.goodsNameCn.length > 0
                                        ? visionComm.goodsNameCn + " " + Math.round(visionComm.confidence * 100) + "%"
                                        : qsTr("识别中"))
                                font.pixelSize: 12; font.bold: true; color: "#FFFFFF"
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
                    text: checkoutService && checkoutService.isCheckoutBusy ? qsTr("结算中...") : qsTr("确认结算")
                    Layout.fillWidth: true; height: 44
                    font.pixelSize: 17; font.bold: true
                    // 优化：结算进行中时禁用按钮，防止重复点击
                    enabled: checkoutService && !checkoutService.isCheckoutBusy && checkoutService.hasActiveOrder && checkoutService.currentWeight > 0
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
                        if (!checkoutService.hasActiveOrder || checkoutService.currentWeight <= 0) return
                        if (checkoutService.isCheckoutBusy) return
                        var payMethod = root.payMethods[root.selectedPayMethod]
                        // 优化：checkout 现在是异步的，成功后通过 onCheckoutSuccess 信号处理
                        checkoutService.checkout(window.operatorId || 1, payMethod)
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
        closePolicy: Popup.CloseOnPressOutside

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
        closePolicy: Popup.CloseOnPressOutside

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

    // 现金支付成功弹窗
    Popup {
        id: cashSuccessPopup
        x: (root.width - width) / 2; y: (root.height - height) / 2
        width: 300; height: 200
        closePolicy: Popup.NoAutoClose

        background: Rectangle {
            radius: 16; color: window.theme.panelBg
            border.color: window.theme.successColor; border.width: 2
        }
        ColumnLayout {
            anchors.fill: parent; anchors.margins: 24; spacing: 16
            Label { text: "✅"; font.pixelSize: 48; Layout.alignment: Qt.AlignHCenter }
            Label {
                text: qsTr("现金收款成功"); font.pixelSize: 20; font.bold: true
                color: window.theme.successColor; Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: qsTr("请收取现金并找零"); font.pixelSize: 14
                color: window.theme.textMuted; Layout.alignment: Qt.AlignHCenter
            }
            Button {
                text: qsTr("完成"); Layout.fillWidth: true; height: 40
                background: Rectangle { radius: 8; color: window.theme.successColor }
                contentItem: Label {
                    text: parent.text; color: "#FFFFFF"; font.pixelSize: 15; font.bold: true
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    cashSuccessPopup.close()
                    if (checkoutService) checkoutService.reset()
                    cartModel.clear()
                }
            }
        }
        Timer {
            id: cashTimer
            interval: 2000; repeat: false
            onTriggered: {
                cashSuccessPopup.close()
                if (checkoutService) checkoutService.reset()
                cartModel.clear()
            }
        }
        onOpened: cashTimer.start()
        onClosed: cashTimer.stop()
    }

    // 二维码支付弹窗(微信/支付宝)
    Popup {
        id: paymentPopup
        x: (root.width - 320) / 2
        y: (root.height - 380) / 2
        width: 320
        height: 380
        closePolicy: Popup.CloseOnPressOutside

        property int payMethod: 1
        property real payAmount: 0

        function showPayment(method, amount) {
            payMethod = method
            payAmount = amount
            open()
            qrSuccessTimer.start()
        }

        background: Rectangle {
            radius: 16
            color: window.theme.panelBg
            border.color: window.theme.primaryColor
            border.width: 2
        }

        Column {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 12

            Label {
                text: paymentPopup.payMethod === 1 ? "微信支付" : "支付宝支付"
                font.pixelSize: 18; font.bold: true
                color: window.theme.primaryColor
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Label {
                text: "¥ " + paymentPopup.payAmount.toFixed(2)
                font.pixelSize: 28; font.bold: true
                color: window.theme.primaryColor
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Rectangle {
                width: 280; height: 200
                radius: 8; color: "#FFFFFF"
                anchors.horizontalCenter: parent.horizontalCenter
                Image {
                    anchors.centerIn: parent
                    width: 180; height: 180
                    fillMode: Image.PreserveAspectFit
                    source: paymentPopup.payMethod === 1 ? "qrc:/wechatpaycode.jpg" : "qrc:/ZhiFuBaoPayCode.jpg"
                    onStatusChanged: {
                        if (status === Image.Error) {
                            qrLabel.visible = true
                        }
                    }
                }
                Label {
                    id: qrLabel
                    anchors.centerIn: parent
                    visible: false
                    text: "二维码加载失败"
                    color: window.theme.dangerColor
                }
            }

            Button {
                text: qsTr("关闭"); width: 280; height: 36
                anchors.horizontalCenter: parent.horizontalCenter
                background: Rectangle { radius: 6; color: window.theme.btnSecondary }
                contentItem: Label {
                    text: parent.text; color: window.theme.btnSecondaryText
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    qrSuccessTimer.stop()
                    paymentPopup.close()
                }
            }
        }

        Timer {
            id: qrSuccessTimer
            interval: 2000; repeat: false
            onTriggered: paymentPopup.close()
        }
    }

    // 结算状态 Toast 提示
    Rectangle {
        id: checkoutStatusToast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        width: statusLabel.contentWidth + 32
        height: 40
        radius: 8
        color: checkoutStatusIsError ? window.theme.dangerBg : window.theme.successBg
        border.color: checkoutStatusIsError ? window.theme.dangerColor : window.theme.successColor
        border.width: 1
        visible: false
        z: 1000

        Label {
            id: statusLabel
            anchors.centerIn: parent
            text: checkoutStatusText
            font.pixelSize: 14
            font.bold: true
            color: checkoutStatusIsError ? window.theme.dangerColor : window.theme.successColor
        }

        Timer {
            id: checkoutStatusTimer
            interval: 3000; repeat: false
            onTriggered: checkoutStatusToast.visible = false
        }
    }
}

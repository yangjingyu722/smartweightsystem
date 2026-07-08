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
    // 单价文本根据计价方式动态显示: 称重=¥x.xx/kg, 计件=¥x.xx/个
    property string priceText: {
        if (!checkoutService || !checkoutService.hasActiveOrder) return "¥ 0.00"
        var unit = checkoutService.goodsUnit
        var unitLabel = (unit === "个") ? "/个" : "/kg"
        return "¥ " + checkoutService.unitPrice.toFixed(2) + " " + unitLabel
    }
    property string totalText: checkoutService ? ("¥ " + checkoutService.totalAmount.toFixed(2)) : "¥ 0.00"
    property string cartTotalText: checkoutService ? ("¥ " + checkoutService.cartTotal.toFixed(2)) : "¥ 0.00"
    property int cartItemCount: checkoutService ? checkoutService.cartCount : 0
    property string goodsNameText: (checkoutService && checkoutService.hasActiveOrder) ? checkoutService.currentGoodsName : "-"
    // 当前商品是否为称重计价
    property bool isCurrentPricedByWeight: checkoutService ? checkoutService.isPricedByWeight : true

    // 测距数据：从 sensorComm 绑定 currentDistance 属性
    property string distanceText: {
        if (!sensorComm || !sensorComm.connected) return "离线"
        var d = sensorComm.currentDistance
        if (d > 0) return d.toFixed(0) + " mm"
        return "无数据"
    }

    // 结算状态提示
    property string checkoutStatusText: ""
    property bool checkoutStatusIsError: false

    // 快捷键支持
    Shortcut {
        sequence: "F1"
        onActivated: { if (sensorComm) sensorComm.tareWeight() }
    }
    Shortcut {
        sequence: "F2"
        onActivated: { if (checkoutService) checkoutService.reset() }
    }
    Shortcut {
        sequence: "F3"
        onActivated: {
            if (checkoutService && checkoutService.hasActiveOrder &&
                (checkoutService.isPricedByWeight ? (checkoutService.currentWeight > 0) : true))
                checkoutService.addToCart()
        }
    }
    Shortcut {
        sequence: "F4"
        onActivated: {
            if (checkoutService && !checkoutService.isCheckoutBusy) {
                var payMethod = root.payMethods[root.selectedPayMethod]
                checkoutService.checkout(window.operatorId || 1, payMethod)
            }
        }
    }
    Shortcut {
        sequences: ["F5"]
        onActivated: { root.selectedPayMethod = (root.selectedPayMethod + 1) % 3 }
    }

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
            // 结算成功后弹窗
            var payMethod = root.payMethods[root.selectedPayMethod]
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
            Layout.preferredWidth: 400; Layout.fillHeight: true
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                anchors.topMargin: 12; anchors.bottomMargin: 8; spacing: 6

                // ① 重量 + 测距 合并为一行
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 48; radius: 8
                    color: window.theme.inputBg; border.color: window.theme.primaryColor; border.width: 1
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12; spacing: 6
                        // 重量
                        Label { text: qsTr("称重:"); font.pixelSize: 13; color: window.theme.textMuted }
                        Label {
                            text: root.weightText
                            font.pixelSize: 26; font.bold: true; color: window.theme.primaryColor
                            font.family: "Consolas, monospace"
                        }
                        Label { text: "kg"; font.pixelSize: 12; color: window.theme.textMuted; Layout.alignment: Qt.AlignBottom; Layout.bottomMargin: 6 }
                        Item { Layout.fillWidth: true }
                        // 测距
                        Label { text: qsTr("测距:"); font.pixelSize: 12; color: window.theme.textMuted }
                        Label {
                            text: root.distanceText
                            font.pixelSize: 15; font.bold: true; color: window.theme.warningColor
                            font.family: "Consolas, monospace"
                        }
                    }
                }

                // ② 商品信息 + 单价 + 应付总计 (紧凑布局)
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 72; radius: 8
                    color: window.theme.inputBg; border.color: window.theme.borderColor; border.width: 1
                    ColumnLayout {
                        anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                        anchors.topMargin: 6; anchors.bottomMargin: 6; spacing: 2
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("商品"); font.pixelSize: 12; color: window.theme.textSub }
                            Label {
                                text: root.goodsNameText; font.pixelSize: 14; font.bold: true; color: window.theme.textMain
                                Layout.fillWidth: true; elide: Text.ElideRight; horizontalAlignment: Text.AlignRight
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 6
                            Label { text: qsTr("单价"); font.pixelSize: 12; color: window.theme.textSub }
                            Label {
                                text: root.priceText; font.pixelSize: 13; color: window.theme.warningColor
                            }
                            Item { Layout.fillWidth: true }
                            Rectangle { width: 1; height: 16; color: window.theme.borderColor }
                            Label { text: qsTr("应付"); font.pixelSize: 14; font.bold: true; color: window.theme.textSub }
                            Label {
                                text: root.totalText; font.pixelSize: 22; font.bold: true; color: window.theme.primaryColor
                            }
                        }
                    }
                }

                // ③ 条形码输入（扫码枪/手动输入）
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 36; radius: 8
                    color: window.theme.inputBg; border.color: barcodeInput.activeFocus ? window.theme.primaryColor : window.theme.borderColor
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 6

                        Label { text: "📦"; font.pixelSize: 14 }
                        TextField {
                            id: barcodeInput
                            Layout.fillWidth: true; height: 32
                            font.pixelSize: 13; color: window.theme.textMain
                            placeholderText: qsTr("扫描/输入条形码...")
                            font.family: "Consolas, monospace"
                            background: Rectangle { color: "transparent" }

                            onAccepted: {
                                if (text.length > 0) {
                                    var matched = checkoutService.setGoodsByBarcode(text)
                                    if (matched) {
                                        root.showCheckoutStatus(qsTr("已识别: ") + checkoutService.currentGoodsName, false)
                                    } else {
                                        root.showCheckoutStatus(qsTr("条形码未匹配: ") + text, true)
                                    }
                                    text = ""
                                }
                            }

                            // 失焦时自动清空
                            onActiveFocusChanged: {
                                if (!activeFocus) text = ""
                            }
                        }

                        Button {
                            text: qsTr("查找"); Layout.preferredWidth: 44; height: 28
                            background: Rectangle { radius: 4; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                            contentItem: Label {
                                text: parent.text; color: window.theme.btnPrimaryText; font.pixelSize: 11; font.bold: true
                                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (barcodeInput.text.length > 0) {
                                    var matched = checkoutService.setGoodsByBarcode(barcodeInput.text)
                                    if (matched) {
                                        root.showCheckoutStatus(qsTr("已识别: ") + checkoutService.currentGoodsName, false)
                                    } else {
                                        root.showCheckoutStatus(qsTr("条形码未匹配: ") + barcodeInput.text, true)
                                    }
                                    barcodeInput.text = ""
                                }
                            }
                        }
                    }
                }

                // ④ 操作按钮 + 加入购物车 (合并为一行)
                RowLayout {
                    Layout.fillWidth: true; spacing: 6
                    Button {
                        text: qsTr("去皮 F1"); Layout.fillWidth: true; height: 32
                        background: Rectangle { radius: 6; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 11
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: { if (sensorComm) sensorComm.tareWeight() }
                    }
                    Button {
                        text: qsTr("重置 F2"); Layout.fillWidth: true; height: 32
                        background: Rectangle { radius: 6; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 11
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: { if (checkoutService) checkoutService.reset() }
                    }
                    Button {
                        text: qsTr("+手动"); Layout.fillWidth: true; height: 32
                        background: Rectangle { radius: 6; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnSecondaryText; font.pixelSize: 11
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            addName.text = ""; addQty.text = ""; addPrice.text = ""
                            addUnit.currentIndex = 0; addItemPopup.open()
                        }
                    }
                    Button {
                        text: qsTr("🛒加入 F3"); Layout.preferredWidth: 72; height: 32
                        enabled: checkoutService && checkoutService.hasActiveOrder &&
                                 (checkoutService.isPricedByWeight ? (checkoutService.currentWeight > 0) : true)
                        background: Rectangle {
                            radius: 6
                            color: parent.enabled ? (parent.pressed ? "#059669" : window.theme.successColor) : window.theme.borderColor
                        }
                        contentItem: Label {
                            text: parent.text
                            color: parent.enabled ? "#FFFFFF" : window.theme.textMuted
                            font.pixelSize: 11; font.bold: true
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            if (checkoutService) checkoutService.addToCart()
                        }
                    }
                }

                // ⑤ 购物清单 (扩大显示区域)
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 120
                    radius: 8; color: window.theme.inputBg
                    border.color: window.theme.borderColor; border.width: 1
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 6; spacing: 3

                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("购物清单"); font.pixelSize: 12; font.bold: true; color: window.theme.textMuted }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: root.cartItemCount > 0 ? (root.cartItemCount + " 件 | " + root.cartTotalText) : ""
                                font.pixelSize: 11; font.bold: true; color: window.theme.primaryColor
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true; spacing: 4
                            Label { text: qsTr("商品"); font.pixelSize: 10; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                            Label { text: qsTr("数量/重量"); font.pixelSize: 10; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 70 }
                            Label { text: qsTr("单价"); font.pixelSize: 10; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 60 }
                            Label { text: qsTr("小计"); font.pixelSize: 10; font.bold: true; color: window.theme.textMuted; Layout.fillWidth: true }
                            Label { text: ""; font.pixelSize: 10; Layout.preferredWidth: 24 }
                        }

                        ListView {
                            id: cartListView
                            Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                            model: checkoutService ? checkoutService.cartItems : []
                            delegate: Rectangle {
                                width: cartListView.width; height: 26; radius: 3
                                color: index % 2 === 0 ? window.theme.panelBg : "transparent"
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 2; anchors.rightMargin: 2; spacing: 4
                                    Label { text: modelData.name; font.pixelSize: 12; color: window.theme.textMain; Layout.preferredWidth: 80; elide: Text.ElideRight }
                                    // 数量/重量: 称重商品显示 "x.xxx kg", 计件商品显示 "N 个"
                                    Label { text: modelData.qtyText; font.pixelSize: 11; color: window.theme.textSub; Layout.preferredWidth: 70 }
                                    Label { text: modelData.unitPriceText; font.pixelSize: 11; color: window.theme.warningColor; Layout.preferredWidth: 60 }
                                    Label { text: modelData.subtotalText; font.pixelSize: 12; font.bold: true; color: window.theme.primaryColor; Layout.fillWidth: true }
                                    Rectangle {
                                        Layout.preferredWidth: 22; Layout.preferredHeight: 22; radius: 4
                                        color: "#991B1B"
                                        Label { anchors.centerIn: parent; text: "×"; color: "#FFFFFF"; font.pixelSize: 12; font.bold: true }
                                        MouseArea {
                                            anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                                            onClicked: { if (checkoutService) checkoutService.removeFromCart(index) }
                                        }
                                    }
                                }
                            }
                        }

                        // 空购物车提示
                        Label {
                            visible: root.cartItemCount === 0
                            text: qsTr("购物车为空，请识别商品后点击\"加入购物车\"")
                            font.pixelSize: 12; color: window.theme.textMuted
                            Layout.alignment: Qt.AlignHCenter
                            Layout.fillHeight: root.cartItemCount === 0
                            Layout.preferredHeight: root.cartItemCount === 0 ? -1 : 0
                        }
                    }
                }

                // ⑥ 支付方式选择
                RowLayout {
                    Layout.fillWidth: true; spacing: 4
                    Repeater {
                        model: 3
                        delegate: Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 30; radius: 6
                            property bool selected: root.selectedPayMethod === index
                            color: selected ? window.theme.primaryColor : window.theme.inputBg
                            border.color: selected ? window.theme.primaryColor : window.theme.borderColor
                            border.width: 1
                            Label {
                                anchors.centerIn: parent
                                text: root.payMethodIcons[index] + " " + root.payMethodNames[index]
                                font.pixelSize: 11; font.bold: selected
                                color: selected ? "#0F172A" : window.theme.textSub
                            }
                            MouseArea {
                                anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                                onClicked: root.selectedPayMethod = index
                            }
                        }
                    }
                }

                // ⑦ 确认结算 (结算整个购物车)
                Button {
                    text: checkoutService && checkoutService.isCheckoutBusy ? qsTr("结算中...") : qsTr("确认结算 F4 (%1)").arg(root.cartTotalText)
                    Layout.fillWidth: true; height: 40
                    font.pixelSize: 16; font.bold: true
                    // 购物车有商品 或 当前有有效订单时可结算
                    // 称重商品需要重量 > 0; 计件商品只需有有效订单
                    enabled: checkoutService && !checkoutService.isCheckoutBusy &&
                             ((checkoutService.cartCount > 0) ||
                              (checkoutService.hasActiveOrder &&
                               (checkoutService.isPricedByWeight ? (checkoutService.currentWeight > 0) : true)))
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
                        if (checkoutService.isCheckoutBusy) return
                        var payMethod = root.payMethods[root.selectedPayMethod]
                        checkoutService.checkout(window.operatorId || 1, payMethod)
                    }
                }

                // ⑧ 取消订单
                Button {
                    text: qsTr("取消订单"); Layout.fillWidth: true; height: 24; font.pixelSize: 11
                    visible: checkoutService && checkoutService.hasActiveOrder
                    background: Rectangle { radius: 4; color: parent.pressed ? "#991B1B" : window.theme.dangerBg }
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
                    Label {
                        text: addUnit.currentIndex === 1 ? qsTr("数量 (个)") : qsTr("重量 (kg)")
                        font.pixelSize: 13; color: window.theme.textSub
                    }
                    TextField {
                        id: addQty; Layout.fillWidth: true; height: 36; font.pixelSize: 14
                        placeholderText: addUnit.currentIndex === 1 ? "0" : "0.00"; color: window.theme.textMain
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
                        if (checkoutService) {
                            // 根据选择的单位传参: kg=称重, 个=计件
                            var unit = addUnit.currentIndex === 1 ? "个" : "kg"
                            checkoutService.addCustomToCart(n, q, p, unit)
                        }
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
                }
            }
        }
        Timer {
            id: cashTimer
            interval: 2000; repeat: false
            onTriggered: {
                cashSuccessPopup.close()
                if (checkoutService) checkoutService.reset()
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
                    if (checkoutService) checkoutService.reset()
                }
            }
        }

        Timer {
            id: qrSuccessTimer
            interval: 2000; repeat: false
            onTriggered: {
                paymentPopup.close()
                if (checkoutService) checkoutService.reset()
            }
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

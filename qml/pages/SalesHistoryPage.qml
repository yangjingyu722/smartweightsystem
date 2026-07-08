import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    color: "transparent"

    property var ordersList: []
    property var selectedOrder: null
    property int todayOrderCount: 0
    property real todaySalesAmount: 0.0
    property int totalOrderCount: 0

    Component.onCompleted: refreshOrders()

    // 页面可见时自动刷新
    onVisibleChanged: {
        if (visible) {
            console.log("[SalesHistoryPage] 页面可见，自动刷新数据")
            refreshOrders()
        }
    }

    function refreshOrders() {
        if (!asyncDbReader) return
        // 全部使用异步加载，避免阻塞 UI 线程
        asyncDbReader.fetchRecentOrders(100)
        asyncDbReader.fetchTotalOrderCount()
        // 今日统计也通过 MQTT 已有的统计数据获取（避免同步 DB 调用）
        if (mqttClient) {
            todaySalesAmount = mqttClient.todaySales
            todayOrderCount = mqttClient.todayOrders
        }
    }

    // 异步结果接收
    Connections {
        target: asyncDbReader
        function onRecentOrdersResult(orders) {
            root.ordersList = orders
        }
        function onTotalOrderCountResult(count) {
            root.totalOrderCount = count
        }
    }

    // 监听统计数据更新（来自 MQTT 心跳同步）
    Connections {
        target: mqttClient
        function onStatsUpdated() {
            todaySalesAmount = mqttClient.todaySales
            todayOrderCount = mqttClient.todayOrders
        }
    }

    ColumnLayout {
        anchors.fill: parent; spacing: 20

        // 顶部统计
        RowLayout {
            Layout.fillWidth: true; spacing: 20
            Repeater {
                model: ListModel {
                    ListElement { title: qsTr("今日订单数"); val: "0"; clr: "#00E5FF" }
                    ListElement { title: qsTr("今日营业额"); val: "¥ 0.00"; clr: "#10B981" }
                    ListElement { title: qsTr("历史总订单"); val: "0"; clr: "#F59E0B" }
                }
                delegate: Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: 90
                    radius: 12; color: window.theme.panelBg
                    border.color: window.theme.borderColor; border.width: 1
                    ColumnLayout {
                        anchors.centerIn: parent; spacing: 6
                        Label { text: model.title; font.pixelSize: 13; color: window.theme.textSub; Layout.alignment: Qt.AlignHCenter }
                        Label {
                            text: {
                                if (index === 0) return root.todayOrderCount.toString()
                                if (index === 1) return "¥ " + root.todaySalesAmount.toFixed(2)
                                if (index === 2) return root.totalOrderCount.toString()
                                return model.val
                            }
                            font.pixelSize: 28; font.bold: true; color: model.clr
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }
        }

        // 订单表格
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("历史销售记录")
                        font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
                    }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: qsTr("刷新"); width: 70; height: 30
                        background: Rectangle { radius: 6; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnPrimaryText
                            font.pixelSize: 12; font.bold: true
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: refreshOrders()
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                // 表头
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    Label { text: qsTr("订单编号"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 180 }
                    Label { text: qsTr("商品名称"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 120 }
                    Label { text: qsTr("数量/重量"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                    Label { text: qsTr("总金额"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 100 }
                    Label { text: qsTr("结算时间"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.fillWidth: true }
                    Label { text: qsTr("状态"); font.pixelSize: 14; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: ordersList

                    // 空状态提示
                    Label {
                        anchors.centerIn: parent
                        text: "📋 " + qsTr("暂无销售记录")
                        font.pixelSize: 15; color: window.theme.textMuted
                        visible: ordersList.length === 0
                    }

                    delegate: Rectangle {
                        width: parent.width; height: 52; radius: 6
                        color: orderMouse.containsMouse ? window.theme.hoverBg : (index % 2 === 0 ? window.theme.inputBg : "transparent")

                        MouseArea {
                            id: orderMouse; anchors.fill: parent
                            hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onDoubleClicked: {
                                root.selectedOrder = modelData
                                orderDetailPopup.open()
                            }
                        }

                        RowLayout {
                            anchors.fill: parent; anchors.margins: 6; spacing: 8
                            Label {
                                text: modelData.order_no || ""; font.pixelSize: 13
                                color: window.theme.textSub; Layout.preferredWidth: 180
                                font.family: "Consolas, monospace"
                            }
                            Label {
                                text: modelData.goods_name || ""; font.pixelSize: 14; font.bold: true
                                color: window.theme.textMain; Layout.preferredWidth: 120
                            }
                            Label {
                                text: {
                                    if (modelData.unit === "个")
                                        return (modelData.quantity || modelData.weight) + " 个"
                                    return modelData.weight ? parseFloat(modelData.weight).toFixed(3) + " kg" : "-"
                                }
                                font.pixelSize: 14; color: window.theme.textSub; Layout.preferredWidth: 80
                            }
                            Label {
                                text: modelData.total_amount ? "¥ " + parseFloat(modelData.total_amount).toFixed(2) : "-"
                                font.pixelSize: 16; font.bold: true; color: window.theme.primaryColor; Layout.preferredWidth: 100
                            }
                            Label {
                                text: modelData.created_at || ""; font.pixelSize: 13
                                color: window.theme.textMuted; Layout.fillWidth: true
                            }
                            Rectangle {
                                Layout.preferredWidth: 80; height: 28; radius: 6
                                color: (modelData.checkout_status === 1) ? window.theme.successBg : window.theme.warningBg
                                Label {
                                    anchors.centerIn: parent
                                    text: (modelData.checkout_status === 1) ? qsTr("已结算") : qsTr("待处理")
                                    font.pixelSize: 12; font.bold: true
                                    color: (modelData.checkout_status === 1) ? window.theme.successColor : window.theme.warningColor
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // 订单详情弹窗
    Popup {
        id: orderDetailPopup
        x: (root.width - width) / 2; y: (root.height - height) / 2
        width: 460; height: 400
        modal: true; closePolicy: Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.primaryColor; border.width: 2
        }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 24; spacing: 16

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("订单详情")
                    font.pixelSize: 20; font.bold: true; color: window.theme.primaryColor
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    width: 70; height: 26; radius: 13
                    color: selectedOrder && selectedOrder.checkout_status === 1 ? window.theme.successBg : window.theme.warningBg
                    Label {
                        anchors.centerIn: parent
                        text: selectedOrder && selectedOrder.checkout_status === 1 ? qsTr("已结算") : qsTr("待处理")
                        font.pixelSize: 12; font.bold: true
                        color: selectedOrder && selectedOrder.checkout_status === 1 ? window.theme.successColor : window.theme.warningColor
                    }
                }
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

            // 详情字段
            GridLayout {
                Layout.fillWidth: true; columns: 2; columnSpacing: 20; rowSpacing: 14

                Label { text: qsTr("订单编号"); font.pixelSize: 13; color: window.theme.textSub }
                Label {
                    text: selectedOrder ? selectedOrder.order_no : ""
                    font.pixelSize: 14; font.bold: true; color: window.theme.textMain
                    font.family: "Consolas, monospace"
                }

                Label { text: qsTr("商品名称"); font.pixelSize: 13; color: window.theme.textSub }
                Label {
                    text: selectedOrder ? selectedOrder.goods_name : ""
                    font.pixelSize: 16; font.bold: true; color: window.theme.textMain
                }

                Label {
                    text: (selectedOrder && selectedOrder.unit === "个") ? qsTr("商品数量") : qsTr("商品重量")
                    font.pixelSize: 13; color: window.theme.textSub
                }
                Label {
                    text: {
                        if (!selectedOrder) return ""
                        if (selectedOrder.unit === "个")
                            return (selectedOrder.quantity || selectedOrder.weight) + " 个"
                        return parseFloat(selectedOrder.weight).toFixed(3) + " kg"
                    }
                    font.pixelSize: 16; color: window.theme.textMain
                }

                Label { text: qsTr("单价"); font.pixelSize: 13; color: window.theme.textSub }
                Label {
                    text: {
                        if (!selectedOrder) return ""
                        var u = selectedOrder.unit || "kg"
                        var unitLabel = (u === "个") ? "/个" : "/kg"
                        return "¥ " + parseFloat(selectedOrder.unit_price).toFixed(2) + " " + unitLabel
                    }
                    font.pixelSize: 15; color: window.theme.warningColor
                }

                Label { text: qsTr("应付金额"); font.pixelSize: 13; color: window.theme.textSub }
                Label {
                    text: selectedOrder ? "¥ " + parseFloat(selectedOrder.total_amount).toFixed(2) : ""
                    font.pixelSize: 28; font.bold: true; color: window.theme.primaryColor
                }

                Label { text: qsTr("结算时间"); font.pixelSize: 13; color: window.theme.textSub }
                Label {
                    text: selectedOrder ? selectedOrder.created_at : ""
                    font.pixelSize: 14; color: window.theme.textMain
                }
            }

            Item { Layout.fillHeight: true }

            Button {
                text: qsTr("关闭"); Layout.fillWidth: true; height: 40
                background: Rectangle { radius: 8; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                contentItem: Label {
                    text: parent.text; color: window.theme.btnSecondaryText
                    font.pixelSize: 14; font.bold: true
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                onClicked: orderDetailPopup.close()
            }
        }
    }
}

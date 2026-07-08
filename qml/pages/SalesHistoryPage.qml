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
    property var orderTrendData: []
    property var salesCompareData: []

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
        asyncDbReader.fetchDailySales(7)
        var todayStr = new Date().toISOString().slice(0, 10)
        asyncDbReader.fetchSalesRanking(todayStr, 6)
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
        function onDailySalesResult(data) {
            root.orderTrendData = data
        }
        function onSalesRankingResult(data) {
            root.salesCompareData = data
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
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 260
            spacing: 20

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
                            text: qsTr("近7日订单趋势")
                            font.pixelSize: 15
                            font.bold: true
                            color: window.theme.primaryColor
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("总订单 ") + root.totalOrderCount
                            font.pixelSize: 12
                            color: window.theme.textMuted
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    Canvas {
                        id: orderTrendCanvas
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        property var data: root.orderTrendData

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
                                ctx.fillText(qsTr("暂无订单趋势数据"), w / 2, h / 2)
                                return
                            }

                            var maxVal = 1
                            for (var i = 0; i < d.length; i++) {
                                var count = parseInt(d[i].order_count || 0)
                                if (count > maxVal) maxVal = count
                            }
                            maxVal += 1

                            var padL = 42, padR = 14, padT = 10, padB = 28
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
                                var tick = Math.round(maxVal - maxVal * g / 4)
                                ctx.fillStyle = "#CBD5E1"
                                ctx.font = "10px sans-serif"
                                ctx.textAlign = "right"
                                ctx.textBaseline = "middle"
                                ctx.fillText(tick, padL - 4, gy)
                            }

                            var points = []
                            for (var j = 0; j < d.length; j++) {
                                var val = parseInt(d[j].order_count || 0)
                                var x = d.length > 1 ? padL + j * stepX : padL + chartW / 2
                                var y = padT + chartH * (1 - val / maxVal)
                                points.push({ x: x, y: y, val: val, date: d[j].date || "" })
                            }

                            if (points.length > 1) {
                                ctx.beginPath()
                                ctx.moveTo(points[0].x, points[0].y)
                                for (var k = 1; k < points.length; k++) ctx.lineTo(points[k].x, points[k].y)
                                ctx.strokeStyle = "#8B5CF6"
                                ctx.lineWidth = 2.5
                                ctx.stroke()
                            }

                            for (var m = 0; m < points.length; m++) {
                                ctx.beginPath()
                                ctx.arc(points[m].x, points[m].y, 4, 0, Math.PI * 2)
                                ctx.fillStyle = "#8B5CF6"
                                ctx.fill()
                                ctx.fillStyle = "#CBD5E1"
                                ctx.font = "10px sans-serif"
                                ctx.textAlign = "center"
                                ctx.textBaseline = "bottom"
                                ctx.fillText(points[m].val, points[m].x, points[m].y - 6)
                                var parts = (points[m].date || "").split("-")
                                var label = parts.length >= 3 ? (parts[1] + "/" + parts[2]) : points[m].date
                                ctx.textBaseline = "top"
                                ctx.fillText(label, points[m].x, h - padB + 6)
                            }
                        }

                        onDataChanged: requestPaint()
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
                    anchors.margins: 14
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("今日商品销售对比")
                            font.pixelSize: 15
                            font.bold: true
                            color: window.theme.primaryColor
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            text: qsTr("TOP 6")
                            font.pixelSize: 12
                            color: window.theme.textMuted
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                    Canvas {
                        id: salesCompareCanvas
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        property var data: root.salesCompareData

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
                                ctx.fillText(qsTr("暂无商品对比数据"), w / 2, h / 2)
                                return
                            }

                            var maxVal = 1
                            for (var i = 0; i < d.length; i++) {
                                var amount = parseFloat(d[i].total_amount || 0)
                                if (amount > maxVal) maxVal = amount
                            }

                            var left = 12
                            var top = 10
                            var rowH = Math.min(32, Math.max(24, (h - top - 12) / d.length))
                            var barX = 120
                            var barMaxW = w - barX - 54

                            for (var j = 0; j < d.length; j++) {
                                var item = d[j]
                                var y = top + j * rowH
                                var total = parseFloat(item.total_amount || 0)
                                var barW = barMaxW * total / maxVal

                                ctx.fillStyle = "#CBD5E1"
                                ctx.font = "11px sans-serif"
                                ctx.textAlign = "left"
                                ctx.textBaseline = "middle"
                                var name = item.goods_name || qsTr("未知商品")
                                if (name.length > 8) name = name.slice(0, 8) + "..."
                                ctx.fillText(name, left, y + 12)

                                ctx.fillStyle = window.theme.borderColor
                                ctx.fillRect(barX, y + 4, barMaxW, 14)
                                ctx.fillStyle = j === 0 ? "#F59E0B" : "#10B981"
                                ctx.fillRect(barX, y + 4, barW, 14)

                                ctx.fillStyle = "#E2E8F0"
                                ctx.textAlign = "right"
                                ctx.fillText("¥" + total.toFixed(0), w - 4, y + 12)
                            }
                        }

                        onDataChanged: requestPaint()
                        onWidthChanged: requestPaint()
                        onHeightChanged: requestPaint()
                    }
                }
            }
        }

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

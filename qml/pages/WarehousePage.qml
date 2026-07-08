import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    color: "transparent"

    property int editingId: -1
    property bool isEditing: false

    // 异步加载商品列表
    Component.onCompleted: refreshGoods()

    function refreshGoods() {
        if (asyncDbReader) asyncDbReader.fetchAllGoods()
        else if (warehouseService) warehouseService.loadGoods()
    }

    // 商品增删改后延迟刷新（等待数据库写入完成）
    Timer {
        id: refreshTimer
        interval: 300; repeat: false
        onTriggered: refreshGoods()
    }

    // 页面可见时自动刷新
    onVisibleChanged: {
        if (visible) refreshGoods()
    }

    ColumnLayout {
        anchors.fill: parent; spacing: 20

        // 顶部：标题 + 搜索 + 新增
        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 120
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 20; spacing: 14

                Label {
                    text: qsTr("仓库商品管理")
                    font.pixelSize: 20; font.bold: true; color: window.theme.primaryColor
                }

                RowLayout {
                    Layout.fillWidth: true; spacing: 12

                    TextField {
                        id: searchField; Layout.fillWidth: true; height: 40
                        placeholderText: qsTr("搜索商品名称或条码...")
                        font.pixelSize: 14; color: window.theme.textMain
                        background: Rectangle {
                            radius: 8; color: window.theme.inputBg
                            border.color: searchField.activeFocus ? window.theme.primaryColor : window.theme.borderColor
                        }
                        onTextChanged: {
                            if (text.length === 0) {
                                if (asyncDbReader) asyncDbReader.fetchAllGoods()
                                else warehouseService.loadGoods()
                            } else {
                                if (asyncDbReader) asyncDbReader.fetchSearchGoods(text)
                                else warehouseService.searchGoods(text)
                            }
                        }
                    }

                    Button {
                        text: qsTr("搜索"); width: 80; height: 40
                        background: Rectangle { radius: 8; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                        contentItem: Label {
                            text: parent.text; color: window.theme.btnPrimaryText
                            font.pixelSize: 14; font.bold: true
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            if (asyncDbReader) asyncDbReader.fetchSearchGoods(searchField.text)
                            else warehouseService.searchGoods(searchField.text)
                        }
                    }

                    Button {
                        text: qsTr("+ 新增商品"); width: 120; height: 40
                        background: Rectangle { radius: 8; color: parent.pressed ? "#059669" : window.theme.successColor }
                        contentItem: Label {
                            text: parent.text; color: "#FFFFFF"
                            font.pixelSize: 14; font.bold: true
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                        }
                    onClicked: {
                        root.editingId = -1; root.isEditing = false
                        editName.text = ""; editPrice.text = ""
                        editCategory.text = ""; editBarcode.text = ""
                        editUnit.currentIndex = 0
                        goodsPopup.open()
                    }
                }

                Button {
                    text: qsTr("🔄 刷新"); width: 80; height: 40
                    background: Rectangle { radius: 8; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                    contentItem: Label {
                        text: parent.text; color: window.theme.btnSecondaryText
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: refreshGoods()
                }
                }
            }
        }

        // 商品列表
        Rectangle {
            Layout.fillWidth: true; Layout.fillHeight: true
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1

            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("全部商品") + " (" + (warehouseService ? warehouseService.goodsCount : 0) + ")"
                        font.pixelSize: 16; font.bold: true; color: window.theme.primaryColor
                    }
                    Item { Layout.fillWidth: true }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

                // 表头
                RowLayout {
                    Layout.fillWidth: true; spacing: 8
                    Label { text: "ID"; font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 40 }
                    Label { text: qsTr("商品名称"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 120 }
                    Label { text: qsTr("条形码"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 120 }
                    Label { text: qsTr("分类"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                    Label { text: qsTr("单价"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 100 }
                    Label { text: qsTr("计价单位"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.preferredWidth: 80 }
                    Label { text: qsTr("操作"); font.pixelSize: 13; font.bold: true; color: window.theme.textMuted; Layout.fillWidth: true }
                }

                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                    model: warehouseService ? warehouseService.goodsList : []

                    delegate: Rectangle {
                        width: parent.width; height: 56
                        color: index % 2 === 0 ? window.theme.inputBg : "transparent"

                        RowLayout {
                            anchors.fill: parent; anchors.margins: 6; spacing: 8

                            Label { text: modelData.id; font.pixelSize: 14; color: window.theme.textMuted; Layout.preferredWidth: 40 }

                            Label {
                                text: modelData.name; font.pixelSize: 14; font.bold: true
                                color: window.theme.textMain; Layout.preferredWidth: 120
                            }

                            Label {
                                text: modelData.barcode || "-"; font.pixelSize: 12
                                color: window.theme.textSub; Layout.preferredWidth: 120
                                font.family: "Consolas, monospace"
                            }

                            Rectangle {
                                Layout.preferredWidth: 80; height: 28; radius: 6
                                color: window.theme.inputBg; border.color: window.theme.borderColor
                                Label {
                                    anchors.centerIn: parent; text: modelData.category || "-"
                                    font.pixelSize: 12; color: window.theme.textSub
                                }
                            }

                            Label {
                                text: "¥ " + (modelData.price ? parseFloat(modelData.price).toFixed(2) : "0.00")
                                font.pixelSize: 15; font.bold: true; color: window.theme.warningColor
                                Layout.preferredWidth: 100
                            }

                            Rectangle {
                                Layout.preferredWidth: 80; height: 28; radius: 6
                                color: (modelData.unit === "个" || modelData.unit === "piece") ? window.theme.successBg : window.theme.warningBg
                                Label {
                                    anchors.centerIn: parent
                                    text: (modelData.unit === "个" || modelData.unit === "piece") ? qsTr("按个") : qsTr("按公斤")
                                    font.pixelSize: 12; font.bold: true
                                    color: (modelData.unit === "个" || modelData.unit === "piece") ? window.theme.successColor : window.theme.warningColor
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                Item { Layout.fillWidth: true }
                                Button {
                                    text: qsTr("编辑"); width: 64; height: 30
                                    background: Rectangle { radius: 6; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                                    contentItem: Label {
                                        text: parent.text; color: window.theme.btnPrimaryText
                                        font.pixelSize: 12; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: {
                                        root.editingId = modelData.id
                                        root.isEditing = true
                                        editName.text = modelData.name
                                        editPrice.text = modelData.price
                                        editCategory.text = modelData.category || ""
                                        editBarcode.text = modelData.barcode || ""
                                        editUnit.currentIndex = (modelData.unit === "个" || modelData.unit === "piece") ? 1 : 0
                                        goodsPopup.open()
                                    }
                                }
                                Button {
                                    text: qsTr("删除"); width: 64; height: 30
                                    background: Rectangle { radius: 6; color: parent.pressed ? "#991B1B" : window.theme.dangerBg }
                                    contentItem: Label {
                                        text: parent.text; color: window.theme.dangerColor
                                        font.pixelSize: 12; font.bold: true
                                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                                    }
                                    onClicked: {
                                        root.editingId = modelData.id
                                        deleteName.text = modelData.name
                                        deletePopup.open()
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // 新增/编辑弹窗
    Popup {
        id: goodsPopup
        x: (root.width - width) / 2; y: (root.height - height) / 2
        width: 440; height: 400
        modal: true; closePolicy: Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.borderColor; border.width: 1
        }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 24; spacing: 16

            Label {
                text: root.isEditing ? qsTr("编辑商品") : qsTr("新增商品")
                font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor
            }
            Rectangle { Layout.fillWidth: true; height: 1; color: window.theme.borderColor }

            ColumnLayout {
                Layout.fillWidth: true; spacing: 4
                Label { text: qsTr("商品名称"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: editName; Layout.fillWidth: true; height: 38; font.pixelSize: 14
                    placeholderText: qsTr("请输入商品名称"); color: window.theme.textMain
                    background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: editName.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                }
            }

            RowLayout {
                Layout.fillWidth: true; spacing: 16
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 4
                    Label { text: qsTr("单价 (元)"); font.pixelSize: 13; color: window.theme.textSub }
                    TextField {
                        id: editPrice; Layout.fillWidth: true; height: 38; font.pixelSize: 14
                        placeholderText: "0.00"; color: window.theme.textMain
                        inputMethodHints: Qt.ImhDigitsOnly
                        background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: editPrice.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 4
                    Label { text: qsTr("计价单位"); font.pixelSize: 13; color: window.theme.textSub }
                    ComboBox {
                        id: editUnit; Layout.fillWidth: true; height: 38
                        model: [qsTr("按公斤 (kg)"), qsTr("按个 (piece)")]
                        font.pixelSize: 14
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true; spacing: 4
                Label { text: qsTr("分类"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: editCategory; Layout.fillWidth: true; height: 38; font.pixelSize: 14
                    placeholderText: qsTr("如：水果、蔬菜、日用品"); color: window.theme.textMain
                    background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: editCategory.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true; spacing: 4
                Label { text: qsTr("条形码"); font.pixelSize: 13; color: window.theme.textSub }
                TextField {
                    id: editBarcode; Layout.fillWidth: true; height: 38; font.pixelSize: 14
                    placeholderText: qsTr("请输入商品条形码（可选）"); color: window.theme.textMain
                    font.family: "Consolas, monospace"
                    background: Rectangle { radius: 6; color: window.theme.inputBg; border.color: editBarcode.activeFocus ? window.theme.primaryColor : window.theme.borderColor }
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true; spacing: 12
                Button {
                    text: root.isEditing ? qsTr("保存修改") : qsTr("确认新增")
                    Layout.fillWidth: true; height: 42
                    background: Rectangle { radius: 8; color: parent.pressed ? window.theme.primaryDim : window.theme.btnPrimary }
                    contentItem: Label {
                        text: parent.text; color: window.theme.btnPrimaryText
                        font.pixelSize: 15; font.bold: true
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        var unitStr = editUnit.currentIndex === 0 ? "kg" : "个"
                        var price = parseFloat(editPrice.text)
                        if (editName.text.length === 0 || isNaN(price)) return

                        if (root.isEditing) {
                            warehouseService.modifyGoods(root.editingId, editName.text, price, editCategory.text, unitStr, editBarcode.text)
                        } else {
                            warehouseService.addGoods(editName.text, price, editCategory.text, unitStr, editBarcode.text)
                        }
                        goodsPopup.close()
                        // 操作后自动刷新列表
                        refreshTimer.start()
                    }
                }
                Button {
                    text: qsTr("取消"); Layout.fillWidth: true; height: 42
                    background: Rectangle { radius: 8; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                    contentItem: Label {
                        text: parent.text; color: window.theme.btnSecondaryText
                        font.pixelSize: 15
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: goodsPopup.close()
                }
            }
        }
    }

    // 删除确认弹窗
    Popup {
        id: deletePopup
        x: (root.width - width) / 2; y: (root.height - height) / 2
        width: 360; height: 200
        modal: true; closePolicy: Popup.CloseOnPressOutside

        background: Rectangle {
            radius: 12; color: window.theme.panelBg
            border.color: window.theme.dangerColor; border.width: 2
        }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 24; spacing: 16

            Label {
                text: "⚠ " + qsTr("确认删除")
                font.pixelSize: 18; font.bold: true; color: window.theme.dangerColor
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                id: deleteName; font.pixelSize: 16; color: window.theme.textMain
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: qsTr("删除后商品将不再显示在收银系统中")
                font.pixelSize: 13; color: window.theme.textMuted
                Layout.alignment: Qt.AlignHCenter
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true; spacing: 12
                Button {
                    text: qsTr("确认删除"); Layout.fillWidth: true; height: 40
                    background: Rectangle { radius: 8; color: parent.pressed ? "#991B1B" : window.theme.dangerColor }
                    contentItem: Label {
                        text: parent.text; color: "#FFFFFF"
                        font.pixelSize: 14; font.bold: true
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: { warehouseService.removeGoods(root.editingId); deletePopup.close(); refreshTimer.start() }
                }
                Button {
                    text: qsTr("取消"); Layout.fillWidth: true; height: 40
                    background: Rectangle { radius: 8; color: parent.pressed ? window.theme.borderColor : window.theme.btnSecondary }
                    contentItem: Label {
                        text: parent.text; color: window.theme.btnSecondaryText
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: deletePopup.close()
                }
            }
        }
    }
}

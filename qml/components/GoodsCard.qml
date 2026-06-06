import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    width: 280; height: 180; radius: 10
    color: window.theme.panelBg
    border.color: hasGoods ? window.theme.primaryColor : window.theme.borderColor
    border.width: 1

    property bool hasGoods: false
    property string goodsName: ""
    property string goodsCategory: ""
    property double unitPrice: 0.0
    property double totalAmount: 0.0
    property string goodsImage: ""

    ColumnLayout {
        anchors.fill: parent; anchors.margins: 14; spacing: 10

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 50
            radius: 8; color: window.theme.inputBg
            Label {
                anchors.centerIn: parent
                text: hasGoods ? goodsName.charAt(0) : "?"
                font.pixelSize: 28; font.bold: true
                color: hasGoods ? window.theme.primaryColor : window.theme.textMuted
            }
        }

        ColumnLayout {
            spacing: 6
            Label {
                text: hasGoods ? goodsName : qsTr("等待商品识别...")
                font.pixelSize: 15; font.bold: true
                color: hasGoods ? window.theme.textMain : window.theme.textMuted
            }
            Label {
                text: hasGoods ? qsTr("分类: ") + goodsCategory : ""
                font.pixelSize: 11; color: window.theme.textSub; visible: hasGoods
            }
            RowLayout {
                Label { text: qsTr("单价:"); font.pixelSize: 13; color: window.theme.textSub }
                Label { text: "¥ " + unitPrice.toFixed(2) + "/kg"; font.pixelSize: 13; font.bold: true; color: window.theme.warningColor }
            }
            RowLayout {
                Label { text: qsTr("总价:"); font.pixelSize: 13; color: window.theme.textSub }
                Label { text: "¥ " + totalAmount.toFixed(2); font.pixelSize: 18; font.bold: true; color: window.theme.primaryColor }
            }
        }
    }
}

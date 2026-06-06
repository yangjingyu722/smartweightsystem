import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import "../style"

Rectangle {
    id: root
    width: 280; height: 120; radius: 10
    color: window.theme.inputBg
    border.color: weightStable ? window.theme.successColor : window.theme.warningColor
    border.width: 1

    property double weight: 0.0
    property bool weightStable: true

    ColumnLayout {
        anchors.centerIn: parent; spacing: 4
        Label { text: qsTr("实时重量"); font.pixelSize: 11; color: window.theme.textMuted; Layout.alignment: Qt.AlignHCenter }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter; spacing: 4
            Label {
                text: weight.toFixed(3)
                font.pixelSize: 42; font.bold: true
                color: weightStable ? window.theme.primaryColor : window.theme.warningColor
                font.family: "Consolas, monospace"
            }
            Label { text: "kg"; font.pixelSize: 14; color: window.theme.textMuted; Layout.alignment: Qt.AlignBottom; Layout.bottomMargin: 6 }
        }
        Rectangle {
            width: 60; height: 20; radius: 10
            color: weightStable ? window.theme.successBg : window.theme.warningBg
            Layout.alignment: Qt.AlignHCenter
            Label {
                anchors.centerIn: parent
                text: weightStable ? qsTr("已稳定") : qsTr("变化中")
                font.pixelSize: 10
                color: weightStable ? window.theme.successColor : window.theme.warningColor
            }
        }
    }
}

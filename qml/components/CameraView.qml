import QtQuick 2.12
import QtQuick.Controls 2.12

Item {
    id: root
    property int frameCounter: 0
    property bool cameraAvailable: false
    readonly property real sourceFrameWidth: cameraCapture && cameraCapture.frameWidth > 0 ? cameraCapture.frameWidth : 640
    readonly property real sourceFrameHeight: cameraCapture && cameraCapture.frameHeight > 0 ? cameraCapture.frameHeight : 480

    Image {
        id: cameraFrame
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        visible: cameraAvailable
        cache: false
        source: cameraAvailable ? ("image://frame/" + frameCounter) : ""
    }

    Timer {
        interval: 33; running: cameraAvailable; repeat: true
        onTriggered: frameCounter++
    }

    Item {
        id: overlayLayer
        anchors.centerIn: cameraFrame
        width: cameraFrame.paintedWidth > 0 ? cameraFrame.paintedWidth : cameraFrame.width
        height: cameraFrame.paintedHeight > 0 ? cameraFrame.paintedHeight : cameraFrame.height
        visible: cameraAvailable && visionComm && visionComm.hasDetection

        readonly property real scaleX: width / root.sourceFrameWidth
        readonly property real scaleY: height / root.sourceFrameHeight

        Repeater {
            model: visionComm ? visionComm.boundingBoxes : []

            delegate: Rectangle {
                x: modelData.x * overlayLayer.scaleX
                y: modelData.y * overlayLayer.scaleY
                width: modelData.w * overlayLayer.scaleX
                height: modelData.h * overlayLayer.scaleY
                color: "transparent"
                border.width: 3
                border.color: modelData.label === "hand" ? "#ef4444" : "#22c55e"

                Rectangle {
                    x: 0
                    y: -(height + 6)
                    width: boxLabel.contentWidth + 16
                    height: 28
                    radius: 4
                    color: parent.border.color

                    Label {
                        id: boxLabel
                        anchors.centerIn: parent
                        text: modelData.label + " " + Math.round((modelData.conf || 0) * 100) + "%"
                        color: "#ffffff"
                        font.pixelSize: 13
                        font.bold: true
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 12
        visible: cameraAvailable
        radius: 6
        color: "#80000000"
        width: statusLabel.contentWidth + 20
        height: 34

        Label {
            id: statusLabel
            anchors.centerIn: parent
            color: visionComm && visionComm.handDetected ? "#ffb4b4" : "#ffffff"
            font.pixelSize: 14
            font.bold: true
            text: {
                if (!visionComm || !visionComm.hasDetection) {
                    return qsTr("等待识别")
                }
                if (visionComm.handDetected) {
                    return qsTr("检测到手部，请移开")
                }
                if (visionComm.goodsNameCn && visionComm.goodsNameCn.length > 0) {
                    return qsTr("识别结果: ") + visionComm.goodsNameCn
                }
                return qsTr("识别中")
            }
        }
    }

    Label {
        anchors.centerIn: parent
        text: "📷 Camera Feed\n" + qsTr("请检查摄像头连接")
        color: window.theme.textMuted
        font.pixelSize: 16
        horizontalAlignment: Text.AlignHCenter
        visible: !cameraAvailable
    }

    Component.onCompleted: {
        console.log("[CameraView] ===== 组件已加载 =====")
        console.log("[CameraView] cameraCapture 是否存在:" + (typeof cameraCapture))
        if (cameraCapture) {
            console.log("[CameraView] cameraCapture.active=" + cameraCapture.active)
            if (!cameraCapture.active) {
                var ok = cameraCapture.startCapture()
                console.log("[CameraView] startCapture 返回:" + ok)
                cameraAvailable = ok
            } else {
                cameraAvailable = true
            }
        } else {
            console.log("[CameraView] !! cameraCapture 为空 !!")
        }
    }

    Connections {
        target: cameraCapture
        function onActiveChanged() {
            console.log("[CameraView] onActiveChanged:" + cameraCapture.active)
            cameraAvailable = cameraCapture.active
        }
    }
}

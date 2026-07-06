import QtQuick 2.12
import QtQuick.Controls 2.12

Item {
    id: root
    property int frameCounter: 0
    property bool cameraAvailable: false

    // 修复：使用实际发送给 vision_daemon 的帧尺寸(512x384)作为缩放基准
    // 而非摄像头原始分辨率(640x480)，否则检测框位置会偏移
    readonly property real visionFrameWidth: 512
    readonly property real visionFrameHeight: 384

    Image {
        id: cameraFrame
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        visible: cameraAvailable
        cache: false
        source: cameraAvailable ? ("image://frame/" + frameCounter) : ""
    }

    Timer {
        // 优化：与摄像头采集帧率(15fps)同步，避免无效刷新
        interval: 66; running: cameraAvailable; repeat: true
        onTriggered: frameCounter++
    }

    // ===== AI 检测框覆盖层 =====
    Item {
        id: overlayLayer
        anchors.centerIn: cameraFrame
        width: cameraFrame.paintedWidth > 0 ? cameraFrame.paintedWidth : cameraFrame.width
        height: cameraFrame.paintedHeight > 0 ? cameraFrame.paintedHeight : cameraFrame.height
        // 修复：只要 visionComm 连接就显示覆盖层，检测结果通过 boundingBoxes 动态更新
        visible: cameraAvailable && visionComm && visionComm.connected

        readonly property real scaleX: width / root.visionFrameWidth
        readonly property real scaleY: height / root.visionFrameHeight

        Repeater {
            model: (visionComm && visionComm.hasDetection) ? visionComm.boundingBoxes : []

            delegate: Rectangle {
                x: modelData.x * overlayLayer.scaleX
                y: modelData.y * overlayLayer.scaleY
                width: modelData.w * overlayLayer.scaleX
                height: modelData.h * overlayLayer.scaleY
                color: "transparent"
                border.width: 3
                border.color: modelData.label === "hand" ? "#ef4444" : "#22c55e"

                // 标签背景 + 文字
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

    // ===== 左上角状态标签 =====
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
            color: {
                if (visionComm && visionComm.category === "error")
                    return "#fbbf24"  // 黄色：错误状态
                if (visionComm && visionComm.handDetected)
                    return "#ffb4b4"  // 红色：手部检测
                return "#ffffff"      // 白色：正常
            }
            font.pixelSize: 14
            font.bold: true
            text: {
                if (!visionComm || !visionComm.connected) {
                    return qsTr("AI未连接")
                }
                // 错误状态：显示 daemon 返回的错误信息
                if (visionComm.category === "error") {
                    return qsTr("⚠ ") + (visionComm.goodsNameCn || "识别异常")
                }
                if (!visionComm.hasDetection) {
                    return qsTr("等待识别")
                }
                if (visionComm.handDetected) {
                    return qsTr("检测到手部，请移开")
                }
                if (visionComm.goodsNameCn && visionComm.goodsNameCn.length > 0) {
                    return qsTr("识别结果: ") + visionComm.goodsNameCn + " (" + Math.round(visionComm.confidence * 100) + "%)"
                }
                return qsTr("识别中")
            }
        }
    }

    // ===== 右上角 AI 连接状态 =====
    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        visible: cameraAvailable
        radius: 6
        color: "#80000000"
        width: aiConnLabel.contentWidth + 20
        height: 30

        Label {
            id: aiConnLabel
            anchors.centerIn: parent
            text: visionComm && visionComm.connected ? "● AI ONLINE" : "● AI OFFLINE"
            color: visionComm && visionComm.connected ? "#22c55e" : "#ef4444"
            font.pixelSize: 12
            font.bold: true
        }
    }

    // ===== 摄像头未连接提示 =====
    Column {
        anchors.centerIn: parent; spacing: 8
        visible: !cameraAvailable

        Label {
            text: "📷"; font.pixelSize: 36
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Label {
            text: qsTr("摄像头未连接")
            font.pixelSize: 16; font.bold: true
            color: window.theme.textMuted
            anchors.horizontalCenter: parent.horizontalCenter
        }
        Label {
            text: qsTr("请检查 USB 摄像头是否已插入")
            font.pixelSize: 12
            color: window.theme.textMuted
            anchors.horizontalCenter: parent.horizontalCenter
        }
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

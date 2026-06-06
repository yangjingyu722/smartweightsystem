import QtQuick 2.12
import QtQuick.Controls 2.12

Item {
    id: root
    property int frameCounter: 0
    property bool cameraAvailable: false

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

import QtQuick 2.0
import QtMultimedia 5.0
import Sailfish.Silica 1.0
import harbour.keyfish 1.0

Page {
    id: scanPage
    allowedOrientations: Orientation.All
    property bool handled: false
    onStatusChanged: {
        if (status === PageStatus.Active && keyfish.unlocked && !handled) camera.start()
        else camera.stop()
    }
    Component.onDestruction: { camera.stop(); qrFilter.clearResult() }

    Camera { id: camera; captureMode: Camera.CaptureStillImage }
    KeyfishQrFilter {
        id: qrFilter
        active: scanPage.status === PageStatus.Active && keyfish.unlocked && !scanPage.handled
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: "Scan setup code" }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: "Point the camera at an authenticator setup QR code."
            }
            VideoOutput {
                width: parent.width
                height: width
                source: camera
                fillMode: VideoOutput.PreserveAspectFit
                filters: [qrFilter]
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                color: Theme.highlightColor
                wrapMode: Text.Wrap
                text: qrFilter.result.length > 0 ? "Code detected. Select Add account." :
                      qrFilter.unsupportedFrames ? "Camera frame format not supported." : "Looking for a code…"
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Add account"
                enabled: qrFilter.result.length > 0 && keyfish.unlocked && !scanPage.handled
                onClicked: {
                    var value = qrFilter.result
                    scanPage.handled = true
                    camera.stop()
                    qrFilter.clearResult()
                    var ok = keyfish.addUri(value)
                    value = ""
                    if (ok) pageStack.pop()
                    else { scanPage.handled = false; camera.start() }
                }
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                visible: keyfish.message.length > 0
                wrapMode: Text.Wrap
                text: keyfish.message
            }
        }
        VerticalScrollDecorator {}
    }
}


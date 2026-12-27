import QtQuick 2.0
import Sailfish.Silica 1.0

ApplicationWindow {
    initialPage: Component {
        Page {
            id: page
            allowedOrientations: Orientation.All
            SilicaFlickable {
                anchors.fill: parent
                contentHeight: content.height
                VerticalScrollDecorator { }
                Column {
                    id: content
                    width: parent.width
                    PageHeader { title: "Keyfish" }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        wrapMode: Text.Wrap
                        color: Theme.highlightColor
                        text: "Development preview — use test accounts only."
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        wrapMode: Text.Wrap
                        visible: keyfish.message.length > 0
                        text: keyfish.message
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2 * x
                        wrapMode: Text.WrapAnywhere
                        font.pixelSize: Theme.fontSizeExtraSmall
                        text: "Vault location: " + keyfish.storagePath + " (" + (keyfish.exists ? "found" : "not found") + ")"
                    }
                    TextField {
                        id: password
                        width: parent.width
                        visible: !keyfish.unlocked
                        label: "Vault password"
                        placeholderText: "Vault password"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhNoPredictiveText
                    }
                    TextField {
                        id: confirmPassword
                        width: parent.width
                        visible: !keyfish.unlocked && !keyfish.exists
                        label: "Repeat password"
                        placeholderText: "Repeat password"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhNoPredictiveText
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !keyfish.unlocked
                        text: keyfish.exists ? "Unlock" : "Create vault"
                        enabled: password.text.length > 0 && (keyfish.exists || password.text === confirmPassword.text)
                        onClicked: {
                            if (keyfish.exists) keyfish.unlock(password.text)
                            else keyfish.create(password.text)
                            password.text = ""
                            confirmPassword.text = ""
                        }
                    }
                    TextField {
                        id: importPath
                        width: parent.width
                        visible: keyfish.unlocked
                        label: "Proton export file path"
                        placeholderText: "/home/defaultuser/Downloads/export.json"
                        inputMethodHints: Qt.ImhNoPredictiveText
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        enabled: importPath.text.length > 0
                        text: "Import Proton JSON"
                        onClicked: keyfish.importFile(importPath.text)
                    }
                    Repeater {
                        model: keyfish.accounts
                        BackgroundItem {
                            width: parent.width
                            height: details.height + Theme.paddingLarge
                            onClicked: keyfish.copyCode(index)
                            Column {
                                id: details
                                x: Theme.horizontalPageMargin
                                width: parent.width - 2 * x
                                Label { width: parent.width; text: modelData.label; truncationMode: TruncationMode.Fade }
                                Label { width: parent.width; color: Theme.highlightColor; text: modelData.code + "   " + modelData.remaining + "s" }
                            }
                        }
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        text: "Lock"
                        onClicked: keyfish.lock()
                    }
                }
            }
        }
    }
}

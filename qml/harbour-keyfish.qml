import QtQuick 2.0
import Sailfish.Silica 1.0
import Qt.labs.folderlistmodel 2.1

ApplicationWindow {
    cover: Component {
        CoverBackground {
            id: coverPage
            property int remaining: -1
            function refresh() { remaining = keyfish.coverRemaining() }
            Component.onCompleted: refresh()
            Timer {
                interval: 1000
                running: true
                repeat: true
                onTriggered: coverPage.refresh()
            }
            Column {
                anchors.centerIn: parent
                width: parent.width - 2 * Theme.paddingMedium
                spacing: Theme.paddingSmall
                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    truncationMode: TruncationMode.Fade
                    text: "Keyfish"
                }
                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.highlightColor
                    font.pixelSize: Theme.fontSizeExtraLarge
                    text: coverPage.remaining < 0 ? "—" : coverPage.remaining + "s"
                }
                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    wrapMode: Text.Wrap
                    text: coverPage.remaining < 0 ? "Unlock to begin" : "Next refresh"
                }
            }
        }
    }
    Component {
        id: aboutPage
        Page {
            allowedOrientations: Orientation.All
            SilicaFlickable {
                anchors.fill: parent
                contentHeight: aboutContent.height
                VerticalScrollDecorator {}
                Column {
                    id: aboutContent
                    width: parent.width
                    spacing: Theme.paddingLarge
                    PageHeader { title: "About Keyfish" }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        font.pixelSize: Theme.fontSizeLarge
                        text: "Keyfish"
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        color: Theme.highlightColor
                        text: "Version 0.1.0 — beta"
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        wrapMode: Text.Wrap
                        text: "An offline authenticator for Sailfish OS. Generate time-based codes, import Proton Authenticator exports, and keep encrypted backups."
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        wrapMode: Text.Wrap
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        text: "Keyfish is under development. Keep a separate, secure backup of your accounts and recovery codes."
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Project on GitHub"
                        onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-keyfish")
                    }
                    Item { width: 1; height: Theme.paddingLarge }
                }
            }
        }
    }
    Component {
        id: removeDialog
        Dialog {
            property int accountIndex: -1
            property string accountLabel: ""
            canAccept: keyfish.unlocked
            onAccepted: keyfish.removeAccount(accountIndex)
            Column {
                width: parent.width
                DialogHeader { title: "Remove account"; acceptText: "Remove" }
                Label {
                    x: Theme.horizontalPageMargin
                    width: parent.width - 2*x
                    wrapMode: Text.Wrap
                    text: "Remove " + accountLabel + " from this vault?"
                }
            }
        }
    }
    Component {
        id: filePicker
        Page {
            SilicaListView {
                anchors.fill: parent
                header: PageHeader { title: "Choose export" }
                model: FolderListModel {
                    folder: keyfish.downloadsUrl()
                    nameFilters: ["*.json", "*.json.txt"]
                    showDirs: false
                    showDotAndDotDot: false
                }
                delegate: ListItem {
                    width: parent.width
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        text: fileName
                        truncationMode: TruncationMode.Fade
                    }
                    onClicked: {
                        keyfish.importFile(filePath)
                        pageStack.pop()
                    }
                }
                ViewPlaceholder { enabled: parent.count === 0; text: "No JSON files in Downloads" }
                VerticalScrollDecorator {}
            }
        }
    }
    Component {
        id: managePage
        Page {
            allowedOrientations: Orientation.All
            SilicaFlickable {
                anchors.fill: parent
                contentHeight: manageContent.height
                VerticalScrollDecorator {}
                Column {
                    id: manageContent
                    width: parent.width
                    spacing: Theme.paddingMedium
                    PageHeader { title: "Manage accounts" }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        color: Theme.highlightColor
                        visible: keyfish.message.length > 0
                        wrapMode: Text.Wrap
                        text: keyfish.message
                    }
                    SectionHeader { text: "Quick access" }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        wrapMode: Text.Wrap
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        text: "Use a six-digit PIN for eight hours after entering your vault password. Quick access must be set up again after its service stops."
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked && !keyfish.quickReady
                        enabled: !keyfish.quickBusy
                        text: "Start quick access"
                        onClicked: keyfish.prepareQuick()
                    }
                    TextField {
                        id: setupPassword
                        width: parent.width
                        visible: keyfish.unlocked && keyfish.quickReady && !keyfish.quickConfigured
                        label: "Vault password"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhHiddenText | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                    }
                    TextField {
                        id: setupPin
                        width: parent.width
                        visible: keyfish.unlocked && keyfish.quickReady && !keyfish.quickConfigured
                        label: "Six-digit PIN"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhHiddenText | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                        maximumLength: 6
                    }
                    TextField {
                        id: setupConfirm
                        width: parent.width
                        visible: keyfish.unlocked && keyfish.quickReady && !keyfish.quickConfigured
                        label: "Repeat PIN"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhHiddenText | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                        maximumLength: 6
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked && keyfish.quickReady && !keyfish.quickConfigured
                        enabled: !keyfish.quickBusy && setupPassword.text.length > 0 && setupPin.text.length === 6 && setupPin.text === setupConfirm.text
                        text: "Enable quick access"
                        onClicked: {
                            keyfish.setupQuick(setupPin.text, setupPassword.text)
                            setupPassword.text = ""; setupPin.text = ""; setupConfirm.text = ""
                        }
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked && keyfish.quickConfigured
                        enabled: !keyfish.quickBusy
                        text: "Disable quick access"
                        onClicked: keyfish.disableQuick()
                    }
                    Connections {
                        target: Qt.application
                        onStateChanged: if (Qt.application.state !== Qt.ApplicationActive) {
                            setupPassword.text = ""; setupPin.text = ""; setupConfirm.text = ""
                        }
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        text: "Scan setup QR code"
                        onClicked: pageStack.push(Qt.resolvedUrl("QrScanPage.qml"))
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        text: "Save encrypted backup"
                        onClicked: keyfish.exportBackup()
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        text: "Choose Proton export"
                        onClicked: pageStack.push(filePicker)
                    }
                    TextField {
                        id: manualUri
                        width: parent.width
                        visible: keyfish.unlocked
                        label: "TOTP setup URI"
                        placeholderText: "otpauth://totp/..."
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhNoPredictiveText
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        enabled: manualUri.text.length > 0
                        text: "Add account"
                        onClicked: if (keyfish.addUri(manualUri.text)) manualUri.text = ""
                    }
                    TextField {
                        id: importPath
                        width: parent.width
                        visible: keyfish.unlocked
                        label: "Proton export file path"
                        placeholderText: "Path to Proton export"
                        inputMethodHints: Qt.ImhNoPredictiveText
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: keyfish.unlocked
                        enabled: importPath.text.length > 0
                        text: "Import Proton JSON"
                        onClicked: keyfish.importFile(importPath.text)
                    }

                    Item { width: 1; height: Theme.paddingLarge }
                }
            }
        }
    }
    initialPage: Component {
        Page {
            id: page
            allowedOrientations: Orientation.All
            function formatCode(code) {
                if (code.length === 6) return code.slice(0, 3) + " " + code.slice(3)
                if (code.length === 8) return code.slice(0, 4) + " " + code.slice(4)
                return code
            }
            SilicaFlickable {
                anchors.fill: parent
                contentHeight: content.height
                VerticalScrollDecorator {}
                PullDownMenu {
                    MenuItem { text: "About"; onClicked: pageStack.push(aboutPage) }
                    MenuItem { visible: keyfish.unlocked; text: "Lock"; onClicked: keyfish.lock() }
                    MenuItem { visible: keyfish.unlocked; text: "Manage accounts"; onClicked: pageStack.push(managePage) }
                }
                Column {
                    id: content
                    width: parent.width
                    spacing: Theme.paddingMedium
                    PageHeader { title: "Keyfish" }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        visible: keyfish.message.length > 0
                        wrapMode: Text.Wrap
                        color: Theme.highlightColor
                        text: keyfish.message
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        visible: !keyfish.unlocked && keyfish.exists
                        wrapMode: Text.Wrap
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        text: keyfish.quickBusy ? "Checking quick access…" :
                              keyfish.quickReady ? "Quick access service verified." :
                              "Quick access service unavailable or not verified."
                    }
                    TextField {
                        id: unlockPin
                        width: parent.width
                        visible: !keyfish.unlocked && keyfish.quickAvailable
                        label: "Six-digit PIN"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhHiddenText | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                        maximumLength: 6
                        onVisibleChanged: if (!visible) text = ""
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !keyfish.unlocked && keyfish.quickAvailable
                        enabled: !keyfish.quickBusy && unlockPin.text.length === 6
                        text: "Unlock with PIN"
                        onClicked: {
                            keyfish.unlockQuick(unlockPin.text)
                            unlockPin.text = ""
                            unlockPin.focus = false
                        }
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
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        visible: !keyfish.unlocked && keyfish.exists
                        wrapMode: Text.Wrap
                        color: Theme.secondaryColor
                        font.pixelSize: Theme.fontSizeSmall
                        text: "Restore is unavailable while a vault exists. Keyfish will not replace your vault."
                    }
                    TextField {
                        id: backupPath
                        width: parent.width
                        visible: !keyfish.unlocked
                        enabled: !keyfish.exists
                        label: "Encrypted backup file path"
                        placeholderText: "Path to encrypted backup"
                        inputMethodHints: Qt.ImhNoPredictiveText
                    }
                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !keyfish.unlocked
                        enabled: !keyfish.exists && backupPath.text.length > 0 && password.text.length > 0
                        text: "Restore backup"
                        onClicked: {
                            keyfish.restoreBackup(backupPath.text, password.text)
                            password.text = ""
                            confirmPassword.text = ""
                        }
                    }
                    SearchField {
                        id: search
                        width: parent.width
                        visible: keyfish.unlocked
                        placeholderText: "Search accounts"
                    }
                    Repeater {
                        model: keyfish.accounts
                        BackgroundItem {
                            id: card
                            property var account: modelData
                            Timer {
                                interval: 1000
                                running: keyfish.unlocked
                                repeat: true
                                onTriggered: card.account = keyfish.accountAt(index)
                            }
                            width: content.width - 2*Theme.horizontalPageMargin
                            x: Theme.horizontalPageMargin
                            height: cardBody.height + 2*Theme.paddingMedium
                            visible: search.text.length === 0 ||
                                     account.label.toLowerCase().indexOf(search.text.toLowerCase()) !== -1 ||
                                     account.issuer.toLowerCase().indexOf(search.text.toLowerCase()) !== -1
                            onClicked: keyfish.copyCode(index)
                            onPressAndHold: pageStack.push(removeDialog, { accountIndex: index, accountLabel: account.label })
                            Rectangle {
                                anchors.fill: parent
                                radius: Theme.paddingMedium
                                color: card.highlighted ? Theme.rgba(Theme.highlightColor, 0.2) : Theme.rgba(Theme.highlightBackgroundColor, 0.12)
                                border.color: Theme.rgba(Theme.highlightColor, 0.25)
                            }
                            Column {
                                id: cardBody
                                x: Theme.paddingMedium
                                y: Theme.paddingMedium
                                width: parent.width - 2*x
                                spacing: Theme.paddingSmall
                                Item {
                                    width: parent.width
                                    height: Math.max(names.height, countdown.height)
                                    Rectangle {
                                        id: badge
                                        width: Theme.itemSizeSmall
                                        height: width
                                        radius: Theme.paddingSmall
                                        color: Theme.rgba(Theme.highlightColor, 0.15)
                                        Label {
                                            anchors.centerIn: parent
                                            color: Theme.highlightColor
                                            font.pixelSize: Theme.fontSizeLarge
                                            text: (account.issuer || account.label).charAt(0).toUpperCase()
                                        }
                                    }
                                    Column {
                                        id: names
                                        anchors.left: badge.right
                                        anchors.leftMargin: Theme.paddingMedium
                                        anchors.right: countdown.left
                                        anchors.rightMargin: Theme.paddingSmall
                                        Label {
                                            width: parent.width
                                            text: account.issuer || account.label
                                            truncationMode: TruncationMode.Fade
                                        }
                                        Label {
                                            width: parent.width
                                            color: Theme.secondaryColor
                                            font.pixelSize: Theme.fontSizeSmall
                                            text: account.label
                                            truncationMode: TruncationMode.Fade
                                        }
                                    }
                                    Item {
                                        id: countdown
                                        width: Theme.itemSizeSmall
                                        height: width
                                        anchors.right: parent.right
                                        Canvas {
                                            id: ring
                                            anchors.fill: parent
                                            property int remaining: account.remaining
                                            property int period: account.period
                                            onRemainingChanged: requestPaint()
                                            onPaint: {
                                                var c = getContext("2d")
                                                c.clearRect(0, 0, width, height)
                                                var center = width/2
                                                var radius = center - Theme.paddingSmall
                                                c.lineWidth = Math.max(3, Theme.paddingSmall/2)
                                                c.strokeStyle = Theme.rgba(Theme.highlightColor, 0.25)
                                                c.beginPath(); c.arc(center, center, radius, 0, 2*Math.PI); c.stroke()
                                                c.strokeStyle = Theme.highlightColor
                                                c.beginPath(); c.arc(center, center, radius, -Math.PI/2,
                                                    -Math.PI/2 + 2*Math.PI*remaining/period); c.stroke()
                                            }
                                        }
                                        Label { anchors.centerIn: parent; font.pixelSize: Theme.fontSizeSmall; text: account.remaining }
                                    }
                                }
                                Separator { width: parent.width; color: Theme.rgba(Theme.highlightColor, 0.3) }
                                Item {
                                    width: parent.width
                                    height: Math.max(current.height, next.height)
                                    Label {
                                        id: current
                                        anchors.left: parent.left
                                        anchors.verticalCenter: parent.verticalCenter
                                        font.pixelSize: Theme.fontSizeExtraLarge
                                        text: page.formatCode(account.code)
                                    }
                                    Column {
                                        id: next
                                        anchors.right: parent.right
                                        Label { anchors.right: parent.right; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeExtraSmall; text: "Next" }
                                        Label { anchors.right: parent.right; font.pixelSize: Theme.fontSizeSmall; text: page.formatCode(account.nextCode) }
                                    }
                                }
                            }
                        }
                    }
                    Item { width: 1; height: Theme.paddingLarge }
                }
            }
        }
    }
}

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 740
    height: 660
    minimumWidth: 560
    minimumHeight: 620
    visible: true
    title: "Freefall"
    color: theme.background
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    Shortcut { sequence: "Escape"; onActivated: voice.busy ? voice.cancel() : backend.running ? backend.stop() : win.close() }
    Shortcut { sequence: "Ctrl+Return"; enabled: preview.enabled; onActivated: preview.clicked() }

    Shortcut { sequence: "Ctrl+Space"; autoRepeat: false; enabled: speak.enabled; onActivated: speak.clicked() }
    Connections {
        target: voice
        function onTranscribed(text) {
            task.text = text
            task.forceActiveFocus()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 12
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        RowLayout {
            spacing: 12
            Image { source: "qrc:/freefall-omarchy.svg"; sourceSize.width: 38; sourceSize.height: 38 }
            Label { text: "Freefall"; font.pointSize: 20; font.bold: true; Layout.fillWidth: true }
            Label { text: qsTr("PREVIEW"); color: theme.accent; font.bold: true; font.letterSpacing: 2 }
        }
        Label { text: qsTr("Review your words before previewing a task."); wrapMode: Text.Wrap; Layout.fillWidth: true }
        TextField {
            id: task
            objectName: "task"
            placeholderText: qsTr("What would you like to do?")
            Layout.fillWidth: true
            enabled: !backend.running && !voice.busy
            focus: true
            maximumLength: 2000
            onTextChanged: backend.invalidate()
            onAccepted: if (preview.enabled) preview.clicked()
        }
        RowLayout {
            ComboBox {
                id: provider
                objectName: "provider"
                Layout.fillWidth: true
                enabled: !voice.busy && !backend.running
                model: ["OpenAI · gpt-4o-mini-transcribe", qsTr("Parakeet v3 · On device")]
                onActivated: voice.cancel()
            }
            Button {
                id: speak
                objectName: "speak"
                Material.roundedScale: theme.radius
                enabled: !backend.running && (!voice.busy || voice.recording)
                text: voice.recording ? (provider.currentIndex === 0 ? qsTr("Send to OpenAI") : qsTr("Transcribe"))
                                      : qsTr("Record · Ctrl+Space")
                onClicked: {
                    if (voice.recording) voice.finish()
                    else {
                        backend.invalidate()
                        voice.record(provider.currentIndex === 1)
                    }
                }
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: voice.message || (provider.currentIndex === 0
                ? qsTr("Finishing a recording sends audio to OpenAI. An API key is required.")
                : qsTr("Audio stays on this computer."))
        }
        RowLayout {
            RadioButton { id: offline; onCheckedChanged: backend.invalidate(); text: qsTr("Offline"); checked: true; enabled: !backend.running && !voice.busy }
            RadioButton { id: sample; objectName: "sample"; text: qsTr("Sample screen"); enabled: !backend.running && !voice.busy }
            RadioButton { id: real; onCheckedChanged: backend.invalidate(); objectName: "real"; text: qsTr("One window"); enabled: !backend.running && !voice.busy }
            TextField {
                id: target
                onTextChanged: backend.invalidate()
                visible: real.checked
                enabled: !backend.running && !voice.busy
                Layout.fillWidth: true
                placeholderText: qsTr("App name or pid:1234")
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: offline.checked ? qsTr("Try “open terminal” or “open browser”. Previewing here stays local.")
                  : real.checked ? qsTr("Choose the matching window in the portal. Its contents may reach the configured model.")
                               : qsTr("The model receives your request and a sample screen. Your desktop stays private.")
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Qt.alpha(theme.foreground, 0.045)
            radius: theme.radius
            border.color: Qt.alpha(theme.foreground, 0.16)
            ScrollView {
                anchors.fill: parent
                anchors.margins: 12
                TextArea {
                    readOnly: true
                    selectByMouse: true
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    text: !offline.checked && !backend.available ? qsTr("Freefall Linux client missing. Add freefall-linux to PATH and reopen this window.")
                          : backend.output || (backend.running ? qsTr("Waiting for Freefall…") : qsTr("The preview will appear here."))
                }
            }
        }
        RowLayout {
            Label { text: backend.running ? qsTr("Esc to stop") : qsTr("Ctrl+Enter to preview"); Layout.fillWidth: true }
            Button {
                id: execute
                objectName: "execute"
                visible: offline.checked && backend.action.length > 0
                enabled: visible && !voice.busy && !backend.running
                text: qsTr("Launch %1").arg(backend.action)
                Material.roundedScale: theme.radius
                onClicked: backend.launch(task.text)
            }
            Button {
                id: preview
                objectName: "preview"
                text: backend.running ? qsTr("Stop") : qsTr("Preview")
                highlighted: true
                enabled: !voice.busy && (backend.running || ((offline.checked || backend.available) && task.text.trim().length > 0 && (!real.checked || target.text.trim().length > 0)))
                Material.roundedScale: theme.radius
                contentItem: Label {
                    text: preview.text
                    font: preview.font
                    color: preview.enabled ? theme.accentForeground : theme.foreground
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (backend.running) backend.stop()
                    else if (offline.checked) backend.offline(task.text)
                    else backend.preview(task.text, real.checked, target.text)
                }
            }
        }
    }
}

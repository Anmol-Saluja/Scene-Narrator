import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import SceneNarrator.Core

ApplicationWindow {
    id: win
    width: 1100; height: 720
    visible: true
    title: "Scene Narrator"

    AppSettings { id: appSettings }
    SceneModel { id: scenes; text: editor.text }
    AiClient {
        id: ai
        settings: appSettings
        onFailed: (message) => status.text = message
        onFinished: status.text = "Summary ready"
    }
    TtsClient {
        id: tts
        settings: appSettings
        onFailed: (message) => status.text = message
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            Label { text: "Scene Narrator"; font.bold: true; Layout.leftMargin: 8 }
            Item { Layout.fillWidth: true }
            Label { id: status; color: "#666"; elide: Label.ElideRight; Layout.maximumWidth: 420 }
            ToolButton { text: "Settings"; onClicked: settingsDialog.open() }
        }
    }

    SplitView {
        anchors.fill: parent

        // Scene list
        ListView {
            id: sceneList
            SplitView.preferredWidth: 260
            model: scenes
            clip: true
            currentIndex: -1
            delegate: ItemDelegate {
                width: ListView.view.width
                highlighted: ListView.isCurrentItem
                text: (index + 1) + ". " + heading
                onClicked: {
                    sceneList.currentIndex = index
                    const pos = editor.text.split("\n").slice(0, startLine).join("\n").length
                    editor.cursorPosition = pos + (startLine > 0 ? 1 : 0)
                    editor.forceActiveFocus()
                }
            }
            header: Label { padding: 10; text: scenes.count + " scenes"; color: "#666" }
        }

        // Script editor
        ScrollView {
            SplitView.fillWidth: true
            TextArea {
                id: editor
                font.family: "Courier"
                font.pointSize: 12
                wrapMode: TextArea.Wrap
                placeholderText: "Write or paste a screenplay. Scene headings start with INT. or EXT."
                text: "INT. CHAI STALL - DAWN\n\nRAVI (20s) counts coins while the kettle hisses.\n\nRAVI\nTwo more months and I can rent the shop.\n\nEXT. MARKET ROAD - CONTINUOUS\n\nA municipal truck stops. An OFFICER points at the stall.\n\nOFFICER\nThis stall comes down today."
            }
        }

        // AI panel
        Pane {
            SplitView.preferredWidth: 340
            ColumnLayout {
                anchors.fill: parent
                spacing: 8
                Label {
                    text: sceneList.currentIndex >= 0 ? "Scene " + (sceneList.currentIndex + 1) : "Pick a scene"
                    font.bold: true
                }
                RowLayout {
                    Button {
                        text: ai.busy ? "Summarising…" : "Summarise"
                        enabled: sceneList.currentIndex >= 0 && !ai.busy
                        onClicked: { status.text = ""; ai.summarizeScene(scenes.sceneText(sceneList.currentIndex)) }
                    }
                    Button {
                        text: tts.playing ? "Stop" : (tts.busy ? "Loading voice…" : "Narrate")
                        enabled: ai.text.length > 0 || tts.playing
                        onClicked: tts.playing || tts.busy ? tts.stop() : tts.speak(ai.text)
                    }
                    Button { text: "Cancel"; visible: ai.busy; onClicked: ai.cancel() }
                }
                ScrollView {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    TextArea {
                        readOnly: true; wrapMode: TextArea.Wrap
                        text: ai.text
                        placeholderText: "The summary streams in here."
                    }
                }
                Label { text: "Volume" }
                Slider { from: 0; to: 1; value: tts.volume; onMoved: tts.volume = value; Layout.fillWidth: true }
            }
        }
    }

    Dialog {
        id: settingsDialog
        title: "AI endpoint (OpenAI-compatible)"
        modal: true; anchors.centerIn: parent; width: 460
        standardButtons: Dialog.Close
        GridLayout {
            columns: 2; anchors.fill: parent
            Label { text: "Base URL" }
            TextField { text: appSettings.baseUrl; onEditingFinished: appSettings.baseUrl = text; Layout.fillWidth: true }
            Label { text: "API key" }
            TextField { text: appSettings.apiKey; echoMode: TextInput.Password; onEditingFinished: appSettings.apiKey = text; Layout.fillWidth: true }
            Label { text: "Chat model" }
            TextField { text: appSettings.chatModel; onEditingFinished: appSettings.chatModel = text; Layout.fillWidth: true }
            Label { text: "TTS model" }
            TextField { text: appSettings.ttsModel; onEditingFinished: appSettings.ttsModel = text; Layout.fillWidth: true }
            Label { text: "Voice" }
            TextField { text: appSettings.voice; onEditingFinished: appSettings.voice = text; Layout.fillWidth: true }
        }
    }
}

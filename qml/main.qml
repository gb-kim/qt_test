import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.3
import QtQuick.Window 2.12
import QtQuick.VirtualKeyboard 2.4
import QtQuick.VirtualKeyboard.Settings 2.4

ApplicationWindow {
    id: root
    visible: true
    width: 640
    height: 480
    title: qsTr("MSOCKET Test Program.")

    property bool enableQtVirtualKeyboard: true

    StackView {
        id: stackView
        anchors.fill: parent
        initialItem: MainView {}
    }

    onClosing: {
        console.log("Event onClosing");
        if (!mainWindow.closeEvent()) {
            close.accepted = false;
        }
    }

    InputPanel {
        id: inputPanel
        z: 89
        y: stackView.height
        x: 10
        width: 780

        states: State {
            name: "visible"
            when: enableQtVirtualKeyboard && inputPanel.active
            PropertyChanges {
                target: inputPanel
                y: stackView.height - inputPanel.height
            }
        }
        transitions: Transition {
            id: inputPanelTransition
            from: ""
            to: "visible"
            reversible: true
            enabled: !VirtualKeyboardSettings.fullScreenMode
            ParallelAnimation {
                NumberAnimation {
                    properties: "y"
                    duration: 250
                    easing.type: Easing.InOutQuad
                }
            }
        }
        Binding {
            target: InputContext
            property: "animating"
            value: inputPanelTransition.running
        }
    }

    Binding {
        target: VirtualKeyboardSettings
        property: "fullScreenMode"
        value: stackView.height > 0 && (stackView.width / stackView.height) > (16.0 / 9.0)
    }
}

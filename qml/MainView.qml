import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.3
import QtQuick.Window 2.12
import QtQuick.VirtualKeyboard 2.4

Page {
    id: root
    objectName: "mainView"
    visible: true
    width: 640
    height: 480

    property int listWidth: root.width

    ColumnLayout {
        anchors.fill: parent
        Row {
            Layout.fillWidth: true
            Layout.margins: 6
            spacing: 6
            Label {
                height: parent.height
                text: "Log Level"
                verticalAlignment: Text.AlignVCenter
            }
            ComboBox {
                id: cbxLogLevel
                height: 25
                model: ["FATAL", "ERROR", "WARN", "INFO", "DEBUG"]
                currentIndex: 3
                onCurrentIndexChanged: {
                    mainViewModel.selectLogLevel(currentIndex)
                    console.log("Selected item:", currentIndex)
                }
            }
        }

        ListView {
            id : mylist
            Layout.fillWidth: true
            Layout.fillHeight: true
            header: listViewHeader
            delegate: listViewDelegate
            model: logListModel;
            ScrollBar.vertical : ScrollBar {
                policy:ScrollBar.AlwaysOn //or AsNeeded
            }
        }

        Component {
            id: listViewHeader
            Rectangle {
                id: listDelegateArea
                width: listWidth
                height: 30
                color: "lightgray"
                border.color: "gray"
                Row {
                    width: listWidth
                    height: 30
                    Label {
                        width: 100
                        height: parent.height
                        text: "Time"
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        width: 100
                        height: parent.height
                        text: "Type"
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        width: parent.width - 200
                        height: parent.height
                        text: "Message"
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                    }
                }
            }
        }
        Component {
            id: listViewDelegate
            Rectangle {
                id: listDelegateArea
                width: listWidth
                height: 30
                color: "white"
                border.color: "gray"
                Row {
                    width: listWidth
                    height: 30
                    Label {
                        width: 100
                        height: parent.height
                        text: model.time
                        color: model.color
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        width: 100
                        height: parent.height
                        text: model.type
                        color: model.color
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Label {
                        width: parent.width - 200
                        height: parent.height
                        text: model.text
                        color: model.color
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                    }
                }
                MouseArea {
                    id: listMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: {
                        parent.color = "lightBlue"
                    }
                    onExited: {
                        parent.color = "white"
                    }
                }
            }
        }

        Label {
            text: mainViewModel.statusMsg
        }
    }
}

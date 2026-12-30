import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    width: 720; height: 480; visible: true
    title: "OTA Update HMI (simulation)"

    ListView {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8
        model: fleet.vehicles

        delegate: Frame {
            required property var modelData
            required property int index
            width: ListView.view.width

            RowLayout {
                anchors.fill: parent
                ColumnLayout {
                    Layout.fillWidth: true
                    Label { text: modelData.name + ": " + modelData.state; font.bold: true }
                    Label { text: modelData.info }
                    Label { text: modelData.reason; visible: text !== "" }
                }
                Button {
                    text: "Fix issue"; enabled: modelData.canFix
                    onClicked: fleet.fixAt(index)
                }
                Button {
                    text: "Approve"; enabled: modelData.canApprove
                    onClicked: fleet.approveAt(index)
                }
                Button {
                    text: "Reject"; enabled: modelData.canReject
                    onClicked: fleet.rejectAt(index)
                }
            }
        }
    }
}

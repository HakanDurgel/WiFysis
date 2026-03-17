import QtQuick 2.9

Item {

    Column {
        anchors.fill: parent

        Item {
            height: parent.height * 0.1
            width: parent.width
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter

            Text {
                id: text1
                text: qsTr("Text")
                font.pixelSize: 12
            }
        }
    }
}

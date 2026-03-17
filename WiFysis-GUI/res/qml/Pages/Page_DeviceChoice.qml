import QtQuick 2.9

import "../Theme" as Theme
import "../Controls" as WiFysisControls

Item {

    Column {
        //id: column
        anchors.fill: parent
        spacing: 32

        Item {
            // Seperator
            height: parent.height * 0.05
            width: parent.width
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter

            WiFysisControls.HeaderText_H1 {
                text: qsTr("Choose your WiFi-Device")
                width: parent.parent.width * 0.5
            }


        }
    }
}

import QtQuick 2.9

import "../Controls" as WiFysisControls

Item {

    Column {
        anchors.fill: parent

        Item {
            height: parent.height * 0.1
            width: parent.width
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter

            WiFysisControls.HeaderText_H1 {
                text: qsTr("Text")
            }
        }
    }
}

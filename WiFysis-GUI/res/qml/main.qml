import QtQuick 2.9
import QtQuick.Controls 2.2

import "Meta" as Meta

ApplicationWindow {
    visible: true

    width: Meta.Constants.appWidth
    minimumWidth: 1024

    height: Meta.Constants.appHeight
    minimumHeight: Meta.Constants.appHeight

    title: qsTr("WiFySys - Wifi Airtracing")

    MainContext {
        id: mainScreen
        anchors.centerIn: parent
    }
}

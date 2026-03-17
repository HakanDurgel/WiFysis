pragma Singleton
import QtQuick 2.9

QtObject {

    readonly property color bg_LIGHT:   "#62231a"
    readonly property color bg_DARK:    "#370c06"

    readonly property color textColor:  "#F9FAFB"
    readonly property color textBorder: Qt.darker(bg_DARK, 3)

    readonly property FontLoader fontRoboto: FontLoader {
        id: fontRoboto
        source: "qrc:/Fonts/Roboto.ttf"
    }
}

/*
This is a UI file (.ui.qml) that is intended to be edited in Qt Design Studio only.
It is supposed to be strictly declarative and only uses a subset of QML. If you edit
this file manually, you might introduce QML code that is not supported by Qt Design Studio.
Check out https://doc.qt.io/qtcreator/creator-quick-ui-forms.html for details on .ui.qml files.
*/
import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

import "Meta" as Meta
import "Pages" as Pages
import "Theme" as Theme

Rectangle {
    id: mainContainer
    anchors.fill: parent

    color: Theme.RedRyder.textColor

    gradient: Gradient {
        GradientStop {
            position: 0
            color: Theme.RedRyder.bg_LIGHT
        }

        GradientStop {
            position: 1
            color: Theme.RedRyder.bg_DARK
        }
    }

    antialiasing: true
    /*
    View3D {
        id: view3D
        anchors.fill: parent
    }
*/
    SwipeView {
        id: pageSwipe
        currentIndex: 0
        anchors.fill: parent
        interactive: false
        padding: 12

        Pages.Page_DeviceChoice {
            id: page_deviceChoice
        }

        Pages.Page_Configuration {
            id: page_config
        }

        Pages.Page_Recording {
            id: page_recording
        }
    }
}

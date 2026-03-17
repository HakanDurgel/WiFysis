import QtQuick 2.9
import "../Theme" as Theme


Text {
    font.bold: true

    color: Theme.RedRyder.textColor
    fontSizeMode: Text.HorizontalFit

    font.pointSize: 200
    minimumPointSize: 2

    style: Text.Outline
    styleColor: Theme.RedRyder.textBorder

    font.family: Theme.RedRyder.fontRoboto.name
    font.weight: Font.DemiBold
}

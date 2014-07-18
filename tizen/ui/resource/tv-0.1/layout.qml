import QtQuick 2.0
import EmulatorComponent 1.0

Item {
    property string version: "1.0"

    Layout {
        objectName: "portrait"
        display: Region { left: 28; top: 28; width: 1920; height: 1080 }

        mainImage: "background.png"
        pressedImage: "background_pressed.png"
    }
}

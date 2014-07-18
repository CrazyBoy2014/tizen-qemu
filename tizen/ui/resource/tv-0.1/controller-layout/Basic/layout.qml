import EmulatorComponent 1.0

Layout {
    property string version: "1.0"

    mainImage: "default_remocon.png"
    pressedImage: "default_remocon_p.png"

    KeyList {
        Key { objectName: "Power"; keycode: 116
            Region { left: 14; top: 22; width: 34; height: 34 }
            tooltip: "Power"
        }
    }
}

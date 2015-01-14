import EmulatorComponent 1.0

EmulatorUI {
    property string version: "1.0"

    FormList {
        Form {
            objectName: "portrait"
            display: Region { left: 26; top: 60; width: 320; height: 320 }

            mainImage: "default_0.png"
            pressedImage: "default_0_p.png"

            KeyList {
                Key { objectName: "Power"; keycode: 116
                    Region { left: 372; top: 116; width: 12; height: 80 }
                    tooltip: "Power"
                }
            }
        }

        Form {
            objectName: "landscape"
            display: Region { left: 60; top: 38; width: 320; height: 320 }

            mainImage: "default_L90.png"
            pressedImage: "default_L90_p.png"

            KeyList {
                Key { objectName: "Power"; keycode: 116
                    Region { left: 116; top: 0; width: 80; height: 12 }
                    tooltip: "Power"
                }
            }
        }

        Form {
            objectName: "reverse portrait"
            display: Region { left: 38; top: 60; width: 320; height: 320 }

            mainImage: "default_180.png"
            pressedImage: "default_180_p.png"

            KeyList {
                Key { objectName: "Power"; keycode: 116
                    Region { left: 0; top: 244; width: 12; height: 80 }
                    tooltip: "Power"
                }
            }
        }

        Form {
            objectName: "reverse landscape"
            display: Region { left: 60; top: 26; width: 320; height: 320 }

            mainImage: "default_R90.png"
            pressedImage: "default_R90_p.png"

            KeyList {
                Key { objectName: "Power"; keycode: 116
                    Region { left: 244; top: 372; width: 80; height: 12 }
                    tooltip: "Power"
                }
            }
        }
    }
}

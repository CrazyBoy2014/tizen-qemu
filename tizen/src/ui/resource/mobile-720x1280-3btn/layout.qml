import EmulatorComponent 1.0

EmulatorUI {
    property string version: "1.0"

    FormList {
        Form {
            objectName: "portrait"
            display: Region { left: 67; top: 116; width: 720; height: 1280 }

            mainImage: "default_0.png"
            pressedImage: "default_0_p.png"

            KeyList {
                Key { objectName: "Menu"; keycode: 169
                    Region { left: 210; top: 1401; width: 84; height: 84 }
                    tooltip: "Menu"
                }
                Key { objectName: "Home"; keycode: 139
                    Region { left: 390; top: 1401; width: 84; height: 84 }
                    tooltip: "Home"
                }
                Key { objectName: "Back"; keycode: 158
                    Region { left: 570; top: 1401; width: 84; height: 84 }
                    tooltip: "Back"
                }
                Key { objectName: "Power"; keycode: 116
                    Region { left: 841; top: 1309; width: 24; height: 96 }
                    tooltip: "Power"
                }
                Key { objectName: "Volume +"; keycode: 115
                    Region { left: 841; top: 108; width: 24; height: 96 }
                    tooltip: "Volume +"
                }
                Key { objectName: "Volume -"; keycode: 114
                    Region { left: 841; top: 219; width: 24; height: 96 }
                    tooltip: "Volume -"
                }
            }
        }

        Form {
            objectName: "landscape"
            display: Region { left: 116; top: 78; width: 1280; height: 720 }

            mainImage: "default_L90.png"
            pressedImage: "default_L90_p.png"

            KeyList {
                Key { objectName: "Menu"; keycode: 169
                    Region { left: 1400; top: 570; width: 84; height: 84 }
                    tooltip: "Menu"
                }
                Key { objectName: "Home"; keycode: 139
                    Region { left: 1400; top: 392; width: 84; height: 84 }
                    tooltip: "Home"
                }
                Key { objectName: "Back"; keycode: 158
                    Region { left: 1400; top: 210; width: 84; height: 84 }
                    tooltip: "Back"
                }
                Key { objectName: "Power"; keycode: 116
                    Region { left: 1308; top: 2; width: 96; height: 24 }
                    tooltip: "Power"
                }
                Key { objectName: "Volume +"; keycode: 115
                    Region { left: 108; top: 2; width: 96; height: 24 }
                    tooltip: "Volume +"
                }
                Key { objectName: "Volume -"; keycode: 114
                    Region { left: 217; top: 2; width: 96; height: 24 }
                    tooltip: "Volume -"
                }
            }
        }

        Form {
            objectName: "reverse portrait"
            display: Region { left: 78; top: 117; width: 720; height: 1280 }

            mainImage: "default_180.png"
            pressedImage: "default_180_p.png"

            KeyList {
                Key { objectName: "Menu"; keycode: 169
                    Region { left: 570; top: 30; width: 84; height: 84 }
                    tooltip: "Menu"
                }
                Key { objectName: "Home"; keycode: 139
                    Region { left: 390; top: 30; width: 84; height: 84 }
                    tooltip: "Home"
                }
                Key { objectName: "Back"; keycode: 158
                    Region { left: 210; top: 30; width: 84; height: 84 }
                    tooltip: "Back"
                }
                Key { objectName: "Power"; keycode: 116
                    Region { left: 2; top: 110; width: 24; height: 96 }
                    tooltip: "Power"
                }
                Key { objectName: "Volume +"; keycode: 115
                    Region { left: 2; top: 1310; width: 24; height: 96 }
                    tooltip: "Volume +"
                }
                Key { objectName: "Volume -"; keycode: 114
                    Region { left: 2; top: 1200; width: 24; height: 96 }
                    tooltip: "Volume -"
                }
            }
        }

        Form {
            objectName: "reverse landscape"
            display: Region { left: 117; top: 67; width: 1280; height: 720 }

            mainImage: "default_R90.png"
            pressedImage: "default_R90_p.png"

            KeyList {
                Key { objectName: "Menu"; keycode: 169
                    Region { left: 28; top: 209; width: 84; height: 84 }
                    tooltip: "Menu"
                }
                Key { objectName: "Home"; keycode: 139
                    Region { left: 28; top: 391; width: 84; height: 84 }
                    tooltip: "Home"
                }
                Key { objectName: "Back"; keycode: 158
                    Region { left: 28; top: 568; width: 84; height: 84 }
                    tooltip: "Back"
                }
                Key { objectName: "Power"; keycode: 116
                    Region { left: 109; top: 841; width: 96; height: 24 }
                    tooltip: "Power"
                }
                Key { objectName: "Volume +"; keycode: 115
                    Region { left: 1309; top: 841; width: 96; height: 24 }
                    tooltip: "Volume +"
                }
                Key { objectName: "Volume -"; keycode: 114
                    Region { left: 1199; top: 841; width: 96; height: 24 }
                    tooltip: "Volume -"
                }
            }
        }
    }
}

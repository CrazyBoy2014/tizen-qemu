[[DEFAULT_VALUE]]
skin_path=${HOME}/tizen-sdk/platforms/mobile-2.3/emulator-resources/skins/mobile-general-3btn/
resolution=720x1280
sensors=accel&geo&gyro&light&proxi
jacks=earjack&charger&usb
max_point=10
mac=00:13:77:8A:48:A6

[[SKIN_OPTIONS]]
skin.path=${skin_path}
vm.path=${vm_path}
resolution=${resolution}

[[QEMU_OPTIONS]]
-device virtio-esm-pci
-device virtio-hwkey-pci
-device virtio-evdi-pci
-device virtio-sensor-pci,sensors=${sensors}
-device virtio-power-pci
-device virtio-jack-pci,jacks=${jacks}
-device virtio-touchscreen-pci,max_point=${max_point}
-device codec-pci
-device maru-brightness
-device maru-overlay
-device maru-camera
[!no-nfc]-device [!no-nfc]virtio-nfc-pci
-soundhw ac97
-enable-vigs -vigs-backend gl
-enable-yagl -yagl-backend vigs
-netdev user,id=net0
-device virtio-net-pci,netdev=net0,mac=${mac}
-rtc base=utc
-vga none
-enable-kvm
-usb
-M maru-x86-machine
-L /home/caramis/tizen-sdk/tools/emulator/data/bios
-drive file=${vm_path}/emulimg-test.x86,if=virtio,index=1
-drive file=${vm_path}/swap-test.img,if=virtio,index=2
-serial file:${vm_path}/logs/emulator.klog
-kernel /home/caramis/tizen-sdk/tools/emulator/data/kernel/bzImage.x86
-append "console=ttyS0 video=LVDS-1:720x1280-32@60 dpi=3160 ip=10.0.2.16::10.0.2.2:255.255.255.0::eth0:none vm_name=test"

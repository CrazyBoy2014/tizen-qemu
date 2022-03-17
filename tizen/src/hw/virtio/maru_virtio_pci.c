/*
 * Maru virtio pci
 *
 * Copyright (C) 2014 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * SeokYeon Hwang <syeon.hwang@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 * refer to hw/virtio/virtio-pci.c
 */

#include "qemu/osdep.h"
#include "hw/virtio/virtio-pci.h"

#include "hw/maru_device_ids.h"
#include "hw/qdev-properties.h"
#include "maru_virtio_evdi.h"
#include "maru_virtio_esm.h"
#include "maru_virtio_input.h"
#include "maru_virtio_sensor.h"
#include "maru_virtio_jack.h"
#include "maru_virtio_power.h"
#include "maru_virtio_nfc.h"
#include "maru_virtio_vmodem.h"
#include "maru_virtio_tablet.h"

typedef struct VirtIOTouchscreenPCI VirtIOTouchscreenPCI;
typedef struct VirtIOEVDIPCI VirtIOEVDIPCI;
typedef struct VirtIOESMPCI VirtIOESMPCI;
typedef struct VirtIOHWKeyPCI VirtIOHWKeyPCI;
typedef struct VirtIOKeyboardPCI VirtIOKeyboardPCI;
typedef struct VirtIOSENSORPCI VirtIOSENSORPCI;
typedef struct VirtIONFCPCI VirtIONFCPCI;
typedef struct VirtIOPOWERPCI VirtIOPOWERPCI;
typedef struct VirtIOJACKPCI VirtIOJACKPCI;
typedef struct VirtIOVModemPCI VirtIOVModemPCI;
typedef struct VirtIORotaryPCI VirtIORotaryPCI;
typedef struct VirtIOTabletPCI VirtIOTabletPCI;

/*
 * virtio-maru-touchscreen-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_TOUCHSCREEN_PCI "virtio-maru-touchscreen-pci"
#define VIRTIO_MARU_TOUCHSCREEN_PCI(obj) \
        OBJECT_CHECK(VirtIOTouchscreenPCI, (obj), TYPE_VIRTIO_MARU_TOUCHSCREEN_PCI)

struct VirtIOTouchscreenPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOTouchscreen vdev;
};

/*
 * virtio-maru-keyboard-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_KEYBOARD_PCI "virtio-maru-keyboard-pci"
#define VIRTIO_MARU_KEYBOARD_PCI(obj) \
        OBJECT_CHECK(VirtIOKeyboardPCI, (obj), TYPE_VIRTIO_MARU_KEYBOARD_PCI)

struct VirtIOKeyboardPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOKeyboard vdev;
};

/*
 * virtio-maru-evdi-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_EVDI_PCI "virtio-maru-evdi-pci"
#define VIRTIO_MARU_EVDI_PCI(obj) \
        OBJECT_CHECK(VirtIOEVDIPCI, (obj), TYPE_VIRTIO_MARU_EVDI_PCI)

struct VirtIOEVDIPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOEVDI vdev;
};

/*
 * virtio-maru-esm-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_ESM_PCI "virtio-maru-esm-pci"
#define VIRTIO_MARU_ESM_PCI(obj) \
        OBJECT_CHECK(VirtIOESMPCI, (obj), TYPE_VIRTIO_MARU_ESM_PCI)
struct VirtIOESMPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOESM vdev;
};

/*
 * virtio-maru-hwkey-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_HWKEY_PCI "virtio-maru-hwkey-pci"
#define VIRTIO_MARU_HWKEY_PCI(obj) \
        OBJECT_CHECK(VirtIOHWKeyPCI, (obj), TYPE_VIRTIO_MARU_HWKEY_PCI)
struct VirtIOHWKeyPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOHWKey vdev;
};

/*
 * virtio-maru-tablet-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_TABLET_PCI "virtio-maru-tablet-pci"
#define VIRTIO_MARU_TABLET_PCI(obj) \
        OBJECT_CHECK(VirtIOTabletPCI, (obj), TYPE_VIRTIO_MARU_TABLET_PCI)
struct VirtIOTabletPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOTablet vdev;
};

/*
 * virtio-maru-sensor-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_SENSOR_PCI "virtio-maru-sensor-pci"
#define VIRTIO_MARU_SENSOR_PCI(obj) \
        OBJECT_CHECK(VirtIOSENSORPCI, (obj), TYPE_VIRTIO_MARU_SENSOR_PCI)

struct VirtIOSENSORPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOSENSOR vdev;
};

/*
 * virtio-maru-nfc-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_NFC_PCI "virtio-maru-nfc-pci"
#define VIRTIO_MARU_NFC_PCI(obj) \
        OBJECT_CHECK(VirtIONFCPCI, (obj), TYPE_VIRTIO_MARU_NFC_PCI)

struct VirtIONFCPCI {
    VirtIOPCIProxy parent_obj;
    VirtIONFC vdev;
};

/*
 * virtio-maru-jack-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_JACK_PCI "virtio-maru-jack-pci"
#define VIRTIO_MARU_JACK_PCI(obj) \
        OBJECT_CHECK(VirtIOJACKPCI, (obj), TYPE_VIRTIO_MARU_JACK_PCI)

struct VirtIOJACKPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOJACK vdev;
};

/*
 * virtio-power-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_POWER_PCI "virtio-maru-power-pci"
#define VIRTIO_MARU_POWER_PCI(obj) \
        OBJECT_CHECK(VirtIOPOWERPCI, (obj), TYPE_VIRTIO_MARU_POWER_PCI)

struct VirtIOPOWERPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOPOWER vdev;
};

/*
 * virtio-maru-vmodem-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_VMODEM_PCI "virtio-maru-vmodem-pci"
#define VIRTIO_MARU_VMODEM_PCI(obj) \
        OBJECT_CHECK(VirtIOVModemPCI, (obj), TYPE_VIRTIO_MARU_VMODEM_PCI)
struct VirtIOVModemPCI {
    VirtIOPCIProxy parent_obj;
    VirtIOVModem vdev;
};

/*
 * virtio-maru-rotary-pci: This extends VirtioPCIProxy.
 */
#define TYPE_VIRTIO_MARU_ROTARY_PCI "virtio-maru-rotary-pci"
#define VIRTIO_MARU_ROTARY_PCI(obj) \
        OBJECT_CHECK(VirtIORotaryPCI, (obj), TYPE_VIRTIO_MARU_ROTARY_PCI)
struct VirtIORotaryPCI {
    VirtIOPCIProxy parent_obj;
    VirtIORotary vdev;
};


/* virtio-maru-touchscreen-pci */

static Property virtio_touchscreen_pci_properties[] = {
    DEFINE_PROP_END_OF_LIST(),
};

static void virtio_touchscreen_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOTouchscreenPCI *dev = VIRTIO_MARU_TOUCHSCREEN_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_touchscreen_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    device_class_set_props(dc,virtio_touchscreen_pci_properties);
    k->realize = virtio_touchscreen_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_TOUCHSCREEN;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_touchscreen_pci_instance_init(Object *obj)
{
    VirtIOTouchscreenPCI *dev = VIRTIO_MARU_TOUCHSCREEN_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_TOUCHSCREEN);

    dev->vdev.max_finger = DEFAULT_MAX_FINGER;
}

static TypeInfo virtio_touchscreen_pci_info = {
    .name          = TYPE_VIRTIO_MARU_TOUCHSCREEN_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOTouchscreenPCI),
    .instance_init = virtio_touchscreen_pci_instance_init,
    .class_init    = virtio_touchscreen_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
            { INTERFACE_PCIE_DEVICE },
            { INTERFACE_CONVENTIONAL_PCI_DEVICE },
            { }
        },
};

/* virtio-maru-keyboard-pci */

static void virtio_keyboard_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOKeyboardPCI *dev = VIRTIO_MARU_KEYBOARD_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_keyboard_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_keyboard_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_KEYBOARD;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_keyboard_pci_instance_init(Object *obj)
{
    VirtIOKeyboardPCI *dev = VIRTIO_MARU_KEYBOARD_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_KEYBOARD);
}

static TypeInfo virtio_keyboard_pci_info = {
    .name          = TYPE_VIRTIO_MARU_KEYBOARD_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOKeyboardPCI),
    .instance_init = virtio_keyboard_pci_instance_init,
    .class_init    = virtio_keyboard_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-esm-pci */

static void virtio_esm_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOESMPCI *dev = VIRTIO_MARU_ESM_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_esm_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_esm_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_ESM;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_esm_pci_instance_init(Object *obj)
{
    VirtIOESMPCI *dev = VIRTIO_MARU_ESM_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_ESM);
}

static TypeInfo virtio_esm_pci_info = {
    .name          = TYPE_VIRTIO_MARU_ESM_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOESMPCI),
    .instance_init = virtio_esm_pci_instance_init,
    .class_init    = virtio_esm_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-hwkey-pci */

static void virtio_hwkey_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOHWKeyPCI *dev = VIRTIO_MARU_HWKEY_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_hwkey_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize= virtio_hwkey_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_HWKEY;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_hwkey_pci_instance_init(Object *obj)
{
    VirtIOHWKeyPCI *dev = VIRTIO_MARU_HWKEY_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_HWKEY);
}

static TypeInfo virtio_hwkey_pci_info = {
    .name          = TYPE_VIRTIO_MARU_HWKEY_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOHWKeyPCI),
    .instance_init = virtio_hwkey_pci_instance_init,
    .class_init    = virtio_hwkey_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-tablet-pci */

static void virtio_tablet_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOTabletPCI *dev = VIRTIO_MARU_TABLET_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_tablet_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_tablet_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_TABLET;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_tablet_pci_instance_init(Object *obj)
{
    VirtIOTabletPCI *dev = VIRTIO_MARU_TABLET_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_TABLET);
}

static TypeInfo virtio_tablet_pci_info = {
    .name          = TYPE_VIRTIO_MARU_TABLET_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOTabletPCI),
    .instance_init = virtio_tablet_pci_instance_init,
    .class_init    = virtio_tablet_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-evdi-pci */

static Property virtio_evdi_pci_properties[] = {
    DEFINE_PROP_END_OF_LIST(),
};

static void virtio_evdi_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOEVDIPCI *dev = VIRTIO_MARU_EVDI_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_evdi_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_evdi_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_EVDI;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
    device_class_set_props(dc,virtio_evdi_pci_properties);
}

static void virtio_evdi_pci_instance_init(Object *obj)
{
    VirtIOEVDIPCI *dev = VIRTIO_MARU_EVDI_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_EVDI);
}

static TypeInfo virtio_evdi_pci_info = {
    .name          = TYPE_VIRTIO_MARU_EVDI_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOEVDIPCI),
    .instance_init = virtio_evdi_pci_instance_init,
    .class_init    = virtio_evdi_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },
};

/* virtio-maru-sensor-pci */

static Property virtio_sensor_pci_properties[] = {
    DEFINE_PROP_END_OF_LIST(),
};

static void virtio_sensor_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOSENSORPCI *dev = VIRTIO_MARU_SENSOR_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_sensor_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_sensor_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_SENSOR;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
    device_class_set_props(dc,virtio_sensor_pci_properties);
}

static void virtio_sensor_pci_instance_init(Object *obj)
{
    VirtIOSENSORPCI *dev = VIRTIO_MARU_SENSOR_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_SENSOR);
}

static TypeInfo virtio_sensor_pci_info = {
    .name          = TYPE_VIRTIO_MARU_SENSOR_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOSENSORPCI),
    .instance_init = virtio_sensor_pci_instance_init,
    .class_init    = virtio_sensor_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },
};

/* virtio maru NFC */

static void virtio_nfc_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIONFCPCI *dev = VIRTIO_MARU_NFC_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_nfc_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_nfc_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_NFC;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_nfc_pci_instance_init(Object *obj)
{
    VirtIONFCPCI *dev = VIRTIO_MARU_NFC_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_NFC);
}

static TypeInfo virtio_nfc_pci_info = {
    .name          = TYPE_VIRTIO_MARU_NFC_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIONFCPCI),
    .instance_init = virtio_nfc_pci_instance_init,
    .class_init    = virtio_nfc_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },
};

/* virtio-maru-jack-pci */

static Property virtio_jack_pci_properties[] = {
    DEFINE_PROP_END_OF_LIST(),
};

static void virtio_jack_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOJACKPCI *dev = VIRTIO_MARU_JACK_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_jack_pci_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_jack_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_JACK;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
    device_class_set_props(dc,virtio_jack_pci_properties);
}

static void virtio_jack_pci_instance_init(Object *obj)
{
    VirtIOJACKPCI *dev = VIRTIO_MARU_JACK_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_JACK);
}

static TypeInfo virtio_jack_pci_info = {
    .name          = TYPE_VIRTIO_MARU_JACK_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOJACKPCI),
    .instance_init = virtio_jack_pci_instance_init,
    .class_init    = virtio_jack_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-power-pci */

static void virtio_power_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOPOWERPCI *dev = VIRTIO_MARU_POWER_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_power_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_power_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_POWER;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_power_pci_instance_init(Object *obj)
{
    VirtIOPOWERPCI *dev = VIRTIO_MARU_POWER_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_POWER);
}

static TypeInfo virtio_power_pci_info = {
    .name          = TYPE_VIRTIO_MARU_POWER_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOPOWERPCI),
    .instance_init = virtio_power_pci_instance_init,
    .class_init    = virtio_power_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-vmodem-pci */

static void virtio_vmodem_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIOVModemPCI *dev = VIRTIO_MARU_VMODEM_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_vmodem_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_vmodem_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_VMODEM;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_vmodem_pci_instance_init(Object *obj)
{
    VirtIOVModemPCI *dev = VIRTIO_MARU_VMODEM_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_VMODEM);
}

static TypeInfo virtio_vmodem_pci_info = {
    .name          = TYPE_VIRTIO_MARU_VMODEM_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIOVModemPCI),
    .instance_init = virtio_vmodem_pci_instance_init,
    .class_init    = virtio_vmodem_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },

};

/* virtio-maru-rotary-pci */

static void virtio_rotary_pci_realize(VirtIOPCIProxy *vpci_dev, Error **errp)
{
    object_property_set_bool(OBJECT(vpci_dev), true, "disable-modern", errp);

    VirtIORotaryPCI *dev = VIRTIO_MARU_ROTARY_PCI(vpci_dev);
    DeviceState *vdev = DEVICE(&dev->vdev);

    qdev_set_parent_bus(vdev, BUS(&vpci_dev->bus));
    object_property_set_bool(OBJECT(vdev), true, "realized", errp);
}

static void virtio_rotary_pci_class_init(ObjectClass *klass, void *data)
{
    VirtioPCIClass *k = VIRTIO_PCI_CLASS(klass);
    PCIDeviceClass *pcidev_k = PCI_DEVICE_CLASS(klass);

    k->realize = virtio_rotary_pci_realize;
    pcidev_k->vendor_id = PCI_VENDOR_ID_REDHAT_QUMRANET;
    pcidev_k->device_id = PCI_DEVICE_ID_VIRTIO_MARU_ROTARY;
    pcidev_k->revision = VIRTIO_PCI_ABI_VERSION;
    pcidev_k->class_id = PCI_CLASS_OTHERS;
}

static void virtio_rotary_pci_instance_init(Object *obj)
{
    VirtIORotaryPCI *dev = VIRTIO_MARU_ROTARY_PCI(obj);
    virtio_instance_init_common(obj, &dev->vdev, sizeof(dev->vdev),
                                TYPE_VIRTIO_MARU_ROTARY);
}

static TypeInfo virtio_rotary_pci_info = {
    .name          = TYPE_VIRTIO_MARU_ROTARY_PCI,
    .parent        = TYPE_VIRTIO_PCI,
    .instance_size = sizeof(VirtIORotaryPCI),
    .instance_init = virtio_rotary_pci_instance_init,
    .class_init    = virtio_rotary_pci_class_init,
    .interfaces = (InterfaceInfo[]) {
        { INTERFACE_PCIE_DEVICE },
        { INTERFACE_CONVENTIONAL_PCI_DEVICE },
        { }
    },
};

static void maru_virtio_pci_register_types(void)
{
    type_register_static(&virtio_evdi_pci_info);
    type_register_static(&virtio_esm_pci_info);
    type_register_static(&virtio_hwkey_pci_info);
    type_register_static(&virtio_tablet_pci_info);
    type_register_static(&virtio_keyboard_pci_info);
    type_register_static(&virtio_touchscreen_pci_info);
    type_register_static(&virtio_sensor_pci_info);
    type_register_static(&virtio_nfc_pci_info);
    type_register_static(&virtio_jack_pci_info);
    type_register_static(&virtio_power_pci_info);
    type_register_static(&virtio_vmodem_pci_info);
    type_register_static(&virtio_rotary_pci_info);
}

type_init(maru_virtio_pci_register_types)

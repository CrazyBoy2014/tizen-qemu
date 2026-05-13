#include "qemu/osdep.h"
#include "hw/boards.h"
#include "hw/i386/pc.h"

#include "emulator_common.h"
#include "maru_pm.h"

/* maru specialized device init */
static void maru_device_init(void)
{
    // do nothing for now...
}

extern void maru_pc_init(MachineState *args);
static void maru_x86_board_init(MachineState *machine)
{
    maru_pc_init(machine);

    maru_device_init();
}

#define HAX_HW_COMPAT_2_6 \
    {\
        .driver   = "virtio-pci",\
        .property = "disable-modern",\
        .value    = "on",\
    },

static void maru_x86_machine_options(MachineClass *m)
{
    PCMachineClass *pcmc = PC_MACHINE_CLASS(m);
    pcmc->default_south_bridge = "PIIX3";
    pcmc->pci_root_uid = 0;
    pcmc->default_cpu_version = 1;

    m->family = "pc_piix";
    m->default_machine_opts = "firmware=bios-256k.bin";
    m->default_display = "std";
    m->default_nic = "e1000";
    machine_class_allow_dynamic_sysbus_dev(m, "ramfb");
    machine_class_allow_dynamic_sysbus_dev(m, "vmbus-bridge");
    m->desc = "Maru Board (x86)";
    m->alias = "maru-x86-machine";
    m->default_display = "std";
    m->no_parallel = 1;
    m->no_floppy = 1;
    m->no_cdrom = 1;
    m->no_sdcard = 1;
    m->default_boot_order = "c";
    compat_props_add(m->compat_props, hw_compat_5_0, hw_compat_5_0_len);
    compat_props_add(m->compat_props, pc_compat_5_0, pc_compat_5_0_len);
#ifdef CONFIG_HAX
    SET_MACHINE_COMPAT(m, HAX_HW_COMPAT_2_6);
#endif
}

DEFINE_PC_MACHINE(maru, "maru-x86-machine", maru_x86_board_init,
        maru_x86_machine_options);

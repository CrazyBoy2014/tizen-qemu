#ifndef MARU_PM_H_
#define MARU_PM_H_

#include "qemu/osdep.h"
#include "qemu/help-texts.h"
#include "hw/acpi/acpi.h"

void acpi_maru_pm_init(ACPIREGS *ar, acpi_update_sci_fn update_sci);

void resume(void);

#endif /* MARU_PM_H_ */

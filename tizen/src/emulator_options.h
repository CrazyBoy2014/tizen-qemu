#ifndef __EMULATOR_OPTIONS_H__
#define __EMULATOR_OPTIONS_H__

#include "emulator_common.h"

void set_variable(const char * const arg1, const char * const arg2, bool override);
const char *get_variable(const char * const name);
void reset_variables(void);
bool load_conf(const char * const conf);
bool assemble_emulator_args(int *qemu_argc, char **qemu_argv);

#endif /* __EMULATOR_OPTIONS_H__ */

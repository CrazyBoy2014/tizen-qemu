#ifndef TIZEN_XML_PARSER_H
#define TIZEN_XML_PARSER_H

#include "qemu/osdep.h"
#include "tizen/src/ui/controller.h"

// XML parser functions
TizenController* tizen_parse_controller_xml(const char *xml_path, const char *xml_dir);
void tizen_free_button_info(TizenButtonInfo *info);
void tizen_free_controller_info(TizenController *info);

#endif
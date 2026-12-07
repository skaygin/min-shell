// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINSHELL_SHELLCMD_EEPROM_H
#define MINSHELL_SHELLCMD_EEPROM_H
#include "../shell/ShellCommon.h"

SHELL_DECLARE_COMMAND_HANDLER(EEREAD, "Reads bytes from EEPROM. <addr> [<count>]");
SHELL_DECLARE_COMMAND_HANDLER(EEWRITE, "Writes bytes to EEPROM. <addr> <hexbytes>");

#endif //MINSHELL_SHELLCMD_EEPROM_H

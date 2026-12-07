// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINSHELL_SHELLCMD_PIN_H
#define MINSHELL_SHELLCMD_PIN_H
#include "../shell/ShellCommon.h"

SHELL_DECLARE_COMMAND_HANDLER(PIN, "Performs digital R/W operation or configures a pin. <pin> [LOW|HIGH|INPUT|OUTPUT|PULLUP]");
SHELL_DECLARE_COMMAND_HANDLER(APIN, "Performs R/W on analog pin. <pin> [<value>]");

#endif //MINSHELL_SHELLCMD_PIN_H

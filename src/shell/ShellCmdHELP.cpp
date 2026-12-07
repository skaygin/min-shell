// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#include "ShellCmdHELP.h"
#include "ShellController.h"

SHELL_IMPLEMENT_COMMAND_HANDLER(HELP, request, response)
{
    char *cmd;
    bool advanced = false;
    if (!request.readString(&cmd))
    {
        cmd = 0;
    }
    else
    {
        if (strcasecmp_P(cmd, PSTR("-A")) == 0)
        {
            advanced = true;
            if (!request.readString(&cmd))
            {
                cmd = 0;
            }
        }
    }
    return Shell.printHelp(response, advanced, cmd);
}

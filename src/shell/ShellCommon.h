/*
MIT License

Copyright (c) 2022 Serkan KAYGIN

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#ifndef MINSHELL_SHELL_COMMON_H
#define MINSHELL_SHELL_COMMON_H

#include <Arduino.h>
#include "ArgumentReader.h"

/**
 * @file ShellCommon.h
 * @brief Response codes and the macros that define commands and command tables.
 */

/** Returned by a command handler on success. Nothing is added to the answer. */
#define SHELL_OK 0

// These error codes should be sequential in ascending order, starting at 1.
// A handler that returns a negative number N is answered with `ERR:Custom-ErrorN`,
// e.g. `ERR:Custom-Error-3`.
// Note for Developer: a new code also needs its text and a higher SHELL_ERR_COUNT_
// in ShellController.h.
/** Answered with `ERR:Bad or missing argument`. */
const int8_t SHELL_ERR_BAD_ARGUMENT = 1;
/** Answered with `ERR:Operation timed out`. */
const int8_t SHELL_ERR_TIMEOUT = 2;
/** Answered with `ERR:Illegal state`. */
const int8_t SHELL_ERR_ILLEGAL_STATE = 3;
/** Answered with `ERR:I/O error`. */
const int8_t SHELL_ERR_IO = 4;
/** Answered with `ERR:Communication fault`. */
const int8_t SHELL_ERR_COMMUNICATION = 5;
/** Answered with `ERR:Illegal operation`. */
const int8_t SHELL_ERR_ILLEGAL_OPERATION = 6;

/**
 * @brief A command handler.
 *
 * Reads its arguments from the ArgumentReader, prints its result to the Print and
 * returns #SHELL_OK, one of the `SHELL_ERR_*` codes or a negative
 * number of its own. Written with #SHELL_COMMAND_HANDLER.
 */
typedef int8_t (*ShellCommandHandler)(ArgumentReader &, Print &);

/** One entry of a command table. Lives in flash; made with #SHELL_COMMAND. */
struct ShellCommand
{
    PGM_P command;               /**< command name, in flash */
    ShellCommandHandler handler; /**< the handler function */
    PGM_P helptext;              /**< help text, in flash: "Summary sentence. syntax" */
};

/**
 * @brief Declares a command whose handler is defined in another file.
 *
 * For a header file. Defines the name and help strings and declares the handler;
 * the handler body is written with #SHELL_IMPLEMENT_COMMAND_HANDLER in a .cpp file.
 * @param C       command name, a plain identifier (it is what the user types)
 * @param HELPSTR help text, "Summary sentence. syntax"
 */
#define SHELL_DECLARE_COMMAND_HANDLER(C, HELPSTR)  \
    const char shell_cmd_##C[] PROGMEM = #C;       \
    const char shell_help_##C[] PROGMEM = HELPSTR; \
    extern int8_t shell_handle_##C(ArgumentReader &, Print &)

// A handler need not use both parameters: they are marked unused so that
// -Wextra stays quiet about it. Compile-time only; generates no code.
#define SHELL_UNUSED_ __attribute__((unused))

// C must not be passed on to another macro here: a command name such as DEC or
// HEX is itself an Arduino macro and would be expanded.
/**
 * @brief Starts the handler body of a command declared with #SHELL_DECLARE_COMMAND_HANDLER.
 *
 * Follow it with the function body in braces.
 * @param C    command name
 * @param REQ  name for the ArgumentReader parameter
 * @param RESP name for the Print parameter
 */
#define SHELL_IMPLEMENT_COMMAND_HANDLER(C, REQ, RESP) \
    int8_t shell_handle_##C(ArgumentReader &REQ SHELL_UNUSED_, Print &RESP SHELL_UNUSED_)

/**
 * @brief Defines a command in one step: name, help text and handler.
 *
 * Follow it with the function body in braces:
 * @code
 * SHELL_COMMAND_HANDLER(VER, request, response, "Prints the version.")
 * {
 *     response.print(F("1.0"));
 *     return SHELL_OK;
 * }
 * @endcode
 * @param C       command name, a plain identifier (it is what the user types; not case sensitive)
 * @param REQ     name for the ArgumentReader parameter
 * @param RESP    name for the Print parameter
 * @param HELPSTR help text. The part up to the first full stop is the summary listed
 *                by HELP; the rest is the syntax shown by HELP followed by the command name.
 */
#define SHELL_COMMAND_HANDLER(C, REQ, RESP, HELPSTR) \
    const char shell_cmd_##C[] PROGMEM = #C;         \
    const char shell_help_##C[] PROGMEM = HELPSTR; \
    int8_t shell_handle_##C(ArgumentReader &REQ SHELL_UNUSED_, Print &RESP SHELL_UNUSED_)

/**
 * @brief Starts a command table, kept in flash.
 * @code
 * SHELL_COMMANDS(commands){
 *     SHELL_COMMAND(VER),
 *     SHELL_COMMAND(HELP),
 *     SHELL_COMMANDS_END};
 * @endcode
 * @param name name of the table, as passed to ShellController::begin
 */
#define SHELL_COMMANDS(name) \
    const ShellCommand name[] PROGMEM

/** One entry of a command table, for a command defined with #SHELL_COMMAND_HANDLER or #SHELL_DECLARE_COMMAND_HANDLER. */
#define SHELL_COMMAND(C) \
    (ShellCommand) { shell_cmd_##C, &shell_handle_##C, shell_help_##C }

// this is not to store sizeof array in memory
/** The last entry of every command table. */
#define SHELL_COMMANDS_END \
    (ShellCommand){0, 0, 0},
#endif //MINSHELL_SHELL_COMMON_H

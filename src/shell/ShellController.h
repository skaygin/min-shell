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
#ifndef MINSHELL_SHELL_CONTROLLER_H
#define MINSHELL_SHELL_CONTROLLER_H

#include <Arduino.h>
#include "ShellCommon.h"

/**
 * @file ShellController.h
 * @brief The shell itself (ShellController, global object Shell) and its build flags.
 *
 * The `SHELL_*` flags below are defaults. To change one, define it for the whole
 * build (e.g. `-D SHELL_MAX_COMMAND_LEN=40`); a `#define` in the sketch has no effect.
 */

/** Longest command line in characters, command name included. A longer line is answered with `ERR:Command too long`. Costs one byte of RAM per character. */
#if defined(SHELL_MAX_REQUEST_LEN)
#error "SHELL_MAX_REQUEST_LEN is now SHELL_MAX_COMMAND_LEN"
#endif
#if !defined(SHELL_MAX_COMMAND_LEN)
#define SHELL_MAX_COMMAND_LEN 80
#endif

/** Width of the command-name column in the HELP list. */
#if !defined(SHELL_HELP_NAME_WIDTH)
#define SHELL_HELP_NAME_WIDTH 9
#endif

/** Largest number of endpoints (streams). Costs one pointer of RAM each. */
#if !defined(SHELL_MAX_ENDPOINTS)
#define SHELL_MAX_ENDPOINTS 4
#endif

/** The character that deletes the last typed character. Default 8 (BS); 0 switches it off. */
#if !defined(SHELL_BACKSPACE_CHAR)
#define SHELL_BACKSPACE_CHAR 8
#endif

// Internal, not for sketches. Index of the text that answers a negative handler
// return value, and the number of entries in response_error_strings: a handler
// return value of SHELL_ERR_COUNT_ or above is answered with `ERR:Unknown error`.
/** @cond */
const int8_t SHELL_ERR_CUSTOM_PREFIX_ = 0;
#define SHELL_ERR_COUNT_ 7
/** @endcond */

const char PSTR_SHELL_ERR_CUSTOM_PREFIX[] PROGMEM = "Custom-Error";
const char PSTR_SHELL_ERR_BAD_ARGUMENT[] PROGMEM = "Bad or missing argument";
const char PSTR_SHELL_ERR_TIMEOUT[] PROGMEM = "Operation timed out";
const char PSTR_SHELL_ERR_ILLEGAL_STATE[] PROGMEM = "Illegal state";
const char PSTR_SHELL_ERR_IO[] PROGMEM = "I/O error";
const char PSTR_SHELL_ERR_COMMUNICATION[] PROGMEM = "Communication fault";
const char PSTR_SHELL_ERR_ILLEGAL_OPERATION[] PROGMEM = "Illegal operation";

// THIS ORDER IS IMPORTANT, MUST FOLLOW THE ORDER IN CORRESPONDING DEFINITIONS
const char *const response_error_strings[SHELL_ERR_COUNT_] PROGMEM =
    {
        PSTR_SHELL_ERR_CUSTOM_PREFIX,
        PSTR_SHELL_ERR_BAD_ARGUMENT,
        PSTR_SHELL_ERR_TIMEOUT,
        PSTR_SHELL_ERR_ILLEGAL_STATE,
        PSTR_SHELL_ERR_IO,
        PSTR_SHELL_ERR_COMMUNICATION,
        PSTR_SHELL_ERR_ILLEGAL_OPERATION,
};

/**
 * @brief The command shell. Use the global object ::Shell.
 *
 * Reads lines from its endpoints, finds the command in the command tables, calls
 * its handler and sends the answer back to the endpoint the line came from:
 * the handler's output, or `ERR:` and an error text, followed by CR LF and the prompt.
 *
 * @code
 * void setup()
 * {
 *     Serial.begin(9600);
 *     Shell.begin(commands, F(">"));
 *     Shell.addEndpoint(Serial);
 * }
 * void loop()
 * {
 *     Shell.tick();
 * }
 * @endcode
 *
 * Uses no heap. All endpoints share one line buffer and one set of command tables.
 *
 * What goes over the wire is fixed, so that a program, or a Stream of your own placed
 * between the port and the shell (see the Framing example), can rely on it:
 * - A received CR runs the line. LF is ignored.
 * - A received NUL (0) empties the line collected so far.
 * - Every answer ends with CR LF, followed by the prompt when there is one.
 * - After each answer the shell calls `flush()` on the endpoint the line came from.
 */
class ShellController : public Print
{
private:
    uint8_t print_mode_; // share this instance of ShellController as Print for RAM optimization
    const __FlashStringHelper *prompt_;
    ArgumentReader request_;
    Stream *endpoints_[SHELL_MAX_ENDPOINTS];
    Stream *requesting_endpoint_;
    PGM_P commands_P_;
    PGM_P advanced_commands_P_;
    byte request_buf_[SHELL_MAX_COMMAND_LEN + 1]; //+1 for null termination
    // Characters received for the current line, also those past the end of the buffer
    // (so that backspace works on a long line). It stops at its largest value, and a
    // line that got there stays too long.
#if SHELL_MAX_COMMAND_LEN < 255
    uint8_t request_len_;
#else
    uint16_t request_len_;
#endif
    static ShellCommand *findCommandStruct_P_(PGM_P command_start_P, char *cmd);
    static ShellCommandHandler getFunctionByCommandStruct_P_(ShellCommand *);
    static int8_t printHelp_(Print &out, PGM_P command_start_P, const char *cmd);
    void printError_(Print &out, int8_t errorcode);
    void beginResponse_(Print *out);
    void endResponse_(Print *out, int8_t error_code = SHELL_OK);

public:
    /** The shell that is running a command at this moment, or 0 outside a handler. */
    static ShellController *context();
    // There is no constructor, to save flash: the library is used through the global
    // Shell, whose static storage starts zeroed. Another instance must be global or
    // static too.
    /**
     * @brief Sets the command table and the prompt. Call it first, before any other method.
     * @param commands table made with #SHELL_COMMANDS
     * @param prompt   text printed after every answer, e.g. `F(">")`; 0 for none
     */
    void begin(const ShellCommand commands[], const __FlashStringHelper *prompt = 0);
    /** Replaces the command table, for example after a login. Applies to all endpoints. */
    void setCommands(const ShellCommand commands[]);
    /** Sets a second table, the advanced commands: searched after the command table and listed by `HELP -a`, not by `HELP`. 0 removes it. */
    void setAdvancedCommands(const ShellCommand advanced_commands[]);
    /**
     * @brief Adds a stream that commands are read from and answered to.
     *
     * A stream that is already added is not added twice. When #SHELL_MAX_ENDPOINTS
     * streams are in use the call does nothing.
     */
    void addEndpoint(Stream &stream);
    /** Removes a stream added with addEndpoint(). */
    void removeEndpoint(Stream &stream);
    /** The stream the running command came from. Valid only inside a handler called from tick(); 0 otherwise. */
    Stream *requestingEndpoint();
    /**
     * @brief Prints the help list, or the help of one command. Used by the HELP command.
     * @param out      where to print
     * @param advanced true for the advanced table, false for the command table
     * @param cmd      command name, or 0 for the list of all commands
     * @return #SHELL_OK, or the code for `ERR:Unknown command` when @p cmd is
     *         not in the table; a handler returns it unchanged
     */
    int8_t printHelp(Print &out, bool advanced, char *cmd = 0);

    /**
     * @brief Reads pending input from all endpoints and runs a command when a line is complete.
     *        Call it in `loop()`.
     * @param greedy true: read everything one endpoint has before going to the next;
     *               false: read at most one character per endpoint per call
     */
    void tick(bool greedy = true);
    /**
     * @brief Runs a command line and writes a complete answer (output or `ERR:` text,
     *        line end, prompt) to @p out.
     * @param command_line zero-terminated line; it is modified (arguments are cut in place)
     * @param out          where the answer goes
     */
    void exec(byte *command_line, Print &out);
    /** Same as exec(byte *, Print &) for a line in flash, e.g. `Shell.exec(F("VER"), Serial)`. At most #SHELL_MAX_COMMAND_LEN characters are used. */
    void exec(const __FlashStringHelper *command_line, Print &out);

    /**
     * @brief Reads pending input like tick() but does not run the command. Does not wait.
     * @param greedy see tick()
     * @return the complete line when one has arrived (it stays valid until the next call), otherwise 0
     */
    char *pollLine(bool greedy);
    /** Looks a command up by name, first in the command table, then in the advanced table. 0 when not found. */
    ShellCommand *findCommandDefinition(char *command);
    /** The handler of a command, or 0 when the command is not found. */
    ShellCommandHandler findCommandFunction(char *command);
    /** Used internally (the shell is its own Print for input and output). Not for sketches. */
    virtual size_t write(uint8_t c);
    // Internal, not for sketches: the part of exec() that finds and runs the handler.
    // Returns the handler's result (126 when the command is unknown) and prints no
    // error text, no line end and no prompt. Public only for the tests.
    /** @cond */
    int8_t call(byte *command_line, Print &response);
    /** @endcond */
};

/** The shell object used by sketches. */
extern ShellController Shell;

#endif //MINSHELL_SHELL_CONTROLLER_H

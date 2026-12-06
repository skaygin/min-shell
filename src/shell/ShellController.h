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
#include "ShellFraming.h"

/**
 * @file ShellController.h
 * @brief The shell itself (ShellController, global object Shell) and its build flags.
 *
 * The `SHELL_*` flags below are defaults. To change one, define it for the whole
 * build (e.g. `-D SHELL_MAX_REQUEST_LEN=40`); a `#define` in the sketch has no effect.
 */

/** Longest command line in characters, command name included. A longer line is answered with `ERR:Command too long`. Costs one byte of RAM per character. */
#if !defined(SHELL_MAX_REQUEST_LEN)
#define SHELL_MAX_REQUEST_LEN 80
#endif

/** Width of the command-name column in the HELP list. */
#if !defined(SHELL_HELP_ALIGN_MAX_COMMAND_LEN)
#define SHELL_HELP_ALIGN_MAX_COMMAND_LEN 9
#endif

/** Largest number of endpoints (streams). Costs one pointer of RAM each. */
#if !defined(SHELL_MAX_ENDPOINTS)
#define SHELL_MAX_ENDPOINTS 4
#endif

/** The character that deletes the last typed character. Default 8 (BS); 0 switches it off. */
#if !defined(SHELL_BACKSPACE_CHAR)
#define SHELL_BACKSPACE_CHAR 8
#endif

const char PSTR_SHELL_RESPONSE_ERR_CUSTOM_PREFIX[] PROGMEM = "Custom-Error";
const char PSTR_SHELL_RESPONSE_ERR_BAD_ARGUMENT[] PROGMEM = "Bad or missing argument";
const char PSTR_SHELL_RESPONSE_ERR_TIMEOUT[] PROGMEM = "Operation timed out";
const char PSTR_SHELL_RESPONSE_ILLEGAL_STATE[] PROGMEM = "Illegal state";
const char PSTR_SHELL_RESPONSE_ERR_IO_ERROR[] PROGMEM = "I/O error";
const char PSTR_SHELL_RESPONSE_ERR_COMMUNICATION_FAULT[] PROGMEM = "Communication fault";
const char PSTR_SHELL_RESPONSE_ERR_ILLEGAL_OPERATION[] PROGMEM = "Illegal operation";

// THIS ORDER IS IMPORTANT, MUST FOLLOW THE ORDER IN CORRESPONDING DEFINITIONS
const char *const response_error_strings[SHELL_RESPONSE_ERROR_COUNT] PROGMEM =
    {
        PSTR_SHELL_RESPONSE_ERR_CUSTOM_PREFIX,
        PSTR_SHELL_RESPONSE_ERR_BAD_ARGUMENT,
        PSTR_SHELL_RESPONSE_ERR_TIMEOUT,
        PSTR_SHELL_RESPONSE_ILLEGAL_STATE,
        PSTR_SHELL_RESPONSE_ERR_IO_ERROR,
        PSTR_SHELL_RESPONSE_ERR_COMMUNICATION_FAULT,
        PSTR_SHELL_RESPONSE_ERR_ILLEGAL_OPERATION,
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
 */
class ShellController : public Print
{
private:
    // Default framing: one command per line, optional prompt after each response
    class DefaultFraming : public ShellFraming
    {
    private:
        const __FlashStringHelper *prompt_;

    public:
        void begin(const __FlashStringHelper *prompt);
        virtual void endSend(Print *out);
        virtual int8_t receive(Print *in, char c);
    };

    uint8_t print_mode_; // share this instance of ShellController as Print for RAM optimization
    ShellFraming *framing_layer_;
    DefaultFraming default_cmd_framing_; // member object, not heap: the library uses no heap
    ShellFraming *pending_framing_;
    ArgumentReader request_;
    Stream *endpoints_[SHELL_MAX_ENDPOINTS];
    Stream *requesting_endpoint_;
    PGM_P user_command_start_P_;
    PGM_P admin_command_start_P_;
    byte request_buf_[SHELL_MAX_REQUEST_LEN + 1]; //+1 for null termination
    byte *request_buf_ptr_;
    static ShellCommandStruct *findCommandStruct_P_(PGM_P command_start_P, char *cmd);
    static CommandHandlerFunc getFunctionByCommandStruct_P_(ShellCommandStruct *);
    static int8_t printHelp_(Print &out, PGM_P command_start_P, const char *cmd);
    void printError_(Print &out, int8_t errorcode);
    void beginResponse_(Print *out);
    void endResponse_(Print *out, int8_t error_code = SHELL_RESPONSE_OK);

public:
    /** The shell that is running a command at this moment, or 0 outside a handler. */
    static ShellController *context();
    // The constructor does not set every member: the library is used through the global
    // Shell, whose static storage starts zeroed. Call begin() before any other method;
    // another instance must also call begin() first (saves flash, see CLAUDE.md).
    ShellController();
    /**
     * @brief Sets the command table and the prompt. Call it first, before any other method.
     * @param user_commands table made with #DECLARE_SHELL_COMMANDS
     * @param prompt        text printed after every answer, e.g. `F(">")`; 0 for none
     */
    void begin(const ShellCommandStruct user_commands[], const __FlashStringHelper *prompt = 0);
    /** Replaces the command table, for example after a login. Applies to all endpoints. */
    void setUserCommands(const ShellCommandStruct user_commands[]);
    /** Sets a second table, searched after the user table and listed by `HELP -a`. 0 removes it. */
    void setAdminCommands(const ShellCommandStruct admin_commands[]);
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
    Stream *getRequestingEndpoint();
    /**
     * @brief Prints the help list, or the help of one command. Used by the HELP command.
     * @param out   where to print
     * @param admin true for the admin table, false for the user table
     * @param cmd   command name, or 0 for the list of all commands
     * @return #SHELL_RESPONSE_OK, or the code for `ERR:Unknown command` when @p cmd is
     *         not in the table; a handler returns it unchanged
     */
    int8_t printHelp(Print &out, bool admin, char *cmd = 0);

    /**
     * @brief Reads pending input from all endpoints and runs a command when a line is complete.
     *        Call it in `loop()`.
     * @param greedy true: read everything one endpoint has before going to the next;
     *               false: read at most one character per endpoint per call
     */
    void tick(bool greedy = true);
    /**
     * @brief Runs a command line and returns the handler's result. Prints no error text,
     *        no line end and no prompt.
     * @param command_line zero-terminated line; it is modified (arguments are cut in place)
     * @param response     where the handler's output goes
     * @return #SHELL_RESPONSE_OK or an error code; 126 when the command is unknown
     */
    int8_t call(byte *command_line, Print &response);
    /**
     * @brief Runs a command line and writes a complete answer (output or `ERR:` text,
     *        line end, prompt) to @p out.
     * @param command_line zero-terminated line; it is modified
     * @param out          where the answer goes
     */
    void exec(byte *command_line, Print &out);
    /** Same as exec(byte *, Print &) for a line in flash, e.g. `Shell.exec(F("VER"), Serial)`. At most #SHELL_MAX_REQUEST_LEN characters are used. */
    void exec(const __FlashStringHelper *command_line, Print &out);

    /**
     * @brief Reads pending input like tick() but does not run the command.
     * @return the complete line when one has arrived (it stays valid until the next call), otherwise 0
     */
    char *available(bool greedy);
    /** Looks a command up by name, first in the user table, then in the admin table. 0 when not found. */
    ShellCommandStruct *findCommandDefinition(char *command);
    /** The handler of a command, or 0 when the command is not found. */
    CommandHandlerFunc findCommandFunction(char *command);
    /**
     * @brief Replaces the line framing for all endpoints. Takes effect after the answer
     *        to the running command. 0 restores the default (a line ends with CR).
     */
    void setFraming(ShellFraming *framing);
    /** Used internally (the shell is its own Print for input and output). Not for sketches. */
    virtual size_t write(uint8_t c);
};

/** The shell object used by sketches. */
extern ShellController Shell;

#endif //MINSHELL_SHELL_CONTROLLER_H

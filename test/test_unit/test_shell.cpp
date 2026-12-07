// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Tests of the shell as a sketch uses it: endpoints, command tables, HELP, the
// argument readers at their limits and the built-in commands. They use tables
// of their own and run after the tests in test_main.cpp.
#include <Arduino.h>
#include <EEPROM.h>
#include <unity.h>
#include <MinShell.h>
#include <MinShellCommands.h>
#include "../TesterPrint.h"
#include "../TesterStream.h"

extern TesterPrint testout;
extern TesterStream tester;

static TesterStream ep[5];
static ArgumentReader reader;

#define ERR_BAD_ARGUMENT "ERR_01:Bad or missing argument\r\n~"
#define ERR_UNKNOWN_COMMAND "ERR_08:Unknown command\r\n~"

// Prints which of the test endpoints sent the command, '-' when none did.
SHELL_COMMAND_HANDLER(WHO, request, response, "Prints the endpoint.")
{
    Stream *sender = Shell.requestingEndpoint();
    char name = '-';
    for (uint8_t i = 0; i < 5; i++)
        if (sender == &ep[i])
            name = '0' + i;
    response.write(name);
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(NODOT, request, response, "No dot here")
{
    response.write('N');
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(ECHO, request, response, "Prints the text. <text>")
{
    char *text;
    if (request.readToEnd(&text) == 0)
        return SHELL_ERR_BAD_ARGUMENT;
    response.print(text);
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(SVC, request, response, "Service command.")
{
    response.write('S');
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(OTHER, request, response, "In the second table only.")
{
    response.write('O');
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(NINECHARS, request, response, "As long as the name column.")
{
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(ELEVENCHARS, request, response, "Longer than the name column.")
{
    return SHELL_OK;
}

SHELL_COMMANDS(shell_commands){
    SHELL_COMMAND(WHO),
    SHELL_COMMAND(NODOT),
    SHELL_COMMAND(ECHO),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

SHELL_COMMANDS(other_commands){
    SHELL_COMMAND(OTHER),
    SHELL_COMMANDS_END};

SHELL_COMMANDS(wide_commands){
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(NINECHARS),
    SHELL_COMMAND(ELEVENCHARS),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

// The name NODOT with the handler of OTHER: the same command name in a second table.
SHELL_COMMANDS(shadow_commands){
    (ShellCommand){shell_cmd_NODOT, &shell_handle_OTHER, shell_help_NODOT},
    SHELL_COMMANDS_END};

SHELL_COMMANDS(service_commands){
    SHELL_COMMAND(SVC),
    SHELL_COMMANDS_END};

SHELL_COMMANDS(builtin_commands){
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(APIN),
    SHELL_COMMAND(EEREAD),
    SHELL_COMMAND(EEWRITE),
    SHELL_COMMANDS_END};

// Runs a line and returns the complete answer.
static char *run(const char *line)
{
    char buf[SHELL_MAX_COMMAND_LEN + 1];
    strncpy(buf, line, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    Shell.exec(buf, testout);
    return testout.getPrinted();
}

// Every test starts from the same shell: its own table, no advanced table, no endpoint.
static void freshShell(const ShellCommand commands[])
{
    Shell.begin(commands, F("~"));
    Shell.setAdvancedCommands(0);
    Shell.removeEndpoint(tester);
    for (uint8_t i = 0; i < 5; i++)
    {
        Shell.removeEndpoint(ep[i]);
        while (ep[i].read() >= 0) // input a test left unread
            ;
        ep[i].reset_response();
    }
    testout.clear();
}

void test_two_endpoints(void)
{
    freshShell(shell_commands);
    Shell.addEndpoint(ep[0]);
    Shell.addEndpoint(ep[1]);
    // the answer goes to the endpoint that sent the line, and only there
    ep[0].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("0\r\n~", ep[0].response());
    TEST_ASSERT_EQUAL_STRING("", ep[1].response());
    ep[1].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("1\r\n~", ep[1].response());
    TEST_ASSERT_EQUAL_STRING("", ep[0].response());
    // between commands nobody is the sender
    TEST_ASSERT_NULL(Shell.requestingEndpoint());
    // a line run by the sketch has no sender either
    TEST_ASSERT_EQUAL_STRING("-\r\n~", run("WHO"));
    TEST_ASSERT_NULL(Shell.requestingEndpoint());
    // the endpoints share one line buffer: a line begun on one port and ended on
    // another is one line, answered to the port that ended it (documented)
    ep[0].input(F("WH"));
    ep[1].execute(F("O\r"));
    TEST_ASSERT_EQUAL_STRING("1\r\n~", ep[1].response());
    TEST_ASSERT_EQUAL_STRING("", ep[0].response());
}

void test_endpoint_list(void)
{
    freshShell(shell_commands);
    Shell.addEndpoint(ep[0]);
    Shell.addEndpoint(ep[0]); // not added twice: the four places below must still fit
    Shell.addEndpoint(ep[1]);
    Shell.addEndpoint(ep[2]);
    Shell.addEndpoint(ep[3]);
    Shell.addEndpoint(ep[4]); // the fifth is ignored
    ep[3].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("3\r\n~", ep[3].response());
    ep[4].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("", ep[4].response());
    TEST_ASSERT_TRUE(ep[4].available()); // its line was not read
    // a removed endpoint is no longer read; the ones after it still are
    Shell.removeEndpoint(ep[1]);
    ep[1].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("", ep[1].response());
    ep[2].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("2\r\n~", ep[2].response());
    ep[3].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("3\r\n~", ep[3].response());
    // and its place is free again: the line that waited in ep[4] runs now
    Shell.addEndpoint(ep[4]);
    ep[4].reset_response();
    Shell.tick();
    TEST_ASSERT_EQUAL_STRING("4\r\n~", ep[4].response());
    // removing an endpoint that is not in the list does nothing
    Shell.removeEndpoint(ep[1]);
    ep[0].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("0\r\n~", ep[0].response());
}

void test_prompt_and_flush(void)
{
    freshShell(shell_commands);
    Shell.addEndpoint(ep[0]);
    uint8_t flushes = ep[0].flushcount;
    // one flush per answer, also for an error and for an empty line
    ep[0].execute(F("NOSUCH\r"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, ep[0].response());
    TEST_ASSERT_EQUAL_UINT8(flushes + 1, ep[0].flushcount);
    ep[0].execute(F("\r"));
    TEST_ASSERT_EQUAL_STRING("\r\n~", ep[0].response());
    TEST_ASSERT_EQUAL_UINT8(flushes + 2, ep[0].flushcount);
    // nothing is flushed while a line is still being typed, or for a line run by the sketch
    ep[0].execute(F("WH"));
    run("WHO");
    TEST_ASSERT_EQUAL_UINT8(flushes + 2, ep[0].flushcount);
    // exec dropped the half line (documented): the rest alone is not a command
    ep[0].execute(F("O\r"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, ep[0].response());
    // without a prompt the answer ends with the line end
    Shell.begin(shell_commands);
    TEST_ASSERT_EQUAL_STRING("N\r\n", run("NODOT"));
    TEST_ASSERT_EQUAL_STRING("ERR_08:Unknown command\r\n", run("NOSUCH"));
    ep[0].execute(F("WHO\r"));
    TEST_ASSERT_EQUAL_STRING("0\r\n", ep[0].response());
}

void test_command_lookup(void)
{
    freshShell(shell_commands);
    // the name is not case sensitive; spaces before and after it do not matter
    TEST_ASSERT_EQUAL_STRING("N\r\n~", run("nodot"));
    TEST_ASSERT_EQUAL_STRING("N\r\n~", run("NoDot   "));
    TEST_ASSERT_EQUAL_STRING("N\r\n~", run("   nodot"));
    TEST_ASSERT_EQUAL_STRING("x y\r\n~", run("  echo  x y"));
    // an empty line, or one of spaces only, is answered with the prompt alone: from the
    // sketch as from a port
    TEST_ASSERT_EQUAL_STRING("\r\n~", run(""));
    TEST_ASSERT_EQUAL_STRING("\r\n~", run("   "));
    Shell.addEndpoint(ep[0]);
    ep[0].execute(F("\r"));
    TEST_ASSERT_EQUAL_STRING("\r\n~", ep[0].response());
    ep[0].execute(F("   \r"));
    TEST_ASSERT_EQUAL_STRING("\r\n~", ep[0].response());
    ep[0].execute(F("  NODOT\r"));
    TEST_ASSERT_EQUAL_STRING("N\r\n~", ep[0].response());
    // a name that only begins like a command, or goes on after one, is not that command
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("NODO"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("NODOTS"));
    // the arguments reach the handler as typed
    TEST_ASSERT_EQUAL_STRING("a  B c\r\n~", run("echo   a  B c"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("ECHO"));
    // a line in flash
    Shell.exec(F("ECHO flash"), testout);
    TEST_ASSERT_EQUAL_STRING("flash\r\n~", testout.getPrinted());
}

void test_table_switch(void)
{
    freshShell(shell_commands);
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("OTHER"));
    // a new table replaces the old one
    Shell.setCommands(other_commands);
    TEST_ASSERT_EQUAL_STRING("O\r\n~", run("OTHER"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("NODOT"));
    Shell.setCommands(shell_commands);
    TEST_ASSERT_EQUAL_STRING("N\r\n~", run("NODOT"));
    // the advanced table is searched after the first one
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("SVC"));
    Shell.setAdvancedCommands(service_commands);
    TEST_ASSERT_EQUAL_STRING("S\r\n~", run("SVC"));
    TEST_ASSERT_EQUAL_STRING("N\r\n~", run("NODOT"));
    // the same command in both tables: the first table wins
    Shell.setAdvancedCommands(shadow_commands);
    TEST_ASSERT_EQUAL_STRING("N\r\n~", run("NODOT"));
    Shell.setCommands(shadow_commands);
    Shell.setAdvancedCommands(shell_commands);
    TEST_ASSERT_EQUAL_STRING("O\r\n~", run("NODOT"));
    // 0 removes the advanced table
    Shell.setAdvancedCommands(0);
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("WHO"));
}

void test_help(void)
{
    freshShell(shell_commands);
#define HELP_FOOTER "\r\nFor more information on commands use HELP <cmd>.\r\n\r\n~"
    // the list: name, padded to the name column, and the summary up to the first dot
    TEST_ASSERT_EQUAL_STRING(
        "WHO       Prints the endpoint.\r\n"
        "NODOT     No dot here\r\n"
        "ECHO      Prints the text.\r\n"
        "HELP      Provides Help information for commands.\r\n" HELP_FOOTER,
        run("HELP"));
    // one command: the summary, then the name with the syntax
    TEST_ASSERT_EQUAL_STRING("Prints the text.\r\nECHO <text>\r\n~", run("HELP ECHO"));
    TEST_ASSERT_EQUAL_STRING("Prints the text.\r\nECHO <text>\r\n~", run("help echo"));
    TEST_ASSERT_EQUAL_STRING("Prints the endpoint.\r\nWHO\r\n~", run("HELP WHO"));
    TEST_ASSERT_EQUAL_STRING("Provides Help information for commands.\r\nHELP [-a] [<cmd>]\r\n~", run("HELP HELP"));
    // a help text without a dot is all summary
    TEST_ASSERT_EQUAL_STRING("No dot here\r\nNODOT\r\n~", run("HELP NODOT"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("HELP NOSUCH"));
    // without an advanced table HELP -a lists nothing
    TEST_ASSERT_EQUAL_STRING(HELP_FOOTER, run("HELP -a"));
    // the advanced table is listed by HELP -a only
    Shell.setAdvancedCommands(service_commands);
    TEST_ASSERT_EQUAL_STRING("SVC       Service command.\r\n" HELP_FOOTER, run("HELP -a"));
    TEST_ASSERT_EQUAL_STRING("SVC       Service command.\r\n" HELP_FOOTER, run("help -A"));
    TEST_ASSERT_EQUAL_STRING("Service command.\r\nSVC\r\n~", run("HELP -a svc"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("HELP SVC"));
    TEST_ASSERT_EQUAL_STRING(ERR_UNKNOWN_COMMAND, run("HELP -a WHO"));
    // a name as long as the name column, and a longer one, still get one space
    Shell.setCommands(wide_commands);
    TEST_ASSERT_EQUAL_STRING(
        "PIN       Performs digital R/W operation or configures a pin.\r\n"
        "NINECHARS As long as the name column.\r\n"
        "ELEVENCHARS Longer than the name column.\r\n"
        "HELP      Provides Help information for commands.\r\n" HELP_FOOTER,
        run("HELP"));
}

// One line of arguments for a reader test. The reader changes the line.
static char args[120];
static void arguments(const char *line)
{
    strncpy(args, line, sizeof(args) - 1);
    reader.begin(args);
}

void test_read_int_8(void)
{
    uint8_t u = 77;
    arguments("0 255 256 -1 0xFF 0x100 +7 1.0 12a x");
    TEST_ASSERT_EQUAL_INT8(1, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT8(0, u);
    TEST_ASSERT_EQUAL_INT8(3, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT8(255, u);
    TEST_ASSERT_EQUAL_INT8(-3, reader.readInt(&u)); // one too high
    TEST_ASSERT_EQUAL_INT8(-2, reader.readInt(&u)); // one too low
    TEST_ASSERT_EQUAL_UINT8(255, u);                // a bad argument leaves the variable alone
    TEST_ASSERT_EQUAL_INT8(4, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT8(255, u);
    TEST_ASSERT_EQUAL_INT8(-5, reader.readInt(&u));
    TEST_ASSERT_EQUAL_INT8(2, reader.readInt(&u)); // a plus sign is accepted
    TEST_ASSERT_EQUAL_UINT8(7, u);
    TEST_ASSERT_EQUAL_INT8(-3, reader.readInt(&u)); // no decimal point in an integer
    TEST_ASSERT_EQUAL_INT8(-3, reader.readInt(&u));
    TEST_ASSERT_EQUAL_INT8(-1, reader.readInt(&u));
    TEST_ASSERT_EQUAL_INT8(0, reader.readInt(&u)); // nothing left
    TEST_ASSERT_EQUAL_UINT8(7, u);

    int8_t s = 77;
    arguments("-128 127 -129 128 -0x80 0x7F 0x80");
    TEST_ASSERT_EQUAL_INT8(4, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(-128, s);
    TEST_ASSERT_EQUAL_INT8(3, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(127, s);
    TEST_ASSERT_EQUAL_INT8(-4, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(-3, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(127, s);
    TEST_ASSERT_EQUAL_INT8(5, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(-128, s);
    TEST_ASSERT_EQUAL_INT8(4, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(127, s);
    TEST_ASSERT_EQUAL_INT8(-4, reader.readInt(&s)); // hex is a value, not a bit pattern: 128 is too high
}

void test_read_int_16(void)
{
    // the variables on both sides must stay as they are: a reader writes two bytes
    struct
    {
        uint16_t before, value, after;
    } u = {0xAAAA, 77, 0x5555};
    arguments("0 65535 65536 -1 0xFFFF 0x10000");
    TEST_ASSERT_EQUAL_INT8(1, reader.readInt(&u.value));
    TEST_ASSERT_EQUAL_UINT16(0, u.value);
    TEST_ASSERT_EQUAL_INT8(5, reader.readInt(&u.value));
    TEST_ASSERT_EQUAL_UINT16(65535, u.value);
    TEST_ASSERT_EQUAL_INT8(-5, reader.readInt(&u.value));
    TEST_ASSERT_EQUAL_INT8(-2, reader.readInt(&u.value));
    TEST_ASSERT_EQUAL_UINT16(65535, u.value);
    TEST_ASSERT_EQUAL_INT8(6, reader.readInt(&u.value));
    TEST_ASSERT_EQUAL_UINT16(65535, u.value);
    TEST_ASSERT_EQUAL_INT8(-7, reader.readInt(&u.value));
    TEST_ASSERT_EQUAL_HEX16(0xAAAA, u.before);
    TEST_ASSERT_EQUAL_HEX16(0x5555, u.after);

    int16_t s = 77;
    arguments("-32768 32767 -32769 32768");
    TEST_ASSERT_EQUAL_INT8(6, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT16(-32768, s);
    TEST_ASSERT_EQUAL_INT8(5, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT16(32767, s);
    TEST_ASSERT_EQUAL_INT8(-6, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(-5, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT16(32767, s);
}

void test_read_int_32(void)
{
    uint32_t u = 77;
    arguments("0 4294967295 4294967296 -1 0xFFFFFFFF 0x100000000 99999999999");
    TEST_ASSERT_EQUAL_INT8(1, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT32(0, u);
    TEST_ASSERT_EQUAL_INT8(10, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT32(4294967295UL, u);
    TEST_ASSERT_EQUAL_INT8(-10, reader.readInt(&u));
    TEST_ASSERT_EQUAL_INT8(-2, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT32(4294967295UL, u);
    TEST_ASSERT_EQUAL_INT8(10, reader.readInt(&u));
    TEST_ASSERT_EQUAL_UINT32(4294967295UL, u);
    TEST_ASSERT_EQUAL_INT8(-11, reader.readInt(&u));
    TEST_ASSERT_EQUAL_INT8(-11, reader.readInt(&u));

    int32_t s = 77;
    arguments("-2147483648 2147483647 -2147483649 2147483648 -0x80000000 0x80000000");
    TEST_ASSERT_EQUAL_INT8(11, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT32(-2147483647 - 1, s);
    TEST_ASSERT_EQUAL_INT8(10, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT32(2147483647, s);
    TEST_ASSERT_EQUAL_INT8(-11, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT8(-10, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT32(2147483647, s);
    TEST_ASSERT_EQUAL_INT8(11, reader.readInt(&s));
    TEST_ASSERT_EQUAL_INT32(-2147483647 - 1, s);
    TEST_ASSERT_EQUAL_INT8(-10, reader.readInt(&s));
}

void test_read_int_range(void)
{
    // a range of the sketch's own: both ends belong to it
    int16_t v = 77;
    arguments("1 12 0 13 -5 5 6 -6");
    TEST_ASSERT_EQUAL_INT8(1, reader.readInt(&v, 1, 12));
    TEST_ASSERT_EQUAL_INT16(1, v);
    TEST_ASSERT_EQUAL_INT8(2, reader.readInt(&v, 1, 12));
    TEST_ASSERT_EQUAL_INT16(12, v);
    TEST_ASSERT_EQUAL_INT8(-1, reader.readInt(&v, 1, 12));
    TEST_ASSERT_EQUAL_INT8(-2, reader.readInt(&v, 1, 12));
    TEST_ASSERT_EQUAL_INT16(12, v);
    TEST_ASSERT_EQUAL_INT8(2, reader.readInt(&v, -5, 5));
    TEST_ASSERT_EQUAL_INT16(-5, v);
    TEST_ASSERT_EQUAL_INT8(1, reader.readInt(&v, -5, 5));
    TEST_ASSERT_EQUAL_INT16(5, v);
    TEST_ASSERT_EQUAL_INT8(-1, reader.readInt(&v, -5, 5));
    TEST_ASSERT_EQUAL_INT8(-2, reader.readInt(&v, -5, 5));
    TEST_ASSERT_EQUAL_INT16(5, v);
    // an optional argument: nothing left gives 0 and the variable keeps its default
    TEST_ASSERT_EQUAL_INT8(0, reader.readInt(&v, -5, 5));
    TEST_ASSERT_EQUAL_INT16(5, v);

    uint32_t h = 77;
    arguments("10 FF 100 f");
    TEST_ASSERT_EQUAL_INT8(2, reader.readHex(&h, 0x10, 0xFF));
    TEST_ASSERT_EQUAL_HEX32(0x10, h);
    TEST_ASSERT_EQUAL_INT8(2, reader.readHex(&h, 0x10, 0xFF));
    TEST_ASSERT_EQUAL_HEX32(0xFF, h);
    TEST_ASSERT_EQUAL_INT8(-3, reader.readHex(&h, 0x10, 0xFF));
    TEST_ASSERT_EQUAL_INT8(-1, reader.readHex(&h, 0x10, 0xFF));
    TEST_ASSERT_EQUAL_HEX32(0xFF, h);
}

void test_read_enum(void)
{
    PGM_P words = PSTR("OFF|ON|ONCE");
    uint8_t v = 77;
    arguments("off On ONCE O ONC ONCEX | x");
    TEST_ASSERT_EQUAL_INT8(3, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_UINT8(0, v);
    TEST_ASSERT_EQUAL_INT8(2, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_UINT8(1, v);
    TEST_ASSERT_EQUAL_INT8(4, reader.readEnum(&v, words)); // the last word, which begins like another
    TEST_ASSERT_EQUAL_UINT8(2, v);
    // only whole words count: no abbreviations, nothing appended
    TEST_ASSERT_EQUAL_INT8(-1, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_INT8(-3, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_INT8(-5, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_INT8(-1, reader.readEnum(&v, words)); // the delimiter is not a word
    TEST_ASSERT_EQUAL_INT8(-1, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_UINT8(2, v);
    TEST_ASSERT_EQUAL_INT8(0, reader.readEnum(&v, words));
    TEST_ASSERT_EQUAL_UINT8(2, v);

    // a delimiter of the sketch's own; '|' is then part of a word
    PGM_P listed = PSTR("A|B,C");
    arguments("c a|b A");
    TEST_ASSERT_EQUAL_INT8(1, reader.readEnum(&v, listed, ','));
    TEST_ASSERT_EQUAL_UINT8(1, v);
    TEST_ASSERT_EQUAL_INT8(3, reader.readEnum(&v, listed, ','));
    TEST_ASSERT_EQUAL_UINT8(0, v);
    TEST_ASSERT_EQUAL_INT8(-1, reader.readEnum(&v, listed, ','));
    shellPrintEnum(testout, 0, listed, ',');
    TEST_ASSERT_EQUAL_STRING("A|B", testout.getPrinted());
    shellPrintEnum(testout, 1, listed, ',');
    TEST_ASSERT_EQUAL_STRING("C", testout.getPrinted());
}

void test_read_strings(void)
{
    char *s;
    arguments("  one   Two,three  rest of  the line ");
    // spaces before the first word belong to it: the shell strips them, a reader does not
    TEST_ASSERT_EQUAL_STRING("  one   Two,three  rest of  the line ", reader.peek());
    TEST_ASSERT_EQUAL_INT(0, reader.readString(&s));
    TEST_ASSERT_EQUAL_STRING("", s);
    TEST_ASSERT_EQUAL_INT(3, reader.readString(&s));
    TEST_ASSERT_EQUAL_STRING("one", s);
    // several spaces count as one; peek shows what is left and reads nothing
    TEST_ASSERT_EQUAL_STRING("Two,three  rest of  the line ", reader.peek());
    TEST_ASSERT_EQUAL_STRING("Two,three  rest of  the line ", reader.peek());
    // a separator of the sketch's own
    TEST_ASSERT_EQUAL_INT(3, reader.readString(&s, true, ','));
    TEST_ASSERT_EQUAL_STRING("TWO", s);
    TEST_ASSERT_EQUAL_INT(5, reader.readString(&s, false));
    TEST_ASSERT_EQUAL_STRING("three", s);
    // the rest of the line keeps its spaces, also the ones at the end
    TEST_ASSERT_EQUAL_INT(18, reader.readToEnd(&s));
    TEST_ASSERT_EQUAL_STRING("rest of  the line ", s);
    // nothing left: length 0 and an empty string, not a null pointer
    s = 0;
    TEST_ASSERT_EQUAL_INT(0, reader.readString(&s));
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_EQUAL_STRING("", s);
    s = 0;
    TEST_ASSERT_EQUAL_INT(0, reader.readToEnd(&s));
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_EQUAL_STRING("", reader.peek());
}

static void assertPinCall(char function, uint8_t pin, int value)
{
    TEST_ASSERT_EQUAL_CHAR(function, nativeLastPinCall.function);
    TEST_ASSERT_EQUAL_UINT8(pin, nativeLastPinCall.pin);
    TEST_ASSERT_EQUAL_INT(value, nativeLastPinCall.value);
    nativeLastPinCall = {0, 0, 0};
}

void test_pin_commands(void)
{
    freshShell(builtin_commands);
    nativeLastPinCall = {0, 0, 0};
    // each word reaches the board as the right call
    TEST_ASSERT_EQUAL_STRING("13 OUTPUT\r\n~", run("PIN 13 OUTPUT"));
    assertPinCall('M', 13, OUTPUT);
    TEST_ASSERT_EQUAL_STRING("2 INPUT\r\n~", run("pin 2 input"));
    assertPinCall('M', 2, INPUT);
    TEST_ASSERT_EQUAL_STRING("2 PULLUP\r\n~", run("PIN 2 PULLUP"));
    assertPinCall('M', 2, INPUT_PULLUP);
    TEST_ASSERT_EQUAL_STRING("13 HIGH\r\n~", run("PIN 13 HIGH"));
    assertPinCall('W', 13, HIGH);
    TEST_ASSERT_EQUAL_STRING("13 LOW\r\n~", run("PIN 13 LOW"));
    assertPinCall('W', 13, LOW);
    // without a word the pin is read
    nativePinReadValue = 1;
    TEST_ASSERT_EQUAL_STRING("7 HIGH\r\n~", run("PIN 7"));
    assertPinCall('R', 7, 1);
    nativePinReadValue = 0;
    TEST_ASSERT_EQUAL_STRING("0 LOW\r\n~", run("PIN 0"));
    assertPinCall('R', 0, 0);
    // a bad word or no pin: an error, and the board is not touched
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("PIN 13 ON"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("PIN"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("PIN HIGH"));
    assertPinCall(0, 0, 0);

    // APIN: with a value analogWrite, without one analogRead
    TEST_ASSERT_EQUAL_STRING("9 128\r\n~", run("APIN 9 128"));
    assertPinCall('P', 9, 128);
    TEST_ASSERT_EQUAL_STRING("9 0\r\n~", run("APIN 9 0"));
    assertPinCall('P', 9, 0);
    nativePinReadValue = 1023;
    TEST_ASSERT_EQUAL_STRING("3 1023\r\n~", run("APIN 3"));
    assertPinCall('A', 3, 1023);
    nativePinReadValue = 0;
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("APIN 9 x"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("APIN"));
    assertPinCall(0, 0, 0);
}

void test_eeprom_commands(void)
{
    freshShell(builtin_commands);
    for (int i = 0; i < 1024; i++)
        EEPROM.write(i, 0xEE);
    // bytes are written from the address on; upper and lower case digits
    TEST_ASSERT_EQUAL_STRING("\r\n~", run("EEWRITE 16 00ff1A"));
    TEST_ASSERT_EQUAL_UINT8(0xEE, EEPROM.read(15));
    TEST_ASSERT_EQUAL_UINT8(0x00, EEPROM.read(16));
    TEST_ASSERT_EQUAL_UINT8(0xFF, EEPROM.read(17));
    TEST_ASSERT_EQUAL_UINT8(0x1A, EEPROM.read(18));
    TEST_ASSERT_EQUAL_UINT8(0xEE, EEPROM.read(19));
    // read back: two digits per byte, upper case
    TEST_ASSERT_EQUAL_STRING("00FF1A\r\n~", run("EEREAD 16 3"));
    TEST_ASSERT_EQUAL_STRING("EE00\r\n~", run("EEREAD 15 2"));
    EEPROM.write(40, 0x0F);
    TEST_ASSERT_EQUAL_STRING("0F\r\n~", run("EEREAD 40 1"));
    // several strings in one command follow each other
    TEST_ASSERT_EQUAL_STRING("\r\n~", run("EEWRITE 0x20 0102  0304 05"));
    TEST_ASSERT_EQUAL_STRING("0102030405EE\r\n~", run("EEREAD 32 6"));
    // nothing is written when any part is bad
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE 64 0102 030"));  // odd number of digits
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE 64 0102 03G4")); // not a hex digit
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE 64"));           // no data
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE -1 00"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE 1024 00"));
    TEST_ASSERT_EQUAL_STRING("EEEE\r\n~", run("EEREAD 64 2"));
    // the end of the EEPROM: the last byte can be written, one more cannot
    TEST_ASSERT_EQUAL_STRING("\r\n~", run("EEWRITE 1022 A1B2"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEWRITE 1022 C1C2C3"));
    TEST_ASSERT_EQUAL_UINT8(0xA1, EEPROM.read(1022));
    TEST_ASSERT_EQUAL_UINT8(0xB2, EEPROM.read(1023));
    // reading stops at the end
    TEST_ASSERT_EQUAL_STRING("A1B2\r\n~", run("EEREAD 1022 10"));
    TEST_ASSERT_EQUAL_STRING("B2\r\n~", run("EEREAD 1023"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEREAD 1024"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEREAD -1"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEREAD 0 0"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEREAD 0 -1"));
    TEST_ASSERT_EQUAL_STRING(ERR_BAD_ARGUMENT, run("EEREAD"));
    // without a count 256 bytes are read: 512 digits
    char *all = run("EEREAD 512");
    TEST_ASSERT_EQUAL_INT(512 + 3, (int)strlen(all));
}

void run_shell_tests(void)
{
    RUN_TEST(test_two_endpoints);
    RUN_TEST(test_endpoint_list);
    RUN_TEST(test_prompt_and_flush);
    RUN_TEST(test_command_lookup);
    RUN_TEST(test_table_switch);
    RUN_TEST(test_help);
    RUN_TEST(test_read_int_8);
    RUN_TEST(test_read_int_16);
    RUN_TEST(test_read_int_32);
    RUN_TEST(test_read_int_range);
    RUN_TEST(test_read_enum);
    RUN_TEST(test_read_strings);
    RUN_TEST(test_pin_commands);
    RUN_TEST(test_eeprom_commands);
}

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
#include <Arduino.h>
#include <unity.h>
#include <MinShell.h>
#include "../TesterPrint.h"
#include "../TesterStream.h"
#include <shell/Int32Parser.h>

ArgumentReader arg;
TesterPrint testout;
TesterStream tester;

#define handler(C, HSTR) SHELL_COMMAND_HANDLER(C, request, response, HSTR)

handler(VER, "Displays firmware version.")
{
    response.write('K');
    return 0;
}

handler(BAD, "Returns a code that is not an error code.")
{
    return 50;
}

SHELL_COMMANDS(user_commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(BAD),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setUp(void)
{
    testout.clear();
}

void tearDown(void)
{
    // clean stuff up here
}

void test_uint_conversion(void)
{
    uint32_t val = 999;
    TEST_ASSERT_FALSE(parseFixedPoint32("", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32(" ", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32(".", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("1.", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32(".1", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("1 ", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32(" 1", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("1B", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("2", &val, BIN));
    TEST_ASSERT_FALSE(parseFixedPoint32("8", &val, OCT));
    TEST_ASSERT_FALSE(parseFixedPoint32(":", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("A", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("G", &val, HEX));
    TEST_ASSERT_FALSE(parseFixedPoint32("0xAB", &val, HEX));
    TEST_ASSERT_FALSE(parseFixedPoint32("0", &val, 0));
    TEST_ASSERT_FALSE(parseFixedPoint32("0", &val, 1));
    TEST_ASSERT_FALSE(parseFixedPoint32("0", &val, 37));
    // overflow
    TEST_ASSERT_FALSE(parseFixedPoint32("100000000000000000000000000000000", &val, BIN));
    TEST_ASSERT_FALSE(parseFixedPoint32("4294967296", &val, DEC));
    TEST_ASSERT_FALSE(parseFixedPoint32("100000000", &val, HEX));
    // original value does not change when false
    TEST_ASSERT_EQUAL_UINT32(999, val);
    // minimum value
    TEST_ASSERT_TRUE(parseFixedPoint32("0", &val, BIN));
    TEST_ASSERT_EQUAL_UINT32(0, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("0", &val, DEC));
    TEST_ASSERT_EQUAL_UINT32(0, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("0", &val, HEX));
    TEST_ASSERT_EQUAL_UINT32(0, val);
    // minimum nonzero
    TEST_ASSERT_TRUE(parseFixedPoint32("1", &val, BIN));
    TEST_ASSERT_EQUAL_UINT32(1, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("1", &val, DEC));
    TEST_ASSERT_EQUAL_UINT32(1, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("1", &val, HEX));
    TEST_ASSERT_EQUAL_UINT32(1, val);
    // minimum len two
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, BIN));
    TEST_ASSERT_EQUAL_UINT32(2, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, OCT));
    TEST_ASSERT_EQUAL_UINT32(8, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, DEC));
    TEST_ASSERT_EQUAL_UINT32(10, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, HEX));
    TEST_ASSERT_EQUAL_UINT32(16, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, 36));
    TEST_ASSERT_EQUAL_UINT32(36, val);
    // maximum len one
    TEST_ASSERT_TRUE(parseFixedPoint32("1", &val, BIN));
    TEST_ASSERT_EQUAL_UINT32(1, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("9", &val, DEC));
    TEST_ASSERT_EQUAL_UINT32(9, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("F", &val, HEX));
    TEST_ASSERT_EQUAL_UINT32(0xF, val);
    // maximum value
    TEST_ASSERT_TRUE(parseFixedPoint32("11111111111111111111111111111111", &val, BIN));
    TEST_ASSERT_EQUAL_UINT32(0xffffffff, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("4294967295", &val, DEC));
    TEST_ASSERT_EQUAL_UINT32(0xffffffff, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("FFFFffff", &val, HEX));
    TEST_ASSERT_EQUAL_UINT32(0xffffffff, val);
    // nonstandard bases
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, 9));
    TEST_ASSERT_EQUAL_UINT32(9, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, 11));
    TEST_ASSERT_EQUAL_UINT32(11, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("10", &val, 15));
    TEST_ASSERT_EQUAL_UINT32(15, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("111", &val, 3));
    TEST_ASSERT_EQUAL_UINT32(9 + 3 + 1, val);
    // misc cases
    TEST_ASSERT_TRUE(parseFixedPoint32("012", &val, 10));
    TEST_ASSERT_EQUAL_UINT32(12, val);
}

void test_fraction_conversion(void)
{
    uint32_t val = 999;
    TEST_ASSERT_FALSE(parseFixedPoint32("", &val, DEC, 2));
    TEST_ASSERT_FALSE(parseFixedPoint32(".", &val, DEC, 2));
    TEST_ASSERT_FALSE(parseFixedPoint32("1..", &val, DEC, 2));
    TEST_ASSERT_FALSE(parseFixedPoint32("1..", &val, DEC, 2));
    TEST_ASSERT_FALSE(parseFixedPoint32("12.3x", &val, DEC, 1));
    TEST_ASSERT_FALSE(parseFixedPoint32("12.3 ", &val, DEC, 1));
    //  original value does not change when false
    TEST_ASSERT_EQUAL_UINT32(999, val);

    TEST_ASSERT_TRUE(parseFixedPoint32("1.9", &val, DEC, 0));
    TEST_ASSERT_EQUAL_UINT32(1, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("1", &val, DEC, 2));
    TEST_ASSERT_EQUAL_UINT32(100, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("1.", &val, DEC, 2));
    TEST_ASSERT_EQUAL_UINT32(100, val);
    TEST_ASSERT_TRUE(parseFixedPoint32(".1", &val, DEC, 2));
    TEST_ASSERT_EQUAL_UINT32(10, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("12.3", &val, DEC, 1));
    TEST_ASSERT_EQUAL_UINT32(123, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("12.34", &val, DEC, 2));
    TEST_ASSERT_EQUAL_UINT32(1234, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("12.39", &val, DEC, 1));
    TEST_ASSERT_EQUAL_UINT32(123, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("11.11", &val, BIN, 2));
    TEST_ASSERT_EQUAL_UINT32(0b1111, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("AB.CD", &val, HEX, 2));
    TEST_ASSERT_EQUAL_UINT32(0xABCD, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("12.3", &val, DEC, 2));
    TEST_ASSERT_EQUAL_UINT32(1230, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("11.1", &val, BIN, 2));
    TEST_ASSERT_EQUAL_UINT32(0b1110, val);

    TEST_ASSERT_TRUE(parseFixedPoint32("123987", &val, DEC, -3));
    TEST_ASSERT_EQUAL_UINT32(123, val);
    TEST_ASSERT_TRUE(parseFixedPoint32("111", &val, BIN, -2));
    TEST_ASSERT_EQUAL_UINT32(1, val);
}

void test_parse_uint32(void)
{
    uint32_t val = 999;
    TEST_ASSERT_FALSE(parseUInt32("", &val));
    TEST_ASSERT_FALSE(parseUInt32("AB", &val));
    TEST_ASSERT_FALSE(parseUInt32("AB", &val));
    TEST_ASSERT_FALSE(parseUInt32("0o78", &val));
    TEST_ASSERT_FALSE(parseUInt32("0b12", &val));
    TEST_ASSERT_FALSE(parseUInt32("12A", &val));
    TEST_ASSERT_FALSE(parseUInt32("+", &val));
    TEST_ASSERT_FALSE(parseUInt32("++", &val));
    TEST_ASSERT_FALSE(parseUInt32("++1", &val));
    TEST_ASSERT_FALSE(parseUInt32("-", &val));
    TEST_ASSERT_FALSE(parseUInt32("-1", &val));
    TEST_ASSERT_FALSE(parseUInt32("x1a", &val));
    TEST_ASSERT_FALSE(parseUInt32("0x", &val));
    TEST_ASSERT_FALSE(parseUInt32("1.", &val));
    TEST_ASSERT_FALSE(parseUInt32("0x1234", &val, 10));
    TEST_ASSERT_FALSE(parseUInt32("1.", &val, 10));
    TEST_ASSERT_EQUAL_UINT32(999, val);

    TEST_ASSERT_TRUE(parseUInt32("0", &val));
    TEST_ASSERT_EQUAL_UINT32(0, val);
    TEST_ASSERT_TRUE(parseUInt32("02", &val));
    TEST_ASSERT_EQUAL_UINT32(2, val);
    TEST_ASSERT_TRUE(parseUInt32("-0", &val));
    TEST_ASSERT_EQUAL_UINT32(0, val);
    TEST_ASSERT_TRUE(parseUInt32("3", &val));
    TEST_ASSERT_EQUAL_UINT32(3, val);
    TEST_ASSERT_TRUE(parseUInt32("+0", &val));
    TEST_ASSERT_EQUAL_UINT32(0, val);
    TEST_ASSERT_TRUE(parseUInt32("+1", &val));
    TEST_ASSERT_EQUAL_UINT32(1, val);
    TEST_ASSERT_TRUE(parseUInt32("+0x12", &val));
    TEST_ASSERT_EQUAL_UINT32(0x12, val);
    TEST_ASSERT_TRUE(parseUInt32("4294967295", &val));
    TEST_ASSERT_EQUAL_UINT32(0xffffffff, val);
    TEST_ASSERT_TRUE(parseUInt32("0XfFffffFF", &val));
    TEST_ASSERT_EQUAL_UINT32(0xffffffff, val);
    TEST_ASSERT_TRUE(parseUInt32("0x12ABcDEf", &val));
    TEST_ASSERT_EQUAL_UINT32(0x12ABCDEF, val);
    TEST_ASSERT_TRUE(parseUInt32("1ABcDEf", &val, 16));
    TEST_ASSERT_EQUAL_UINT32(0x1ABCDEF, val);
}

void test_parse_int32(void)
{
    int32_t val = 999;
    TEST_ASSERT_FALSE(parseInt32("", &val));
    TEST_ASSERT_FALSE(parseInt32("AB", &val));
    TEST_ASSERT_FALSE(parseInt32("AB", &val));
    TEST_ASSERT_FALSE(parseInt32("0o78", &val));
    TEST_ASSERT_FALSE(parseInt32("0b12", &val));
    TEST_ASSERT_FALSE(parseInt32("12A", &val));
    TEST_ASSERT_FALSE(parseInt32("+", &val));
    TEST_ASSERT_FALSE(parseInt32("++", &val));
    TEST_ASSERT_FALSE(parseInt32("++1", &val));
    TEST_ASSERT_FALSE(parseInt32("-", &val));
    TEST_ASSERT_FALSE(parseInt32("x1a", &val));
    TEST_ASSERT_FALSE(parseInt32("0x80000000", &val));
    TEST_ASSERT_FALSE(parseInt32("0x", &val));
    TEST_ASSERT_FALSE(parseInt32("1.", &val));
    TEST_ASSERT_FALSE(parseInt32("0x1234", &val, 10));
    TEST_ASSERT_FALSE(parseInt32("1.", &val, 10));
    TEST_ASSERT_EQUAL_INT32(999, val);

    TEST_ASSERT_TRUE(parseInt32("0", &val));
    TEST_ASSERT_EQUAL_INT32(0, val);
    TEST_ASSERT_TRUE(parseInt32("02", &val));
    TEST_ASSERT_EQUAL_INT32(2, val);
    TEST_ASSERT_TRUE(parseInt32("1", &val));
    TEST_ASSERT_EQUAL_INT32(1, val);
    TEST_ASSERT_TRUE(parseInt32("-1", &val));
    TEST_ASSERT_EQUAL_INT32(-1, val);
    TEST_ASSERT_TRUE(parseInt32("+1", &val));
    TEST_ASSERT_EQUAL_INT32(1, val);
    TEST_ASSERT_TRUE(parseInt32("+0x12", &val));
    TEST_ASSERT_EQUAL_INT32(0x12, val);
    TEST_ASSERT_TRUE(parseInt32("-0x12", &val));
    TEST_ASSERT_EQUAL_INT32(-0x12, val);
    TEST_ASSERT_TRUE(parseInt32("2147483647", &val));
    TEST_ASSERT_EQUAL_INT32(0x7fffffff, val);
    TEST_ASSERT_TRUE(parseInt32("-2147483648", &val));
    TEST_ASSERT_EQUAL_INT32(0x80000000, val);
    TEST_ASSERT_TRUE(parseInt32("+2147483647", &val));
    TEST_ASSERT_EQUAL_INT32(0x7fffffff, val);
    TEST_ASSERT_TRUE(parseInt32("0X7FffffFF", &val));
    TEST_ASSERT_EQUAL_INT32(0x7fffffff, val);
    TEST_ASSERT_TRUE(parseInt32("0x12ABcDEf", &val));
    TEST_ASSERT_EQUAL_INT32(0x12ABCDEF, val);
    // 0x is the only prefix: no binary (0b) and no octal (0o)
    TEST_ASSERT_FALSE(parseInt32("0b10", &val));
    TEST_ASSERT_FALSE(parseInt32("0B10", &val));
    TEST_ASSERT_FALSE(parseInt32("0o10", &val));
    TEST_ASSERT_FALSE(parseInt32("0O10", &val));
    TEST_ASSERT_EQUAL_INT32(0x12ABCDEF, val);
    TEST_ASSERT_TRUE(parseInt32("0x10", &val));
    TEST_ASSERT_EQUAL_INT32(16, val);
    TEST_ASSERT_TRUE(parseInt32("0X10", &val));
    TEST_ASSERT_EQUAL_INT32(16, val);
}

void test_parse_decimal32(void)
{
    int32_t val = 999;
    TEST_ASSERT_FALSE(parseDecimal32("", &val, 2));
    TEST_ASSERT_FALSE(parseDecimal32("AB", &val, 2));
    TEST_ASSERT_FALSE(parseDecimal32("+", &val, 2));
    TEST_ASSERT_FALSE(parseDecimal32("++1", &val, 2));
    TEST_ASSERT_FALSE(parseDecimal32("-", &val, 2));
    TEST_ASSERT_FALSE(parseDecimal32("0x12", &val, 2));
    TEST_ASSERT_EQUAL_INT32(999, val);

    TEST_ASSERT_TRUE(parseDecimal32("0", &val, 2));
    TEST_ASSERT_EQUAL_INT32(0, val);
    TEST_ASSERT_TRUE(parseDecimal32("1", &val, 2));
    TEST_ASSERT_EQUAL_INT32(100, val);
    /*
        // TEST_ASSERT_TRUE(parseDecimal32("2.", &val, 0));
        // TEST_ASSERT_EQUAL_INT32(2, val);
        TEST_ASSERT_TRUE(parseDecimal32("1.0", &val, 0));
        TEST_ASSERT_EQUAL_INT32(1, val);
        //*/
    TEST_ASSERT_TRUE(parseDecimal32("21474836.47", &val, 2));
    TEST_ASSERT_EQUAL_INT32(0x7fffffff, val);
    TEST_ASSERT_TRUE(parseDecimal32("-21474836.48", &val, 2));
    TEST_ASSERT_EQUAL_INT32(0x80000000, val);
    TEST_ASSERT_TRUE(parseDecimal32("+21474836.47", &val, 2));
    TEST_ASSERT_EQUAL_INT32(0x7fffffff, val);
}

void test_read_cmdline(void)
{
    byte cmdline[] = "txt 12  on";

    arg.begin(&cmdline[0]);
    // arg.begin("txt 12  on"); // native fails, mega causes next to fail??
    int8_t res;
    char *str;
    res = arg.readString(&str, true);
    TEST_ASSERT_EQUAL_INT8(3, res);
    TEST_ASSERT_EQUAL_STRING(str, ("TXT"));
    int16_t num;
    res = arg.readInt(&num, 1, 12);
    TEST_ASSERT_EQUAL_INT8(2, res);
    TEST_ASSERT_EQUAL_INT16(12, num);
    uint8_t enm;
    PGM_P options = PSTR("A|B|ON|OFF");
    res = arg.readEnum(&enm, options);
    TEST_ASSERT_EQUAL_INT8(2, res);
    TEST_ASSERT_EQUAL_UINT8(2, enm);

    shellPrintEnum(testout, 0, options);
    TEST_ASSERT_EQUAL_STRING(testout.getPrinted(), ("A"));
    shellPrintEnum(testout, 2, options);
    TEST_ASSERT_EQUAL_STRING(testout.getPrinted(), ("ON"));
    shellPrintEnum(testout, 3, options);
    TEST_ASSERT_EQUAL_STRING(testout.getPrinted(), ("OFF"));
    shellPrintEnum(testout, 4, options);
    TEST_ASSERT_EQUAL_STRING(testout.getPrinted(), (""));
}

// A token of 128+ characters must be reported as bad (negative), never wrap into
// "missing" (0) or "read" (positive); 200 and 256 characters used to do that.
void test_read_long_token(void)
{
    const int lens[] = {127, 128, 200, 256, 300};
    for (int len : lens)
    {
        byte cmdline[301];
        memset(cmdline, '1', len);
        cmdline[len] = 0;
        int16_t num = 99;
        arg.begin(&cmdline[0]);
        int8_t res = arg.readInt(&num);
        TEST_ASSERT_TRUE_MESSAGE(res < 0, "readInt on a long token");
        TEST_ASSERT_EQUAL_INT16(99, num);
        uint8_t enm = 7;
        arg.begin(&cmdline[0]);
        res = arg.readEnum(&enm, PSTR("A|B"));
        TEST_ASSERT_TRUE_MESSAGE(res < 0, "readEnum on a long token");
        TEST_ASSERT_EQUAL_UINT8(7, enm);
    }
}

void test_read_hex(void)
{
    // a hex value may start with 0B: there is no binary prefix
    byte cmdline[] = "0B1 0b 0x0B1 B1 0b101 0b101 0x";
    uint32_t val = 999;
    arg.begin(&cmdline[0]);
    TEST_ASSERT_EQUAL_INT8(3, arg.readHex(&val));
    TEST_ASSERT_EQUAL_UINT32(0xB1, val);
    TEST_ASSERT_EQUAL_INT8(2, arg.readHex(&val));
    TEST_ASSERT_EQUAL_UINT32(0x0B, val);
    TEST_ASSERT_EQUAL_INT8(5, arg.readHex(&val));
    TEST_ASSERT_EQUAL_UINT32(0xB1, val);
    TEST_ASSERT_EQUAL_INT8(2, arg.readHex(&val));
    TEST_ASSERT_EQUAL_UINT32(0xB1, val);
    // readInt does not take 0b101: B is not a decimal digit
    TEST_ASSERT_EQUAL_INT8(-5, arg.readInt(&val));
    TEST_ASSERT_EQUAL_UINT32(0xB1, val);
    TEST_ASSERT_EQUAL_INT8(5, arg.readHex(&val));
    TEST_ASSERT_EQUAL_UINT32(0xB101, val);
    TEST_ASSERT_EQUAL_INT8(-2, arg.readHex(&val));
    TEST_ASSERT_EQUAL_UINT32(0xB101, val);
}

void test_read_cmdline_wrong_order(void)
{
    char *str;
    byte cmdline[] = "txt 12  on";
    arg.begin(&cmdline[0]);
    // arg.begin("txt 12  on"); // this fails with native, mega passes
    int16_t num = 99;
    int8_t res = arg.readInt(&num);
    TEST_ASSERT_EQUAL_INT8(-3, res);
    TEST_ASSERT_EQUAL_INT16(99, num);
    TEST_ASSERT_EQUAL_STRING(arg.peek(), ("12  on"));
    res = arg.readToEnd(&str, true);
    TEST_ASSERT_EQUAL_INT8(6, res);
    TEST_ASSERT_EQUAL_STRING(str, ("12  ON"));
}

void test_help_unknown_command(void)
{
    // HELP for a command that is not in the table is an error like any other
    byte known[] = "HELP ver";
    Shell.exec(known, testout);
    TEST_ASSERT_EQUAL_STRING("Displays firmware version.\r\nVER\r\n~", testout.getPrinted());
    byte unknown[] = "HELP xyz";
    Shell.exec(unknown, testout);
    TEST_ASSERT_EQUAL_STRING("ERR:Unknown command\r\n~", testout.getPrinted());
    byte unknown_advanced[] = "HELP -a ver"; // there is no advanced table
    Shell.exec(unknown_advanced, testout);
    TEST_ASSERT_EQUAL_STRING("ERR:Unknown command\r\n~", testout.getPrinted());
    // a handler's own return value of 7 or more is still an unknown error
    byte bad[] = "BAD";
    Shell.exec(bad, testout);
    TEST_ASSERT_EQUAL_STRING("ERR:Unknown error\r\n~", testout.getPrinted());
}

void test_line_protocol(void)
{
    // what an endpoint sees on the wire; a Stream placed between the port and the shell
    // (examples: Framing) relies on it
    Shell.addEndpoint(tester);
    // CR runs the line; the answer ends with CR LF and the prompt; flush() follows
    tester.execute(F("VER\r"));
    TEST_ASSERT_EQUAL_STRING("K\r\n~", tester.response());
    TEST_ASSERT_EQUAL_UINT8(1, tester.flushcount);
    // LF is ignored: before, inside and after a line
    tester.execute(F("\nV\nER\r\n"));
    TEST_ASSERT_EQUAL_STRING("K\r\n~", tester.response());
    TEST_ASSERT_EQUAL_UINT8(2, tester.flushcount);
    // NUL empties the line collected so far
    tester.input(F("XYZ"));
    tester.inputChar(0);
    tester.execute(F("VER\r"));
    TEST_ASSERT_EQUAL_STRING("K\r\n~", tester.response());
    // an error is answered in the same way
    tester.execute(F("XYZ\r"));
    TEST_ASSERT_EQUAL_STRING("ERR:Unknown command\r\n~", tester.response());
    TEST_ASSERT_EQUAL_UINT8(4, tester.flushcount);
    // an empty line is answered with the line end and the prompt
    tester.execute(F("\r"));
    TEST_ASSERT_EQUAL_STRING("\r\n~", tester.response());
    TEST_ASSERT_EQUAL_UINT8(5, tester.flushcount);
}

void test_shell(void)
{
    // TEST_ASSERT_EQUAL_INT8(0, Shell.call("ver", testout));
    // Shell.exec(F("VER"), testout);
}

int main()
{
    Shell.begin(user_commands, F("~"));
    // Shell.addEndpoint(tester);
    UNITY_BEGIN();
    RUN_TEST(test_uint_conversion);
    RUN_TEST(test_fraction_conversion);
    RUN_TEST(test_parse_uint32);
    RUN_TEST(test_parse_int32);
    RUN_TEST(test_parse_decimal32);
    RUN_TEST(test_read_cmdline);
    RUN_TEST(test_read_cmdline_wrong_order);
    RUN_TEST(test_read_long_token);
    RUN_TEST(test_read_hex);
    RUN_TEST(test_help_unknown_command);
    RUN_TEST(test_line_protocol);
    RUN_TEST(test_shell);
    UNITY_END();

    return 0;
}

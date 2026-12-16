// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Tests that need a board: pio test -e mega (or -e uno, -e esp32dev, -e esp32s3, -e esp32c3).
//
// Everything that needs no hardware is tested on the desktop (test/test_unit).
// Here is only what a desktop cannot show:
//   - names, help texts, enum words and error texts are read from flash,
//   - EEREAD and EEWRITE work on the real EEPROM,
//   - PIN drives and reads a real pin.
// RESET is not tested: the test would end at the reset. Type it once by hand.
#include <Arduino.h>
#include <EEPROM.h>
#include <unity.h>
#include <MinShell.h>
#include <MinShellCommands.h>
#define RESPONSEBUFSIZE 300 // the longest answer here is the HELP list, about 230 characters
#include "../TesterStream.h"

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

// The pin the PIN test drives. On an ESP32-S3 LED_BUILTIN is not a GPIO number (it stands for
// the RGB LED, 97 on the dev kit), and PIN rightly refuses a number the chip does not have.
// There the test drives GPIO 2 instead.
const int TEST_PIN = ((int)LED_BUILTIN < (int)NUM_DIGITAL_PINS) ? (int)LED_BUILTIN : 2;

const int EEPROM_TEST_ADDRESS = 0;
const uint8_t EEPROM_TEST_BYTES = 4;

TesterStream tester;

SHELL_COMMAND_HANDLER(VER, request, response, "Prints the version. [<word>]")
{
    response.print(F("Board test 1.0"));
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(FAIL, request, response, "Returns its argument as the error code. <code>")
{
    int8_t code = 0;
    request.readInt(&code);
    return code;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(FAIL),
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

SHELL_COMMANDS(advanced_commands){
    SHELL_COMMAND(EEREAD),
    SHELL_COMMAND(EEWRITE),
    SHELL_COMMANDS_END};

// Compares the answer with a text in flash: on an AVR board a plain string would take RAM,
// and an Uno has little. On failure the message is the answer that came.
static void expect(const __FlashStringHelper *expected)
{
    const char *answer = tester.response();
    TEST_ASSERT_MESSAGE(strcmp_P(answer, (PGM_P)expected) == 0, answer);
}

// Sends a line in RAM, with a CR after it, and runs it.
static void runLine(const char *line)
{
    while (*line)
        tester.inputChar(*line++);
    tester.execute(F("\r"));
}

void setUp(void) {}
void tearDown(void) {}

void test_names_and_help_from_flash(void)
{
    tester.execute(F("ver\r"));
    expect(F("Board test 1.0\r\n~"));
    tester.execute(F("HELP\r"));
    expect(F(
        "VER       Prints the version.\r\n"
        "FAIL      Returns its argument as the error code.\r\n"
        "PIN       Performs digital R/W operation or configures a pin.\r\n"
        "HELP      Provides Help information for commands.\r\n"
        "\r\nFor more information on commands use HELP <cmd>.\r\n\r\n~"));
    tester.execute(F("HELP -a\r"));
    expect(F(
        "EEREAD    Reads bytes from EEPROM.\r\n"
        "EEWRITE   Writes bytes to EEPROM.\r\n"
        "\r\nFor more information on commands use HELP <cmd>.\r\n\r\n~"));
    tester.execute(F("HELP ver\r"));
    expect(F("Prints the version.\r\nVER [<word>]\r\n~"));
}

void test_error_texts_from_flash(void)
{
    tester.execute(F("NOSUCH\r"));
    expect(F("ERR_08:Unknown command\r\n~"));
    tester.execute(F("FAIL 1\r"));
    expect(F("ERR_01:Bad or missing argument\r\n~"));
    tester.execute(F("FAIL 2\r"));
    expect(F("ERR_02:Operation timed out\r\n~"));
    tester.execute(F("FAIL 3\r"));
    expect(F("ERR_03:Illegal state\r\n~"));
    tester.execute(F("FAIL 4\r"));
    expect(F("ERR_04:I/O error\r\n~"));
    tester.execute(F("FAIL 5\r"));
    expect(F("ERR_05:Communication fault\r\n~"));
    tester.execute(F("FAIL 6\r"));
    expect(F("ERR_06:Illegal operation\r\n~"));
    tester.execute(F("FAIL 7\r"));
    expect(F("ERR_07:Unknown error\r\n~"));
    tester.execute(F("FAIL -3\r"));
    expect(F("ERR-3\r\n~"));
    // 81 characters: one more than the line buffer holds
    for (uint8_t i = 0; i < SHELL_MAX_COMMAND_LEN + 1; i++)
    {
        tester.inputChar('A');
        Shell.tick();
    }
    tester.execute(F("\r"));
    expect(F("ERR_09:Command too long\r\n~"));
}

void test_line_in_flash(void)
{
    tester.reset_response();
    Shell.exec(F("VER"), tester);
    expect(F("Board test 1.0\r\n~"));
}

void test_pin_on_the_led(void)
{
    char line[24];
    char expected[24];
    static const char *const steps[] = {"OUTPUT", "HIGH", "", "LOW", ""};
    static const char *const answers[] = {"OUTPUT", "HIGH", "HIGH", "LOW", "LOW"};
    for (uint8_t i = 0; i < 5; i++)
    {
        snprintf(line, sizeof(line), "PIN %d %s", TEST_PIN, steps[i]);
        snprintf(expected, sizeof(expected), "%d %s\r\n~", TEST_PIN, answers[i]);
        runLine(line);
        TEST_ASSERT_EQUAL_STRING(expected, tester.response());
    }
    TEST_ASSERT_EQUAL_INT(LOW, digitalRead(TEST_PIN));
    // a pin the board does not have
    snprintf(line, sizeof(line), "PIN %d HIGH", (int)NUM_DIGITAL_PINS);
    runLine(line);
    expect(F("ERR_01:Bad or missing argument\r\n~"));
}

void test_eeprom(void)
{
    uint8_t saved[EEPROM_TEST_BYTES];
    for (uint8_t i = 0; i < EEPROM_TEST_BYTES; i++)
        saved[i] = EEPROM.read(EEPROM_TEST_ADDRESS + i);

    tester.execute(F("EEWRITE 0 A55A0FF0\r"));
    expect(F("\r\n~"));
    TEST_ASSERT_EQUAL_HEX8(0xA5, EEPROM.read(EEPROM_TEST_ADDRESS));
    TEST_ASSERT_EQUAL_HEX8(0xF0, EEPROM.read(EEPROM_TEST_ADDRESS + 3));
    tester.execute(F("EEREAD 0 4\r"));
    expect(F("A55A0FF0\r\n~"));
    tester.execute(F("EEWRITE 0 5AA5\r"));
    tester.execute(F("EEREAD 0 4\r"));
    expect(F("5AA50FF0\r\n~"));

    // put back what was there
    for (uint8_t i = 0; i < EEPROM_TEST_BYTES; i++)
        EEPROM.write(EEPROM_TEST_ADDRESS + i, saved[i]);
#ifdef ARDUINO_ARCH_ESP32
    EEPROM.commit();
#endif
}

void setup()
{
    delay(2000); // time for the test runner to open the port after the reset
#ifdef ARDUINO_ARCH_ESP32
    EEPROM.begin(64); // ESP32 needs the EEPROM size before EEREAD and EEWRITE
#endif
    Shell.begin(commands, F("~"));
    Shell.setAdvancedCommands(advanced_commands);
    Shell.addEndpoint(tester);

    UNITY_BEGIN();
    RUN_TEST(test_names_and_help_from_flash);
    RUN_TEST(test_error_texts_from_flash);
    RUN_TEST(test_line_in_flash);
    RUN_TEST(test_pin_on_the_led);
    RUN_TEST(test_eeprom);
    UNITY_END();
}

void loop() {}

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
#ifndef MINSHELL_SHELL_FORMATTER_H
#define MINSHELL_SHELL_FORMATTER_H

#include <Arduino.h>

/**
 * @file ShellFormatter.h
 * @brief The optional output formatter (ShellFormatter, global object ShellOutput).
 */

/** `{name:value,...}`: like JSON, with names without quotes and hex numbers without quotes. */
const uint8_t SHELL_FORMAT_TXT = 0;
/** JSON. A hex number is written as a string, e.g. `"0x1F"`. */
const uint8_t SHELL_FORMAT_JSON = 1;
/** Values only, separated by a tab; every further object starts a new line. */
const uint8_t SHELL_FORMAT_TAB = 2;
/** Values only, separated by a comma; every further object starts a new line. */
const uint8_t SHELL_FORMAT_CSV = 3;

/**
 * @brief Writes an answer in a format chosen at run time. Use the global object ::ShellOutput.
 *
 * A handler describes its answer once, as values, objects with named members and
 * arrays; the format decides how it is printed.
 *
 * @code
 * SHELL_COMMAND_HANDLER(STAT, request, response, "Prints the status.")
 * {
 *     ShellOutput.begin(response, format); // format: a variable of the sketch
 *     ShellOutput.beginObject();
 *     ShellOutput.beginMember(F("status"));
 *     ShellOutput.write(status, HEX);
 *     ShellOutput.beginMember(F("count"));
 *     ShellOutput.write(count);
 *     ShellOutput.endObject();
 *     return SHELL_OK;
 * }
 * @endcode
 *
 * prints `{status:0x0040,count:12}` as TXT, `{"status":"0x0040","count":12}` as JSON
 * and `0x0040,12` as CSV.
 *
 * To stay small it does not check how it is used: a member outside an object or an
 * object that is not closed gives a wrong text and no error. It uses no heap and
 * 4 bytes of RAM on AVR, and is linked only into sketches that use it.
 */
class ShellFormatter
{
private:
    Print *out_;
    uint8_t format_;
    bool separator_due_; // a separator goes before the next name or value
    void separator_();
    void quote_();
    void text_(PGM_P text);
    void open_(char c);
    void close_(char c);
    void signed_(long value);
    void unsigned_(unsigned long value);
    void hex_(unsigned long value, uint8_t bytes);

public:
    /**
     * @brief Starts an answer. Call it first in every handler that uses the formatter.
     * @param out    where to print, usually the handler's Print
     * @param format #SHELL_FORMAT_TXT, #SHELL_FORMAT_JSON, #SHELL_FORMAT_TAB or #SHELL_FORMAT_CSV
     */
    void begin(Print &out, uint8_t format = SHELL_FORMAT_TXT);
    /** Starts an object: beginMember() and a value for each member, then endObject(). In TAB and CSV every object after the first value starts a new line. */
    void beginObject();
    /** Ends the object started with beginObject(). */
    void endObject();
    /** Starts an array: its values or objects follow, then endArray(). */
    void beginArray();
    /** Ends the array started with beginArray(). */
    void endArray();
    /** Names the next value of an object. Not printed in TAB and CSV. */
    void beginMember(const __FlashStringHelper *name);
    /**
     * @brief Writes a text from flash, e.g. `ShellOutput.write(F("ON"))`.
     *
     * TXT and JSON put it in quotes and escape quotes and backslashes. TAB and CSV
     * print it as it is: a tab or comma inside the text is not escaped.
     */
    void write(const __FlashStringHelper *text);
    /** Writes `true` or `false`. */
    void write(bool value);
    /** Writes `null`. */
    void writeNull();
    /** There is no text from RAM: without this line it would be printed as `true`. */
    void write(const char *) = delete;

    // Integers: the basic types and not uint16_t and friends, which would be ambiguous
    // on a 32-bit board. With a constant base only one branch is compiled.
    /**
     * @brief Writes an integer of any type up to 32 bits.
     * @param value the number
     * @param base  `DEC`, or `HEX` for `0x` and two digits for every byte of the type:
     *              `ShellOutput.write((uint8_t)31, HEX)` prints `0x1F`. There is no other base.
     */
    void write(signed char value, int base = DEC) { base == HEX ? hex_((unsigned char)value, sizeof(value)) : signed_(value); }
    /** @overload */
    void write(unsigned char value, int base = DEC) { base == HEX ? hex_(value, sizeof(value)) : unsigned_(value); }
    /** @overload */
    void write(short value, int base = DEC) { base == HEX ? hex_((unsigned short)value, sizeof(value)) : signed_(value); }
    /** @overload */
    void write(unsigned short value, int base = DEC) { base == HEX ? hex_(value, sizeof(value)) : unsigned_(value); }
    /** @overload */
    void write(int value, int base = DEC) { base == HEX ? hex_((unsigned int)value, sizeof(value)) : signed_(value); }
    /** @overload */
    void write(unsigned int value, int base = DEC) { base == HEX ? hex_(value, sizeof(value)) : unsigned_(value); }
    /** @overload */
    void write(long value, int base = DEC) { base == HEX ? hex_((unsigned long)value, sizeof(value)) : signed_(value); }
    /** @overload */
    void write(unsigned long value, int base = DEC) { base == HEX ? hex_(value, sizeof(value)) : unsigned_(value); }
};

/** The formatter object used by sketches. */
extern ShellFormatter ShellOutput;

#endif //MINSHELL_SHELL_FORMATTER_H

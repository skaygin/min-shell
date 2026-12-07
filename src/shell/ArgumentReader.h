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
#ifndef MINSHELL_SHELL_ARGUMENT_READER_H
#define MINSHELL_SHELL_ARGUMENT_READER_H

//********************************
// Argument Reader for Command Shell Library
// Version 1.0
//
// Modifies the input buffer by setting null terminations to the end of each argument
// Begins with a char* and reads first argument incrementing the pointer
// Integer, hex, fixed-point decimal, enum and string arguments are supported
// Multiple separators (like spaces) are counted as one
//
// By Serkan KAYGIN
//********************************

#include <Arduino.h>

/**
 * @brief Reads the arguments of a command line one after the other.
 *
 * A command handler gets one as its first parameter. Arguments are separated by
 * spaces; several spaces count as one.
 *
 * The number and enum readers return an `int8_t`:
 * - more than 0: the argument was read (the value is its length in characters),
 * - 0: there is no further argument; the output variable is not changed,
 * - less than 0: the argument is not valid (not a number, out of range, unknown
 *   word); the output variable is not changed.
 *
 * So a required argument is checked with `<= 0` and an optional one with `< 0`.
 *
 * Integers may be written in decimal or, with the prefix `0x`, in hex, with an
 * optional sign. There is no prefix for binary or octal.
 *
 * Nothing is copied: strings are pointers into the line buffer and stay valid
 * only until the handler returns.
 */
class ArgumentReader
{
private:
    char *cmdptr_;
    int8_t readToken_(char **arg) __attribute__((noinline)); // one copy: saves flash
    int8_t read_uint32_t(uint32_t *arg, uint32_t min, uint32_t max, uint8_t base = 0);
    int8_t read_int32_t(void *arg, uint8_t byte_size, int32_t min, int32_t max, uint8_t base = 0);

public:
    /** Starts reading at the beginning of a zero-terminated line. The line is modified while it is read. */
    void begin(char *cmdlinebuf);
    /**
     * @brief Reads a fixed-point decimal number as a scaled integer.
     *
     * With 2 decimal places `1.5` gives 150 and `1` gives 100. Digits beyond
     * @p decimal_places are cut off. Only decimal notation is accepted.
     * @param arg            receives value x 10^decimal_places
     * @param decimal_places number of digits after the point that are kept
     * @param min, max       accepted range of the scaled value
     */
    int8_t readDecimal(int32_t *arg, uint8_t decimal_places, int32_t min = (int32_t)0x80000000, int32_t max = 0x7fffffff);
    /**
     * @brief Reads an integer. There is one overload per integer type; the default
     *        range is the full range of the type.
     *
     * Declare the variable with a fixed-width type (`int32_t`, not `int` or `long`):
     * which plain type is 32 bits wide differs between the boards, and a sketch
     * with `int` or `long` does not compile on every ESP32 core.
     * @param arg      receives the value
     * @param min, max accepted range
     */
    int8_t readInt(uint32_t *arg, uint32_t min = 0, uint32_t max = 0xffffffff);
    /** @copydoc readInt(uint32_t *, uint32_t, uint32_t) */
    int8_t readInt(int32_t *arg, int32_t min = (int32_t)0x80000000, int32_t max = 0x7fffffff);
    /** @copydoc readInt(uint32_t *, uint32_t, uint32_t) */
    int8_t readInt(uint16_t *arg, uint16_t min = 0, uint16_t max = 65535);
    /** @copydoc readInt(uint32_t *, uint32_t, uint32_t) */
    int8_t readInt(int16_t *arg, int16_t min = -32768, int16_t max = 32767);
    /** @copydoc readInt(uint32_t *, uint32_t, uint32_t) */
    int8_t readInt(uint8_t *arg, uint8_t min = 0, uint8_t max = 255);
    /** @copydoc readInt(uint32_t *, uint32_t, uint32_t) */
    int8_t readInt(int8_t *arg, int8_t min = -128, int8_t max = 127);
    /**
     * @brief Reads one word out of a list of words. Not case sensitive.
     * @param arg       receives the index of the word in the list, starting at 0
     * @param options   the list in flash, e.g. `PSTR("OFF|ON")`
     * @param delimiter the character between the words of the list
     */
    int8_t readEnum(uint8_t *arg, PGM_P options, char delimiter = '|');
    /**
     * @brief Reads a hexadecimal number, with or without the prefix `0x`.
     *
     * `0B1` is the hex value B1.
     */
    int8_t readHex(uint32_t *arg, uint32_t min = 0, uint32_t max = 0xffffffff);
    /**
     * @brief Reads one word, up to the next @p separator.
     * @param arg       receives a pointer to the zero-terminated word in the line buffer
     * @param uppercase true converts the word to upper case in place
     * @param separator the character that ends the word; 0 reads to the end of the line
     * @return length of the word; 0 when there is no further argument
     */
    int readString(char **arg, bool uppercase, char separator);
    /** Reads one word, up to the next space. See readString(char **, bool, char). */
    int readString(char **arg, bool uppercase = false);
    /** Reads the rest of the line, spaces included. Returns its length; 0 when nothing is left. */
    int readToEnd(char **arg, bool uppercase = false);
    /** The not yet read part of the line. Reads nothing. */
    char *peek();
};

/**
 * @brief Prints the word that belongs to an index, the reverse of ArgumentReader::readEnum().
 *        Prints nothing for an index that is not in the list.
 * @param output    where to print, usually the handler's response
 * @param value     index of the word in the list, starting at 0
 * @param options   the list in flash, e.g. `PSTR("OFF|ON")`
 * @param delimiter the character between the words of the list
 */
void shellPrintEnum(Print &output, uint8_t value, PGM_P options, char delimiter = '|');

#endif //MINSHELL_SHELL_ARGUMENT_READER_H

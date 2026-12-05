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
 * @brief Command line parser which reads arguments sequentially.
 * Supports strings, numbers, enumerations.
 * Decimal, binary and hexadecimal integers are accepted.
 */
class ArgumentReader
{
private:
    byte *cmdptr_;
    char separator_;
    int8_t readToken_(char **arg) __attribute__((noinline)); // one copy: saves flash
    int8_t read_uint32_t(uint32_t *arg, uint32_t min, uint32_t max, uint8_t base = 0);
    int8_t read_int32_t(void *arg, uint8_t byte_size, int32_t min, int32_t max, uint8_t base = 0);

public:
    ArgumentReader(char separator = ' ');
    void begin(byte *cmdlinebuf);
    int8_t readDecimal(uint8_t decimal_places, int32_t *arg, int32_t min = (int32_t)0x80000000, int32_t max = 0x7fffffff);
    int8_t readInt(uint32_t *arg, uint32_t min = 0, uint32_t max = 0xffffffff);
    int8_t readInt(int32_t *arg, int32_t min = (int32_t)0x80000000, int32_t max = 0x7fffffff);
    int8_t readInt(uint16_t *arg, uint16_t min = 0, uint16_t max = 65535);
    int8_t readInt(int16_t *arg, int16_t min = -32768, int16_t max = 32767);
    int8_t readInt(uint8_t *arg, uint8_t min = 0, uint8_t max = 255);
    int8_t readInt(int8_t *arg, int8_t min = -128, int8_t max = 127);
    int8_t readEnum(uint8_t *arg, PGM_P options, char delimiter = '|');
    int8_t readHex(uint32_t *arg, uint32_t min = 0, uint32_t max = 0xffffffff);
    int readString(char **arg, bool uppercase, char separator);
    int readString(char **arg, bool uppercase = false);
    int readToEnd(char **arg, bool uppercase = false);
    static void printEnum(Print &output, uint8_t value, PGM_P options, char delimiter = '|');
    char *peek();
};

#endif //MINSHELL_SHELL_ARGUMENT_READER_H

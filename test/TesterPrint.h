// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINSHELL_TESTER_PRINT_H
#define MINSHELL_TESTER_PRINT_H
#include <Arduino.h>

#define TESTERPRINTBUFSIZE 768 // longer than the longest answer: EEREAD without a count, 512 digits

class TesterPrint : public Print
{
private:
    uint8_t buffer[TESTERPRINTBUFSIZE + 1];
    int printlen;

public:
    TesterPrint()
    {
        clear();
    }

    void clear()
    {
        printlen = 0;
    }

    virtual size_t write(uint8_t c)
    {
        // Serial.write(c);
        if (printlen >= TESTERPRINTBUFSIZE)
        {
            buffer[TESTERPRINTBUFSIZE] = '!';
            return 0;
        }
        buffer[printlen++] = c;
        return 1;
    }

    char *getPrinted(bool clear = true)
    {
        buffer[printlen] = 0;
        if (clear)
            this->clear();
        // Serial.println((char*)ptr);
        return (char *)&buffer[0];
    }
};

#endif //MINSHELL_TESTER_PRINT_H
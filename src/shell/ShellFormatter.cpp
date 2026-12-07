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
#include "ShellFormatter.h"

// TXT and JSON print the structure (braces, names, quotes); TAB and CSV print values only.
// Relies on the order of the SHELL_FORMAT_* values.
#define STRUCTURED_ (format_ < SHELL_FORMAT_TAB)

// The whole state is one flag: no nesting stack and no checks (footprint, see
// docs/DECISIONS.md). The object has no constructor on purpose: begin() sets every member.

void ShellFormatter::begin(Print &out, uint8_t format)
{
    out_ = &out;
    format_ = format;
    separator_due_ = false;
}

void ShellFormatter::separator_()
{
    if (separator_due_)
        out_->write(format_ == SHELL_FORMAT_TAB ? '\t' : ',');
    separator_due_ = true;
}

void ShellFormatter::quote_()
{
    out_->write('"');
}

void ShellFormatter::text_(PGM_P text)
{
    char c;
    while ((c = pgm_read_byte(text++)))
    {
        if (STRUCTURED_ && (c == '"' || c == '\\'))
            out_->write('\\');
        out_->write(c);
    }
}

void ShellFormatter::open_(char c)
{
    if (STRUCTURED_)
    {
        separator_();
        out_->write(c);
        separator_due_ = false;
    }
    else if (c == '{' && separator_due_)
    {
        // a row of values is complete: the next object is the next row
        out_->println();
        separator_due_ = false;
    }
}

void ShellFormatter::close_(char c)
{
    if (STRUCTURED_)
    {
        out_->write(c);
        separator_due_ = true;
    }
}

void ShellFormatter::beginObject()
{
    open_('{');
}

void ShellFormatter::endObject()
{
    close_('}');
}

void ShellFormatter::beginArray()
{
    open_('[');
}

void ShellFormatter::endArray()
{
    close_(']');
}

void ShellFormatter::beginMember(const __FlashStringHelper *name)
{
    if (!STRUCTURED_)
        return;
    separator_();
    if (format_ == SHELL_FORMAT_JSON)
        quote_();
    text_((PGM_P)name);
    if (format_ == SHELL_FORMAT_JSON)
        quote_();
    out_->write(':');
    separator_due_ = false;
}

void ShellFormatter::write(const __FlashStringHelper *text)
{
    separator_();
    if (STRUCTURED_)
        quote_();
    text_((PGM_P)text);
    if (STRUCTURED_)
        quote_();
}

void ShellFormatter::signed_(long value)
{
    separator_();
    out_->print(value);
}

void ShellFormatter::unsigned_(unsigned long value)
{
    separator_();
    out_->print(value);
}

void ShellFormatter::hex_(unsigned long value, uint8_t bytes)
{
    separator_();
    if (format_ == SHELL_FORMAT_JSON)
        quote_();
    out_->write('0');
    out_->write('x');
    for (int8_t shift = bytes * 8 - 4; shift >= 0; shift -= 4)
        out_->print((uint8_t)((value >> shift) & 0x0f), HEX);
    if (format_ == SHELL_FORMAT_JSON)
        quote_();
}

void ShellFormatter::write(bool value)
{
    separator_();
    out_->print(value ? F("true") : F("false"));
}

void ShellFormatter::writeNull()
{
    separator_();
    out_->print(F("null"));
}

ShellFormatter ShellOutput;

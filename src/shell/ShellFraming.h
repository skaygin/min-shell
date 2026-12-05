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
#ifndef MINSHELL_SHELL_FRAMING_H
#define MINSHELL_SHELL_FRAMING_H

#include <Arduino.h>
//********************************
// Two way command framing for Command Shell Library
// Version 1.0
//
//
// By Serkan KAYGIN
//********************************

// notes to implementers:
//   in receive function, writing 0 (zero) to input Print resets the receive buffer
//   designed to be used with SOH (start of header)

/**
 * @file ShellFraming.h
 * @brief Interface for packing command lines and answers on the wire.
 */

// receive function returns one of these results
/** ShellFraming::receive: the command line is not complete yet. */
const int8_t SHELL_FRAME_NOT_RECEIVED = 0;
/** ShellFraming::receive: a complete command line has been received. */
const int8_t SHELL_FRAME_RECEIVED = 1;
/** ShellFraming::receive: a damaged frame was received; the shell answers `ERR:Bad frame`. */
const int8_t SHELL_BAD_FRAME_RECEIVED = -1;

/**
 * @brief How command lines and answers are packed on the wire.
 *
 * The default framing is plain text: a line ends with CR, the answer ends with
 * CR LF and the prompt. Derive from this class for another protocol, for example
 * frames with a start character and a checksum, and install it with
 * ShellController::setFraming. One framing serves all endpoints.
 */
class ShellFraming
{
public:
    // REQUEST
    /** Clears the receive state (buffers, checksum). */
    virtual void resetReceive() {} // clear buffers, reset checksum
    /**
     * @brief Handles one received character.
     *
     * Write the characters that belong to the command line to @p in. Writing 0
     * to @p in empties the line collected so far.
     * @return #SHELL_FRAME_NOT_RECEIVED, #SHELL_FRAME_RECEIVED or #SHELL_BAD_FRAME_RECEIVED
     */
    virtual int8_t receive(Print *in, char c) = 0;
    // RESPONSE
    /** Called before an answer is sent, e.g. to send a frame header. */
    virtual void beginSend(Print * /*out*/) {} // send frame header
    /** Sends one character of the answer. The default forwards it unchanged. */
    virtual void send(Print *out, char c) // send data, updates checksum
    {
        // default implementation just forwards
        out->write(c);
    }
    /** Called after an answer was sent, e.g. to send a checksum or frame trailer. */
    virtual void endSend(Print * /*out*/) {} // send frame trailer, checksum etc.
};

#endif //MINSHELL_SHELL_FRAMING_H

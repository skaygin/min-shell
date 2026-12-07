/*
  Part of the MinShell example "Framing": a Stream that sits between a port and
  the shell and packs command lines and answers into frames with a checksum.

    $<text>*<hh>      <hh> is the XOR of all characters of <text>, two hex digits

  The text cannot contain '$' or '*': a '$' starts a new frame and a '*' ends
  the text. This holds for command lines and for answers.

  The shell does not know about it. The class uses what the shell always does:
    - a received NUL (0) empties the line collected so far,
    - a received LF is ignored and a CR runs the line,
    - every answer ends with CR LF,
    - after each answer the shell calls flush() on the endpoint.
  Start the shell without a prompt (Shell.begin(commands)): a prompt would
  become part of every frame.
*/
#ifndef CHECKSUM_STREAM_H
#define CHECKSUM_STREAM_H

#include <Arduino.h>

class ChecksumStream : public Stream
{
private:
    enum : uint8_t
    {
        WAIT_START, // skipping characters until '$'
        IN_TEXT,    // passing the command line on until '*'
        CHECK_HIGH, // expecting the first checksum digit
        CHECK_LOW   // expecting the second checksum digit
    };
    Stream &io_;
    bool framed_ = false;      // false: everything passes unchanged
    bool next_framed_ = false; // becomes framed_ after the running answer
    bool sending_ = false;     // an answer frame has been started
    uint8_t state_ = WAIT_START;
    uint8_t rx_sum_ = 0;   // XOR of the received text
    uint8_t rx_check_ = 0; // first checksum digit
    uint8_t tx_sum_ = 0;   // XOR of the sent text
    uint8_t held_count_ = 0;
    char held_[2]; // the last two characters of the answer are kept back: at
                   // the end they are the CR LF, which is not part of the text

    // '0'..'9', 'A'..'F', 'a'..'f' give 0..15; anything else gives 16
    static uint8_t hexValue(char c)
    {
        if (c >= '0' && c <= '9')
            return c - '0';
        c &= ~0x20; // to upper case
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return 16;
    }

    static char hexDigit(uint8_t value)
    {
        return value < 10 ? '0' + value : 'A' + value - 10;
    }

    char badFrame()
    {
        state_ = WAIT_START;
        io_.print(F("$ERR:Bad frame*65\r\n")); // answered here: the shell never sees the line
        return 0;                              // NUL: the shell drops what it has collected
    }

    // Takes one received character and returns the character the shell gets.
    char decode(char c)
    {
        if (c == '$') // a start character always begins a new frame
        {
            rx_sum_ = 0;
            state_ = IN_TEXT;
            return 0;
        }
        switch (state_)
        {
        case IN_TEXT:
            if (c == '*')
                state_ = CHECK_HIGH;
            else if (c == 0) // a NUL would empty the line and leave the rest to run
                return badFrame();
            else if (c != '\r') // a CR inside a frame must not run the line
            {
                rx_sum_ ^= c;
                return c;
            }
            break;
        case CHECK_HIGH:
            rx_check_ = hexValue(c);
            if (rx_check_ > 15)
                return badFrame();
            state_ = CHECK_LOW;
            break;
        case CHECK_LOW:
            if (hexValue(c) > 15 || (uint8_t)((rx_check_ << 4) | hexValue(c)) != rx_sum_)
                return badFrame();
            state_ = WAIT_START;
            return '\r'; // the shell runs the line
        default: // WAIT_START: line ends and noise between frames
            break;
        }
        return '\n'; // ignored by the shell
    }

public:
    explicit ChecksumStream(Stream &io) : io_(io) {}

    // Switches framing on or off. Takes effect after the answer to the running
    // command, so that answer still arrives the way the command was sent.
    void setFramed(bool on) { next_framed_ = on; }

    int available() override { return io_.available(); }
    int peek() override { return -1; } // not used by the shell
    int read() override
    {
        int c = io_.read();
        return (framed_ && c >= 0) ? decode(c) : c;
    }

    size_t write(uint8_t c) override
    {
        if (!framed_)
            return io_.write(c);
        if (!sending_) // first character of an answer
        {
            io_.write('$');
            sending_ = true;
            tx_sum_ = 0;
            held_count_ = 0;
        }
        if (held_count_ == 2)
        {
            tx_sum_ ^= held_[0];
            io_.write(held_[0]);
            held_[0] = held_[1];
            held_count_ = 1;
        }
        held_[held_count_++] = c;
        return 1;
    }
    using Print::write;

    // Called by the shell after each answer.
    void flush() override
    {
        if (framed_ && sending_)
        {
            io_.write('*');
            io_.write(hexDigit(tx_sum_ >> 4));
            io_.write(hexDigit(tx_sum_ & 0x0F));
            io_.println();
            sending_ = false;
        }
        framed_ = next_framed_;
        io_.flush();
    }
};

#endif // CHECKSUM_STREAM_H

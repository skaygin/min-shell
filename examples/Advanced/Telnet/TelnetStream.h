/*
  Part of the MinShell example "Telnet": a Stream that sits between a network
  client (Ethernet or Wi-Fi) and the shell.

  The shell does not know about it. The class does three things:
    - it removes the option sequences a Telnet client sends (they start with
      the byte 255, "IAC"), so that they do not end up in the command line;
    - it collects the answer in a small buffer and sends it when the buffer is
      full and when the shell calls flush() at the end of an answer. Without it
      every character would travel in a network packet of its own;
    - after a new connection it hands the shell one NUL (0), which empties a
      half line the previous client may have left.
  Line ends need no code: a Telnet client sends CR LF or CR NUL, and the shell
  runs the line at the CR, ignores LF and empties the (empty) line at NUL.
*/
#ifndef TELNET_STREAM_H
#define TELNET_STREAM_H

#include <Arduino.h>
#include <Client.h>

#ifndef TELNET_TX_BUFFER
#define TELNET_TX_BUFFER 64 // bytes of RAM; a longer answer is sent in parts
#endif

class TelnetStream : public Stream
{
private:
    enum : uint8_t
    {
        TEXT,    // characters for the shell
        COMMAND, // after IAC: the command byte follows
        OPTION,  // after IAC WILL, WONT, DO or DONT: one option byte follows
        SUB,     // inside IAC SB ... IAC SE
        SUB_IAC  // IAC seen inside SB: SE ends it
    };
    enum : uint8_t
    {
        TELNET_SE = 240,
        TELNET_SB = 250,
        TELNET_WILL = 251,
        TELNET_DONT = 254,
        TELNET_IAC = 255
    };
    Client &client_;
    uint8_t state_ = TEXT;
    bool fresh_ = false; // a new connection: the shell gets one NUL first
    uint8_t tx_count_ = 0;
    uint8_t tx_[TELNET_TX_BUFFER];

    // Takes one received byte and returns the character the shell gets.
    int decode(uint8_t c)
    {
        switch (state_)
        {
        case TEXT:
            if (c != TELNET_IAC)
                return c;
            state_ = COMMAND;
            break;
        case COMMAND:
            if (c == TELNET_IAC) // IAC IAC is the data byte 255
            {
                state_ = TEXT;
                return c;
            }
            state_ = c == TELNET_SB ? SUB : (c >= TELNET_WILL && c <= TELNET_DONT) ? OPTION : TEXT;
            break;
        case SUB:
            if (c == TELNET_IAC)
                state_ = SUB_IAC;
            break;
        case SUB_IAC:
            state_ = c == TELNET_SE ? TEXT : SUB;
            break;
        default: // OPTION
            state_ = TEXT;
            break;
        }
        return '\n'; // ignored by the shell
    }

public:
    explicit TelnetStream(Client &client) : client_(client) {}

    // Call it when a new client has connected.
    void restart()
    {
        state_ = TEXT;
        tx_count_ = 0;
        fresh_ = true;
    }

    int available() override { return fresh_ ? 1 : client_.available(); }
    int peek() override { return -1; } // not used by the shell
    int read() override
    {
        if (fresh_)
        {
            fresh_ = false;
            return 0; // NUL: the shell drops what it has collected
        }
        int c = client_.read();
        return c < 0 ? c : decode(c);
    }

    size_t write(uint8_t c) override
    {
        tx_[tx_count_++] = c;
        if (tx_count_ == sizeof(tx_))
            flush();
        return 1;
    }
    using Print::write;

    // Called by the shell after each answer: sends what has been collected.
    // The client's own flush() is not called: on some cores it throws away
    // received data.
    void flush() override
    {
        if (tx_count_ && client_.connected())
            client_.write(tx_, tx_count_);
        tx_count_ = 0;
    }
};

#endif // TELNET_STREAM_H

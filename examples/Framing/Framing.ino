/*
  MinShell example: a framing of your own, here with a checksum.

  The default framing is made for a person at a terminal: a line ends with a
  carriage return and the answer ends with a new line and the prompt. When a
  program talks to the board over a noisy line, a frame with a checksum is
  safer. A framing decides how a command line and its answer are packed on the
  wire; the commands stay as they are.

  The framing of this sketch looks like the sentences of a GPS receiver:
    $<text>*<hh>
  <hh> is the XOR of all characters of <text>, as two hex digits. Everything
  before the $ is ignored. The answer is packed the same way and ends with a
  new line; there is no prompt.

  Open the serial monitor at 9600 baud with line ending "Carriage return" or
  "Both NL & CR". The sketch starts with the default framing:
    VER                 Framing 1.0
    FRAMING CHECKED     CHECKED        (the last answer in the old framing)
  From now on type frames:
    $VER*41             $Framing 1.0*57
    $LED ON*6C          $ON*01
    $LED ON*00          $ERR:Bad frame*65       (wrong checksum: nothing runs)
    $FOO*46             $ERR:Unknown command*70
    $FRAMING TEXT*65    $TEXT*1D       (the last answer in this framing)
    VER                 Framing 1.0

  Letters count as typed: the checksum of "led on" differs from "LED ON".
*/
#include <MinShell.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

// A framing is a class derived from ShellFraming. The shell calls
//   receive()    for every character that arrives,
//   beginSend()  before an answer, send() for each of its characters and
//   endSend()    after it.
// Everything the framing writes to "out" passes through send() as well.
class ChecksumFraming : public ShellFraming
{
private:
    enum : uint8_t
    {
        WAIT_START, // skipping characters until '$'
        IN_TEXT,    // collecting the command line until '*'
        CHECK_HIGH, // expecting the first checksum digit
        CHECK_LOW   // expecting the second checksum digit
    };
    uint8_t state_ = WAIT_START;
    uint8_t rx_sum_ = 0;   // XOR of the received text
    uint8_t rx_check_ = 0; // checksum digits received so far
    uint8_t tx_sum_ = 0;   // XOR of the sent text

    // '0'..'9', 'A'..'F', 'a'..'f' give 0..15; anything else gives 16 or more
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

public:
    // Characters of the command line are written to "in". Writing 0 empties
    // the line collected so far.
    int8_t receive(Print *in, char c) override
    {
        if (c == '$') // a start character always begins a new frame
        {
            in->write((uint8_t)0);
            rx_sum_ = 0;
            state_ = IN_TEXT;
            return SHELL_FRAME_NOT_RECEIVED;
        }
        switch (state_)
        {
        case IN_TEXT:
            if (c == '*')
                state_ = CHECK_HIGH;
            else
            {
                rx_sum_ ^= c;
                in->write(c);
            }
            break;
        case CHECK_HIGH:
            rx_check_ = hexValue(c);
            state_ = rx_check_ < 16 ? CHECK_LOW : WAIT_START;
            if (state_ == WAIT_START)
                return SHELL_BAD_FRAME_RECEIVED; // answered with ERR:Bad frame
            break;
        case CHECK_LOW:
            state_ = WAIT_START;
            if (hexValue(c) < 16 && (uint8_t)((rx_check_ << 4) | hexValue(c)) == rx_sum_)
                return SHELL_FRAME_RECEIVED; // the shell runs the line
            return SHELL_BAD_FRAME_RECEIVED;
        default: // WAIT_START: line ends and noise between frames
            break;
        }
        return SHELL_FRAME_NOT_RECEIVED;
    }

    void beginSend(Print *out) override
    {
        out->write('$');
        tx_sum_ = 0; // after the '$', which went through send() too
    }

    void send(Print *out, char c) override
    {
        tx_sum_ ^= c;
        out->write(c);
    }

    void endSend(Print *out) override
    {
        uint8_t sum = tx_sum_; // the trailer below changes tx_sum_
        out->write('*');
        out->write(hexDigit(sum >> 4));
        out->write(hexDigit(sum & 0x0F));
        out->println();
    }
};

ChecksumFraming checksumFraming;

SHELL_COMMAND_HANDLER(VER, request, response, "Prints the version.")
{
    response.print(F("Framing 1.0"));
    return SHELL_RESPONSE_OK;
}

const char STATES[] PROGMEM = "OFF|ON";

SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    ArgumentReader::printEnum(response, on, STATES);
    return SHELL_RESPONSE_OK;
}

const char FRAMINGS[] PROGMEM = "TEXT|CHECKED";

// The new framing starts after the answer to this command, so the answer
// still arrives the way the command was sent.
SHELL_COMMAND_HANDLER(FRAMING, request, response, "Selects the framing. <TEXT|CHECKED>")
{
    uint8_t framing;
    if (request.readEnum(&framing, FRAMINGS) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    Shell.setFraming(framing ? &checksumFraming : 0); // 0 is the default framing
    ArgumentReader::printEnum(response, framing, FRAMINGS);
    return SHELL_RESPONSE_OK;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(LED),
    SHELL_COMMAND(FRAMING),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

/*
  MinShell example: try out an I2C chip from the serial monitor.

  When a new chip is wired up, its registers can be read and written by hand
  before any driver code exists. Connect the chip to the board's I2C pins
  (SDA, SCL), open the serial monitor at 9600 baud with line ending
  "Carriage return" or "Both NL & CR", and type:
    SCAN              lists the addresses that answer
    REG 0x68 0x75     reads register 0x75 of the chip at address 0x68
    REG 0x68 0x6B 0   writes 0 to register 0x6B
    HELP              lists the commands

  Numbers can be decimal, hex (0x68), binary (0b1101000) or octal (0o150).

  Once the chip does what you want, turn the sequence you found into a command
  of its own, next to REG, and it stays available in the finished firmware.
*/
#include <Wire.h>
#include <MinShell.h>

static void printHexByte(Print &out, uint8_t value)
{
    out.print(F("0x"));
    if (value < 16)
        out.write('0');
    out.print(value, HEX);
}

SHELL_COMMAND_HANDLER(SCAN, request, response, "Lists the I2C addresses that answer.")
{
    for (uint8_t addr = 0x08; addr <= 0x77; addr++)
    {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0)
        {
            printHexByte(response, addr);
            response.write(' ');
        }
    }
    return SHELL_RESPONSE_OK;
}

SHELL_COMMAND_HANDLER(REG, request, response, "Reads or writes a chip register. <addr> <reg> [<value>]")
{
    uint8_t addr, reg, value;
    if (request.readInt(&addr, 0, 127) <= 0) // required, 7-bit address
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    if (request.readInt(&reg) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    int8_t got = request.readInt(&value); // optional: missing means read
    if (got < 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;

    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (got > 0)
        Wire.write(value);
    // a read keeps the bus (no stop) between the register number and the data
    if (Wire.endTransmission(got > 0) != 0)
        return SHELL_RESPONSE_ERR_COMMUNICATION_FAULT; // prints "ERR:Communication fault"
    if (got == 0)
    {
        if (Wire.requestFrom((int)addr, 1) != 1)
            return SHELL_RESPONSE_ERR_COMMUNICATION_FAULT;
        value = Wire.read();
    }
    printHexByte(response, value);
    return SHELL_RESPONSE_OK;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(SCAN),
    SHELL_COMMAND(REG),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

void setup()
{
    Wire.begin();
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

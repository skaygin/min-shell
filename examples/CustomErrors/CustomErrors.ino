/*
  MinShell example: how a command reports an error.

  A handler returns SHELL_RESPONSE_OK, one of the built-in error codes, or a
  negative number of its own. The shell turns the return value into one line
  that starts with "ERR:", so a program on the other end only has to look at
  the start of the answer.

  The example pretends to be a small valve controller. Open the serial monitor
  at 9600 baud with line ending "Carriage return" or "Both NL & CR" and type:
    FLOW 10       ERR:Illegal state            (the valve is closed)
    VALVE OPEN    OPEN
    FLOW 10       10
    FLOW 500      ERR:Custom-Error-1           (our own code: flow too high)
    FLOW          ERR:Bad or missing argument
    VALVE CLOSE   CLOSE
    WAIT 2000     ERR:Operation timed out      (after 2 seconds)
    WAIT 2000     LOW                          (when pin 2 is connected to GND)
    HELP          lists the commands

  Built-in codes and their texts:
    SHELL_RESPONSE_ERR_BAD_ARGUMENT         ERR:Bad or missing argument
    SHELL_RESPONSE_ERR_TIMEOUT              ERR:Operation timed out
    SHELL_RESPONSE_ERR_ILLEGAL_STATE        ERR:Illegal state
    SHELL_RESPONSE_ERR_IO_ERROR             ERR:I/O error
    SHELL_RESPONSE_ERR_COMMUNICATION_FAULT  ERR:Communication fault
    SHELL_RESPONSE_ERR_ILLEGAL_OPERATION    ERR:Illegal operation
*/
#include <MinShell.h>

// Our own error codes are negative numbers. -1 is answered with
// "ERR:Custom-Error-1", -2 with "ERR:Custom-Error-2" and so on. The texts are
// not stored on the board; list the numbers in the documentation of your device.
const int8_t ERR_FLOW_TOO_HIGH = -1;

const uint8_t SENSOR_PIN = 2; // input with pull-up; connect it to GND for WAIT
const uint16_t MAX_FLOW = 100;

static bool valveOpen = false;

const char VALVE_STATES[] PROGMEM = "CLOSE|OPEN";

SHELL_COMMAND_HANDLER(VALVE, request, response, "Opens or closes the valve. [CLOSE|OPEN]")
{
    uint8_t state = valveOpen;
    if (request.readEnum(&state, VALVE_STATES) < 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    valveOpen = state;
    ArgumentReader::printEnum(response, state, VALVE_STATES);
    return SHELL_RESPONSE_OK;
}

SHELL_COMMAND_HANDLER(FLOW, request, response, "Sets the flow. <0..100>, valve must be open")
{
    uint16_t flow;
    if (request.readInt(&flow) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    if (!valveOpen)
        return SHELL_RESPONSE_ERR_ILLEGAL_STATE; // right command, wrong moment
    if (flow > MAX_FLOW)
        return ERR_FLOW_TOO_HIGH; // an error only this device has
    response.print(flow);
    return SHELL_RESPONSE_OK;
}

// A command may take its time, but nothing else runs meanwhile: keep waits short.
SHELL_COMMAND_HANDLER(WAIT, request, response, "Waits until pin 2 is low. <timeout in ms, up to 10000>")
{
    uint16_t timeout;
    if (request.readInt(&timeout, 0, 10000) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    uint32_t start = millis();
    while (digitalRead(SENSOR_PIN) == HIGH)
    {
        if (millis() - start >= timeout)
            return SHELL_RESPONSE_ERR_TIMEOUT;
    }
    response.print(F("LOW"));
    return SHELL_RESPONSE_OK;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(VALVE),
    SHELL_COMMAND(FLOW),
    SHELL_COMMAND(WAIT),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

void setup()
{
    pinMode(SENSOR_PIN, INPUT_PULLUP);
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

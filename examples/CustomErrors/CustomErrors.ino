/*
  MinShell example: how a command reports an error.

  A handler returns SHELL_OK, one of the built-in error codes, or a
  negative number of its own. The shell turns the return value into one line
  that starts with "ERR" and a code, so a program on the other end only has to look at
  the start of the answer.

  The example pretends to be a small valve controller.

  Wiring: none. For the second WAIT, a wire from pin 4 to GND.

  Serial monitor: 9600 baud, line ending "Carriage return" or "Both NL & CR".
    FLOW 10       ERR_03:Illegal state             (the valve is closed)
    VALVE OPEN    OPEN
    FLOW 10       10
    FLOW 500      ERR-1                            (our own code: flow too high)
    FLOW          ERR_01:Bad or missing argument
    VALVE CLOSE   CLOSE
    WAIT 2000     ERR_02:Operation timed out       (after 2 seconds)
    WAIT 2000     LOW                              (when pin 4 is connected to GND)
    HELP          lists the commands

  Built-in codes and their texts:
    SHELL_ERR_BAD_ARGUMENT       ERR_01:Bad or missing argument
    SHELL_ERR_TIMEOUT            ERR_02:Operation timed out
    SHELL_ERR_ILLEGAL_STATE      ERR_03:Illegal state
    SHELL_ERR_IO                 ERR_04:I/O error
    SHELL_ERR_COMMUNICATION      ERR_05:Communication fault
    SHELL_ERR_ILLEGAL_OPERATION  ERR_06:Illegal operation
*/
#include <MinShell.h>

// Our own error codes are negative numbers. -1 is answered with
// "ERR-1", -2 with "ERR-2" and so on. They have no text;
// list the numbers in the documentation of your device.
const int8_t ERR_FLOW_TOO_HIGH = -1;

const uint8_t SENSOR_PIN = 4; // input with pull-up; connect it to GND for WAIT
const uint16_t MAX_FLOW = 100;

bool valve_open = false;

const char VALVE_STATES[] PROGMEM = "CLOSE|OPEN";

SHELL_COMMAND_HANDLER(VALVE, request, response, "Opens or closes the valve. [CLOSE|OPEN]")
{
    uint8_t state = valve_open;
    if (request.readEnum(&state, VALVE_STATES) < 0)
        return SHELL_ERR_BAD_ARGUMENT;
    valve_open = state;
    shellPrintEnum(response, state, VALVE_STATES);
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(FLOW, request, response, "Sets the flow. <0..100>, valve must be open")
{
    uint16_t flow;
    if (request.readInt(&flow) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    if (!valve_open)
        return SHELL_ERR_ILLEGAL_STATE; // right command, wrong moment
    if (flow > MAX_FLOW)
        return ERR_FLOW_TOO_HIGH; // an error only this device has
    response.print(flow);
    return SHELL_OK;
}

// A command may take its time, but nothing else runs meanwhile: keep waits short.
SHELL_COMMAND_HANDLER(WAIT, request, response, "Waits until pin 4 is low. <timeout in ms, up to 10000>")
{
    uint16_t timeout;
    if (request.readInt(&timeout, 0, 10000) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    uint32_t start = millis();
    while (digitalRead(SENSOR_PIN) == HIGH)
    {
        if (millis() - start >= timeout)
            return SHELL_ERR_TIMEOUT;
    }
    response.print(F("LOW"));
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(VALVE),
    SHELL_COMMAND(FLOW),
    SHELL_COMMAND(WAIT),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    pinMode(SENSOR_PIN, INPUT_PULLUP);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

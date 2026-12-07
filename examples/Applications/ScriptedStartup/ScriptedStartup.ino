/*
  MinShell example: the sketch runs command lines itself.

  A command does not have to come from a port. The sketch can run a command
  line too, so start-up settings and a push button use the same code as the
  serial monitor. Shell.exec(line, out) runs the line and writes the complete
  answer to out: the output or the ERR answer, a line end and the prompt.

  The shell prints nothing at start-up by itself, not even a prompt. This
  sketch prints a welcome message and the first prompt by running its VER
  command in setup(), then runs BLINK 2 and LED ON as start-up settings. A push
  button runs BLINK 3.

  Wiring: a push button between pin 4 and GND (or touch a wire from pin 4 to
  GND).

  Serial monitor: 9600 baud, line ending "Carriage return" or "Both NL & CR".
  After a reset it shows:
    Scripted start-up 1.0
    >2
    >ON
    >
  Then type:
    BLINK 5       blinks the LED 5 times and prints 5
    LED OFF       OFF
    VER           Scripted start-up 1.0
    HELP          lists the commands
*/
#include <MinShell.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

const uint8_t BUTTON_PIN = 4; // push button to GND

const char STATES[] PROGMEM = "OFF|ON";

SHELL_COMMAND_HANDLER(VER, request, response, "Prints the version.")
{
    response.print(F("Scripted start-up 1.0"));
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    shellPrintEnum(response, on, STATES);
    return SHELL_OK;
}

// Leaves the LED off.
SHELL_COMMAND_HANDLER(BLINK, request, response, "Blinks the built-in LED. <count, 1 to 20>")
{
    uint8_t count;
    if (request.readInt(&count, 1, 20) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    for (uint8_t i = 0; i < count; i++)
    {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(150);
        digitalWrite(LED_BUILTIN, LOW);
        delay(150);
    }
    response.print(count);
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(LED),
    SHELL_COMMAND(BLINK),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);

    // Welcome message: exec writes the complete answer, as if the line had
    // been typed, so the text is followed by a line end and the first prompt.
    // Without a command for it, Serial.println(F("Welcome")) followed by
    // Serial.print('>') does the same.
    Shell.exec(F("VER"), Serial);
    Shell.exec(F("BLINK 2"), Serial);

    // A line in RAM works too, for example one read from EEPROM. exec changes
    // it while reading the arguments.
    char line[] = "LED ON";
    Shell.exec(line, Serial);
}

void loop()
{
    Shell.tick();

    // The button does what typing BLINK 3 does. exec shares the line buffer
    // with the ports: a line that is half typed at this moment is dropped.
    static bool was_pressed = false;
    bool pressed = digitalRead(BUTTON_PIN) == LOW;
    if (pressed && !was_pressed)
        Shell.exec(F("BLINK 3"), Serial);
    was_pressed = pressed;
    delay(10); // rides out the bouncing of the button contacts
}

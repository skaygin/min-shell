// Shell core with a single command that writes its answer with the formatter.
#include <Arduino.h>
#include <MinShellCore.h>
#include <MinShellFormatter.h>

// volatile: the compiler must not know the format and the values
volatile uint8_t format = SHELL_FORMAT_TXT;
volatile uint16_t status = 0x0040;
volatile int16_t count = 123;
volatile bool on = true;

SHELL_COMMAND_HANDLER(STAT, request, response, "Prints the status.")
{
    Output.begin(response, format);
    Output.beginObject();
    Output.beginMember(F("status"));
    Output.write((uint16_t)status, HEX);
    Output.beginMember(F("output"));
    Output.write(on ? F("ON") : F("OFF"));
    Output.beginMember(F("count"));
    Output.write((int16_t)count);
    Output.endObject();
    return 0;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(STAT),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}
void loop() { Shell.tick(); }

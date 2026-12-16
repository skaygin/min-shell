/*
  MinShell example: one answer, four formats.

  A handler normally prints its answer itself. When the same answer has to suit
  a person today and a program or a spreadsheet tomorrow, the optional
  formatter helps: the handler says what the answer contains (values, objects
  with named members, arrays) and the format decides how it is printed.

    #include <MinShellFormatter.h>      brings the object ShellOutput

  The formats:
    TXT     {name:value,...}            short and readable (the default)
    JSON    {"name":value,...}          for a program
    TAB     values, tab between them    for a spreadsheet; every object is a row
    CSV     values, comma between them  the same with commas

  Wiring: none. SAMPLE reads the analog input A0. With nothing connected
  the values are arbitrary; a classic ESP32 may read 0 every time.

  Serial monitor: 9600 baud, line ending "Carriage return" or "Both NL & CR".
    STAT            {id:0x2A01,uptime:12,led:"OFF"}
    SAMPLE          [{sample:0,value:312},{sample:1,value:298}, ...]
    FORMAT JSON     JSON
    STAT            {"id":"0x2A01","uptime":12,"led":"OFF"}
    SAMPLE          [{"sample":0,"value":312},{"sample":1,"value":298}, ...]
    FORMAT CSV      CSV
    STAT            0x2A01,12,OFF
    SAMPLE          0,312
                    1,298
                    ...
    FORMAT          CSV                 (without argument: the current format)

  The formatter checks nothing: every beginObject needs its endObject, and a
  member name is followed by exactly one value, object or array. It costs
  706 bytes of flash and 9 bytes of RAM on an Uno, compared with the shell
  with one command, and nothing in a sketch that does not include it.
*/
#include <MinShell.h>
#include <MinShellFormatter.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

const uint16_t DEVICE_ID = 0x2A01;
const uint8_t SAMPLES = 4;

// The words are in the order of SHELL_FORMAT_TXT, _JSON, _TAB, _CSV (0 to 3),
// so the index that readEnum gives is the format.
const char FORMATS[] PROGMEM = "TXT|JSON|TAB|CSV";
uint8_t format = SHELL_FORMAT_TXT;

SHELL_COMMAND_HANDLER(FORMAT, request, response, "Selects the output format. [TXT|JSON|TAB|CSV]")
{
    if (request.readEnum(&format, FORMATS) < 0)
        return SHELL_ERR_BAD_ARGUMENT;
    shellPrintEnum(response, format, FORMATS);
    return SHELL_OK;
}

// One object with three members.
SHELL_COMMAND_HANDLER(STAT, request, response, "Prints the status.")
{
    ShellOutput.begin(response, format);
    ShellOutput.beginObject();
    ShellOutput.beginMember(F("id"));
    ShellOutput.write(DEVICE_ID, HEX); // 0x and four digits, because the type has two bytes
    ShellOutput.beginMember(F("uptime"));
    ShellOutput.write(millis() / 1000);
    ShellOutput.beginMember(F("led"));
    ShellOutput.write(digitalRead(LED_BUILTIN) ? F("ON") : F("OFF"));
    ShellOutput.endObject();
    return SHELL_OK;
}

// An array of objects: a list in TXT and JSON, a table in TAB and CSV.
SHELL_COMMAND_HANDLER(SAMPLE, request, response, "Reads the analog input A0 four times.")
{
    ShellOutput.begin(response, format);
    ShellOutput.beginArray();
    for (uint8_t i = 0; i < SAMPLES; i++)
    {
        ShellOutput.beginObject();
        ShellOutput.beginMember(F("sample"));
        ShellOutput.write(i);
        ShellOutput.beginMember(F("value"));
        ShellOutput.write(analogRead(A0));
        ShellOutput.endObject();
    }
    ShellOutput.endArray();
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(FORMAT),
    SHELL_COMMAND(STAT),
    SHELL_COMMAND(SAMPLE),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    pinMode(LED_BUILTIN, OUTPUT);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

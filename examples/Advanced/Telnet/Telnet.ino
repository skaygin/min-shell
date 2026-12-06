/*
  MinShell example: the shell over the network, with a Telnet client.

  Any Stream can be an endpoint, and a network client is a Stream. The sketch
  listens on TCP port 23 and gives the connection to the shell through a small
  Stream of its own (TelnetStream.h), which removes Telnet option bytes and
  sends each answer in one piece. The library itself has no network code.

  The same sketch builds for two kinds of boards:
    - ESP32: Wi-Fi. Set WIFI_SSID and WIFI_PASSWORD below.
    - other boards (Uno, Mega): an Ethernet shield with a W5100, W5200 or
      W5500 chip and the Arduino "Ethernet" library. Set MAC and IP below.

  The serial port stays an endpoint: 9600 baud, line ending "Carriage return"
  or "Both NL & CR". The sketch prints its IP address there at start. Then
  connect with a Telnet client (PuTTY: connection type Telnet, port 23):
    UPTIME        seconds since start
    ECHO hello    prints the text back
    HELP          lists the commands
    QUIT          closes the Telnet session

  Not yet run on a board: the sketch is compiled for Uno, Mega and ESP32, and
  TelnetStream.h is tested on the desktop, but no real connection was made.

  Things to know:
  - No password and no encryption: everybody on the network can run the
    commands. Use it on a network you trust; the Login example shows how to
    put commands behind a password (which Telnet sends as plain text).
  - One session. A new connection closes the one before it.
  - The sketch does not echo. If you do not see what you type, switch on
    local echo in the Telnet client.
  - All endpoints share one line buffer, so send one command at a time: lines
    typed on the serial port and over Telnet at the same moment get mixed.
*/
#include <MinShell.h>
#include "TelnetStream.h"

// The only part that depends on the board. Below it the sketch uses the
// names NetServer and NetClient.
#if defined(ARDUINO_ARCH_ESP32)
#include <WiFi.h>
typedef WiFiServer NetServer;
typedef WiFiClient NetClient;
const char WIFI_SSID[] = "your-network";
const char WIFI_PASSWORD[] = "your-password";
#else
#include <SPI.h>
#include <Ethernet.h>
typedef EthernetServer NetServer;
typedef EthernetClient NetClient;
byte MAC[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED}; // any address not used on your network
const IPAddress IP(192, 168, 1, 177);              // a free address of your network
#endif

NetServer server(23);
NetClient client;             // the Telnet session; not connected at start
TelnetStream telnet(client);  // the endpoint the shell reads and answers
bool quit_requested = false;

SHELL_COMMAND_HANDLER(UPTIME, request, response, "Prints the seconds since start.")
{
    response.print(millis() / 1000);
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(ECHO, request, response, "Prints the text back. <text>")
{
    char *text;
    if (request.readToEnd(&text) <= 0) // the rest of the line, spaces included
        return SHELL_ERR_BAD_ARGUMENT;
    response.print(text);
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(QUIT, request, response, "Closes the Telnet session.")
{
    // The command works only where it makes sense: on the Telnet endpoint.
    if (Shell.requestingEndpoint() != &telnet)
        return SHELL_ERR_ILLEGAL_OPERATION;
    response.print(F("Bye"));
    quit_requested = true; // closed in loop(), after the answer has been sent
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(UPTIME),
    SHELL_COMMAND(ECHO),
    SHELL_COMMAND(HELP),
    SHELL_COMMAND(QUIT),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
#if defined(ARDUINO_ARCH_ESP32)
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) // waits until the network is there
        delay(250);
    Serial.println(WiFi.localIP());
#else
    Ethernet.begin(MAC, IP); // fixed address: DHCP would cost several KB of flash
    Serial.println(Ethernet.localIP());
#endif
    server.begin();

    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
    Shell.addEndpoint(telnet); // added once; without a client it has nothing to read
}

void loop()
{
    NetClient incoming = server.accept();
    if (incoming)
    {
        client.stop(); // one session: the newest connection wins
        client = incoming;
        telnet.restart();
        telnet.print(F("MinShell Telnet example\r\n>"));
        telnet.flush();
    }

    Shell.tick();

    if (quit_requested)
    {
        quit_requested = false;
        client.stop();
    }
}

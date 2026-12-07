/*
  MinShell example: the shell in a web page (ESP32 only).

  The sketch serves one page, a small terminal written in JavaScript (page.h).
  Each line typed there is sent to the sketch, which runs it with Shell.exec()
  and returns the answer. The shell writes the answer into the HTTP response
  in pieces; the whole answer is never held in RAM.

      GET  /       the page
      POST /cmd    body: one command line; answer: what the shell prints

  Shell.exec() takes any Print as its output, so no endpoint is needed for the
  web side. The serial port is an endpoint as usual.

  Set WIFI_SSID and WIFI_PASSWORD below. Open the serial monitor at 9600 baud
  (line ending "Carriage return" or "Both NL & CR"): the sketch prints its IP
  address at start. Open http://<that address>/ in a browser and type:
    LED ON        switches the LED
    UPTIME        seconds since start
    ECHO hello    prints the text back
    HELP          lists the commands

  Not yet run on a board: the sketch is compiled for ESP32, but the page has
  not been opened in a browser.

  Things to know:
  - No password and no encryption: everybody on the network can run the
    commands. Use it on a network you trust.
  - POST /cmd is refused without the header "X-MinShell". The page sends it.
    A page from another web site, open in a browser on the same network,
    cannot: the browser first asks the board for permission to send such a
    header, and the sketch never gives it. Without the check any web page
    could run commands on the board.
  - The web side uses the WebServer library of the ESP32 core, which uses the
    heap. MinShell itself does not.
  - A program can use POST /cmd as well, for example:
    curl -d "UPTIME" -H "Content-Type: text/plain" -H "X-MinShell: 1" http://<address>/cmd
*/
#include <MinShell.h>

#if !defined(ARDUINO_ARCH_ESP32)
#error "This example needs an ESP32: it uses Wi-Fi and the WebServer library of the ESP32 core."
#endif

#include <WiFi.h>
#include <WebServer.h>
#include "page.h"

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

const char WIFI_SSID[] = "your-network";
const char WIFI_PASSWORD[] = "your-password";

WebServer server(80);

// Where the shell prints the answer of a web command: collects the characters
// and passes them to the web server as parts ("chunks") of the response.
class ResponseWriter : public Print
{
private:
    uint8_t count_ = 0;
    char buffer_[64];

public:
    size_t write(uint8_t c) override
    {
        buffer_[count_++] = c;
        if (count_ == sizeof(buffer_))
            send();
        return 1;
    }
    using Print::write;
    void send()
    {
        if (count_)
            server.sendContent(buffer_, count_);
        count_ = 0;
    }
};

const char STATES[] PROGMEM = "OFF|ON";

SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    shellPrintEnum(response, on, STATES);
    return SHELL_OK;
}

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

SHELL_COMMANDS(commands){
    SHELL_COMMAND(LED),
    SHELL_COMMAND(UPTIME),
    SHELL_COMMAND(ECHO),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void handlePage()
{
    server.send_P(200, "text/html", PAGE);
}

void handleCommand()
{
    if (!server.hasHeader("X-MinShell")) // not sent by our page: see "Things to know"
    {
        server.send(403, "text/plain", "Forbidden");
        return;
    }
    // The body of a POST that is not a form arrives as the argument "plain".
    String body = server.arg("plain");
    if (body.length() > SHELL_MAX_COMMAND_LEN)
    {
        server.send(413, "text/plain", "ERR_09:Command too long\r\n>");
        return;
    }
    char line[SHELL_MAX_COMMAND_LEN + 1]; // exec() changes the line, so it gets a copy
    memcpy(line, body.c_str(), body.length() + 1);

    // Length not known in advance: the server sends the answer in chunks.
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/plain", "");
    ResponseWriter writer;
    Shell.exec(line, writer); // output or ERR answer, line end and prompt
    writer.send();
    server.sendContent(""); // ends the response
}

void setup()
{
    Serial.begin(9600);
    pinMode(LED_BUILTIN, OUTPUT);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) // waits until the network is there
        delay(250);
    Serial.println(WiFi.localIP());

    server.on("/", HTTP_GET, handlePage);
    server.on("/cmd", HTTP_POST, handleCommand);
    static const char *HEADERS[] = {"X-MinShell"}; // the server keeps only the headers named here
    server.collectHeaders(HEADERS, 1);
    server.begin();

    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    server.handleClient();
    Shell.tick();
}

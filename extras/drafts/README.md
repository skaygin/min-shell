# Drafts

Sketches that are not offered as examples yet. A draft compiles (it is built in CI with the
examples) but has **not been run on a board**. It may change, or be removed, in any version.
Once a draft has run on a board it moves to `examples/`.

The Arduino IDE lists only the sketches under `examples/`. To try a draft, open its `.ino`
file from this folder.

| Draft | What it does | Boards |
|---|---|---|
| [Telnet](Telnet/Telnet.ino) | The shell on TCP port 23, through a `Stream` of the sketch's own (`TelnetStream.h`) | Uno or Mega with an Ethernet shield (Arduino `Ethernet` library); ESP32 over Wi-Fi |
| [WebConsole](WebConsole/WebConsole.ino) | A terminal in a web page; each line is run with `Shell.exec`, which writes the answer into the HTTP response | ESP32 |

Both are without password and without encryption: for a network you trust.

## Known faults

**Telnet**
- A connection that the other side closed is not noticed.
- With wrong Wi-Fi credentials the sketch waits for ever and prints nothing.

**WebConsole**
- The check that keeps other web sites from sending commands (the `X-MinShell` header) is
  compiled only; it has not been tried in a browser.
- With wrong Wi-Fi credentials the sketch waits for ever and prints nothing.

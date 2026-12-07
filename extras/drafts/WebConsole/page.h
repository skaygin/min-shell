/*
  Part of the MinShell example "WebConsole": the web page, kept in flash.

  The page is a small terminal. Enter sends the typed line to the sketch as
  POST /cmd and appends the answer, prompt included, to the output. The arrow
  keys up and down bring back earlier lines.
*/
#ifndef WEB_CONSOLE_PAGE_H
#define WEB_CONSOLE_PAGE_H

#include <Arduino.h>

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MinShell</title>
<style>
body{background:#111;color:#ddd;font:14px monospace;margin:1em}
#out{white-space:pre-wrap;word-break:break-all}
#in{background:#111;color:#ddd;font:inherit;border:0;outline:0;padding:0;width:70%}
</style>
</head>
<body>
<span id="out">&gt;</span><input id="in" autofocus autocapitalize="off" autocomplete="off" spellcheck="false">
<script>
var out = document.getElementById('out'), line = document.getElementById('in');
var past = [], pos = 0;
function show(text) {
  out.textContent += text.replace(/\r/g, '');
  window.scrollTo(0, document.body.scrollHeight);
}
line.onkeydown = function (e) {
  if (e.key == 'Enter') {
    var cmd = line.value;
    line.value = '';
    if (cmd) past.push(cmd);
    pos = past.length;
    show(cmd + '\n');
    fetch('/cmd', {method: 'POST', headers: {'Content-Type': 'text/plain', 'X-MinShell': '1'}, body: cmd})
      .then(function (r) { return r.text(); })
      .then(show)
      .catch(function () { show('(no answer)\n>'); });
  } else if (e.key == 'ArrowUp' && pos > 0) {
    line.value = past[--pos];
    e.preventDefault();
  } else if (e.key == 'ArrowDown' && pos < past.length) {
    line.value = past[++pos] || '';
  }
};
document.onclick = function () { line.focus(); };
</script>
</body>
</html>
)HTML";

#endif // WEB_CONSOLE_PAGE_H

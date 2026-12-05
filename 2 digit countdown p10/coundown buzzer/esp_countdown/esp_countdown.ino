#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================================================================
// ESP8266 controller - 2 digit P10 countdown (hardware UART0 only)
// ================================================================
// Wiring:
//   ESP8266 TX0 / GPIO1  --->  Arduino UNO RX / D0
//   GND                  --->  GND
//
// Do NOT print debug text to Serial: everything on UART0 goes to the UNO.
//
// Commands sent to UNO:  SET,n   BUZ,s   START   HOLD   RESET
// ================================================================

static const char     AP_SSID[]     = "DTTIMER";
static const char     AP_PASSWORD[] = "12345678";
static const uint32_t LINK_BAUD     = 9600UL;
static const uint32_t MAX_VALUE     = 99UL;
static const uint32_t MAX_BUZZ_SEC  = 60UL;

ESP8266WebServer server(80);

uint32_t lastSetValue = 0UL;    // 00 on power up
uint32_t lastBuzzSec  = 3UL;    // default 3 sec

void sendUnoCommand(const String &command)
{
  Serial.println(command);
  Serial.flush();
}

void redirectHome()
{
  server.sendHeader(F("Location"), F("/"), true);
  server.send(303, F("text/plain"), "");
}

bool readNumber(const char *name, uint32_t maxValue, uint32_t &out)
{
  if (!server.hasArg(name)) return false;

  String value = server.arg(name);
  value.trim();
  if (!value.length()) return false;

  char *endPtr = nullptr;
  unsigned long parsed = strtoul(value.c_str(), &endPtr, 10);
  if (endPtr == value.c_str() || *endPtr != '\0') return false;
  if (parsed > maxValue) parsed = maxValue;

  out = (uint32_t)parsed;
  return true;
}

const char PAGE_HEAD[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Digitech Countdown</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0c1320;color:#fff;font-family:Arial,Helvetica,sans-serif}main{max-width:480px;margin:auto;padding:18px}.card{background:#162234;border:1px solid #2b405a;border-radius:18px;padding:20px}h1{margin:0 0 8px;font-size:28px}.sub{color:#9dafc4;font-size:13px;line-height:1.5;margin-bottom:18px}label{display:block;font-size:13px;color:#bdc9d7;text-align:center;font-weight:bold;margin-top:12px}input{width:100%;margin-top:8px;padding:16px 4px;border:1px solid #405976;border-radius:10px;background:#0b1523;color:#fff;text-align:center;font-size:32px;font-weight:bold}.set{width:100%;margin-top:15px;padding:14px;border:0;border-radius:10px;background:#176db0;color:#fff;font-size:15px;font-weight:bold}.buttons{display:grid;grid-template-columns:repeat(3,1fr);gap:9px;margin-top:12px}.buttons a{display:block;text-decoration:none;text-align:center;padding:16px 8px;border-radius:10px;color:#fff;font-weight:bold}.start{background:#197449}.hold{background:#80591e}.reset{background:#394b60}.info{margin-top:18px;text-align:center;color:#91a3b8;font-size:12px;line-height:1.6}
</style>
</head>
<body><main><div class="card"><h1>Countdown Timer</h1>
<div class="sub">Mfd by: Infra Digitech Pvt Ltd . http://infra-digitech.com</div>
<form action="/set" method="get">
)HTML";

const char PAGE_TAIL[] PROGMEM = R"HTML(
<button class="set" type="submit">SET</button></form>
<div class="buttons">
<a class="start" href="/start">START</a>
<a class="hold" href="/hold">HOLD</a>
<a class="reset" href="/reset">RESET</a>
</div>
<div class="info">Wi-Fi: <b>DigitechTimer</b> &nbsp; Password: <b>DIGITECH123</b><br>Open <b>192.168.4.1</b></div>
</div></main></body></html>
)HTML";

void handleRoot()
{
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, F("text/html; charset=utf-8"), "");
  server.sendContent_P(PAGE_HEAD);

  String s;
  s.reserve(450);
  s += F("<label>Count (0 - 99)<input name='n' type='number' inputmode='numeric' min='0' max='99' value='");
  s += lastSetValue;
  s += F("'></label>");
  s += F("<label>Buzzer time in sec (0 = off, max 60)<input name='b' type='number' inputmode='numeric' min='0' max='60' value='");
  s += lastBuzzSec;
  s += F("'></label>");
  server.sendContent(s);

  server.sendContent_P(PAGE_TAIL);
  server.sendContent("");
}

void handleSet()
{
  uint32_t value = 0;
  uint32_t buzz  = 0;

  // buzzer time first, then the count
  if (readNumber("b", MAX_BUZZ_SEC, buzz))
  {
    lastBuzzSec = buzz;
    sendUnoCommand(String(F("BUZ,")) + buzz);
  }

  if (readNumber("n", MAX_VALUE, value))
  {
    lastSetValue = value;
    sendUnoCommand(String(F("SET,")) + value);
  }

  redirectHome();
}

void handleStart()
{
  sendUnoCommand(F("START"));
  redirectHome();
}

void handleHold()
{
  sendUnoCommand(F("HOLD"));
  redirectHome();
}

void handleReset()
{
  sendUnoCommand(F("RESET"));
  redirectHome();
}

void setup()
{
  Serial.begin(LINK_BAUD);
  Serial.setDebugOutput(false);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  server.on("/",      HTTP_GET, handleRoot);
  server.on("/set",   HTTP_GET, handleSet);
  server.on("/start", HTTP_GET, handleStart);
  server.on("/hold",  HTTP_GET, handleHold);
  server.on("/reset", HTTP_GET, handleReset);
  server.onNotFound([]() {
    server.sendHeader(F("Location"), F("/"), true);
    server.send(302, F("text/plain"), "");
  });
  server.begin();
}

void loop()
{
  server.handleClient();
  yield();
}

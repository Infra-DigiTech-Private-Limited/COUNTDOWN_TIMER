#include <Arduino.h>
#include <DMD2.h>
#include <fonts/Arial_Black_16.h>
#include <stdlib.h>
#include <string.h>

// ================================================================
// Arduino UNO + ONE P10 PANEL (32 x 16)
// 2 DIGIT COUNTDOWN TIMER
// Buzzer rings ONLY when countdown reaches 00.
// Buzzer duration (seconds) is set from the ESP8266 web page.
// ================================================================

// ---------------- HARDWARE ----------------
static const uint8_t PANELS_WIDE = 1;
static const uint8_t PANELS_HIGH = 1;

static const uint8_t BUZZER_PIN = 2;
static const bool BUZZER_ACTIVE_HIGH = true;   // HIGH = buzzer ON

static const uint32_t LINK_BAUD = 9600UL;

// ---------------- TIMING ----------------
static const uint32_t TICK_MS = 1000UL;
static const uint32_t BLINK_MS = 400UL;

static const uint8_t MAX_VALUE = 99;
static const uint8_t MAX_BUZZ_SEC = 60;

// ---------------- DISPLAY ----------------
SPIDMD dmd(PANELS_WIDE, PANELS_HIGH);

static const uint8_t PANEL_W = 32;
static const uint8_t PANEL_H = 16;

static const uint8_t DIGIT_GAP = 4;
static const int8_t DIGIT_Y = 1;

// ---------------- STATE ----------------
uint8_t baseValue = 0;
uint8_t remainingValue = 0;

bool running = false;
uint32_t lastTickMs = 0;

uint32_t alarmDurationMs = 3000UL;   // default 3 sec, changed by BUZ,n
bool alarmActive = false;
uint32_t alarmStartMs = 0;

bool blinkOn = true;
uint32_t lastBlinkMs = 0;

char rxLine[24];
uint8_t rxLen = 0;

// forward declarations
void drawValue(uint8_t value, bool visible);
void renderDisplay();
void stopAlarm();

// ================================================================
// BUZZER
// ================================================================

void buzzerWrite(bool on)
{
    if (BUZZER_ACTIVE_HIGH)
        digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
    else
        digitalWrite(BUZZER_PIN, on ? LOW : HIGH);
}

void startAlarm()
{
    if (alarmDurationMs == 0)
        return;                      // buzzer disabled (0 sec)

    alarmActive = true;

    alarmStartMs = millis();
    lastBlinkMs = alarmStartMs;

    blinkOn = true;

    buzzerWrite(true);
}

void stopAlarm()
{
    if (alarmActive)
    {
        alarmActive = false;

        buzzerWrite(false);

        // Restore display
        drawValue(remainingValue, true);
    }
}

void serviceAlarm()
{
    if (!alarmActive)
        return;

    uint32_t now = millis();

    if ((uint32_t)(now - alarmStartMs) >= alarmDurationMs)
    {
        stopAlarm();
        return;
    }

    if ((uint32_t)(now - lastBlinkMs) >= BLINK_MS)
    {
        lastBlinkMs = now;

        blinkOn = !blinkOn;

        drawValue(remainingValue, blinkOn);
    }
}

// ================================================================
// DISPLAY
// ================================================================

void drawValue(uint8_t value, bool visible)
{
    dmd.clearScreen();

    if (!visible)
        return;

    char text[3];

    text[0] = '0' + (value / 10);
    text[1] = '0' + (value % 10);
    text[2] = '\0';

    int w0 = dmd.charWidth(text[0], Arial_Black_16);
    int w1 = dmd.charWidth(text[1], Arial_Black_16);

    int total = w0 + DIGIT_GAP + w1;

    int x = (PANEL_W - total) / 2;

    if (x < 0)
        x = 0;

    dmd.drawChar(x, DIGIT_Y, text[0], GRAPHICS_ON, Arial_Black_16);

    dmd.drawChar(x + w0 + DIGIT_GAP, DIGIT_Y, text[1], GRAPHICS_ON, Arial_Black_16);
}

void renderDisplay()
{
    drawValue(remainingValue, true);
}

// ================================================================
// COUNTDOWN CONTROL
// ================================================================

void setCountdown(uint8_t value)
{
    running = false;

    stopAlarm();

    baseValue = value;
    remainingValue = value;

    renderDisplay();
}

void startCountdown()
{
    if (running)
        return;

    if (remainingValue == 0)
        return;

    stopAlarm();

    running = true;

    lastTickMs = millis();
}

void holdCountdown()
{
    running = false;
}

void resetCountdown()
{
    running = false;

    stopAlarm();

    remainingValue = baseValue;

    renderDisplay();
}

void serviceCountdown()
{
    if (!running)
        return;

    uint32_t now = millis();

    if ((uint32_t)(now - lastTickMs) < TICK_MS)
        return;

    lastTickMs += TICK_MS;

    if (remainingValue > 0)
        remainingValue--;

    renderDisplay();

    if (remainingValue == 0)
    {
        running = false;

        // Buzzer starts ONLY when 00 comes
        startAlarm();
    }
}

// ================================================================
// UART COMMANDS
// ================================================================

bool parseValue(const char *text, uint8_t maxValue, uint8_t &value)
{
    if (!text || !*text)
        return false;

    char *endPtr = nullptr;

    unsigned long parsed = strtoul(text, &endPtr, 10);

    if (endPtr == text || *endPtr != '\0')
        return false;

    if (parsed > maxValue)
        return false;

    value = (uint8_t)parsed;

    return true;
}

void processCommand(char *line)
{
    if (!line || !line[0])
        return;

    if (strncmp(line, "SET,", 4) == 0)
    {
        uint8_t value = 0;

        if (parseValue(line + 4, MAX_VALUE, value))
            setCountdown(value);

        return;
    }

    if (strncmp(line, "BUZ,", 4) == 0)
    {
        uint8_t sec = 0;

        if (parseValue(line + 4, MAX_BUZZ_SEC, sec))
            alarmDurationMs = (uint32_t)sec * 1000UL;

        return;
    }

    if (strcmp(line, "START") == 0)
    {
        startCountdown();
        return;
    }

    if (strcmp(line, "HOLD") == 0 ||
        strcmp(line, "PAUSE") == 0)
    {
        holdCountdown();
        return;
    }

    if (strcmp(line, "RESET") == 0)
    {
        resetCountdown();
        return;
    }
}

// ================================================================
// SERIAL SERVICE
// ================================================================

void serviceSerial()
{
    while (Serial.available() > 0)
    {
        char c = (char)Serial.read();

        if (c == '\r')
            continue;

        if (c == '\n')
        {
            rxLine[rxLen] = '\0';

            processCommand(rxLine);

            rxLen = 0;

            continue;
        }

        if (rxLen < sizeof(rxLine) - 1U)
        {
            rxLine[rxLen++] = c;
        }
        else
        {
            rxLen = 0;
        }
    }
}

// ================================================================
// SETUP
// ================================================================

void setup()
{
    // Put pin at buzzer-OFF level BEFORE making it an output (no power-up beep)
    digitalWrite(BUZZER_PIN, BUZZER_ACTIVE_HIGH ? LOW : HIGH);
    pinMode(BUZZER_PIN, OUTPUT);
    buzzerWrite(false);

    Serial.begin(LINK_BAUD);

    dmd.begin();

    dmd.selectFont(Arial_Black_16);

    dmd.setBrightness(40);

    baseValue = 0;
    remainingValue = 0;

    running = false;
    alarmActive = false;

    renderDisplay();
}

// ================================================================
// MAIN LOOP
// ================================================================

void loop()
{
    serviceSerial();

    serviceCountdown();

    serviceAlarm();
}

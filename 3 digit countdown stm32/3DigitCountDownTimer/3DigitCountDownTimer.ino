// ============================================================
//  3-DIGIT COUNTDOWN (minutes) with button-set buzzer alarms
//  and a separate BUZZER DURATION for every alarm point
//  STM32 Blue Pill, common cathode  +  DS3231 RTC (power cut proof)
//
//  Buttons (to GND, internal pull-up):
//    SET   = PB1
//    INC   = PA2   +1 per press, hold = repeat (then +10)
//    DEC   = PA3   -1       per press, hold = repeat (then -10)
//    RESET = PB10  (see below)
//    START = PB11  start / hold / start
//  Buzzer  = PB5   (HIGH = ON)
//  RUN LED = PB7   (HIGH = ON) blinks once every 1 sec (0.5 s ON, 0.5 s OFF)
//            while counting down, OFF when ready / paused / setting / 000.
//            Connect: PB7 -> 330 ohm -> LED + , LED - -> GND
//  DP (decimal point segment) = PB0  -> RUNNING indicator
//    Wire PB0 (through a resistor, same as the other segments) to the
//    DP segment pin of the display. Only the DP of the UNITS digit lights.
//    While counting down, the dot blinks once every 2 seconds so you can
//    see the clock is running. It is OFF when ready / paused / setting /
//    finished.
//
//  RTC (DS3231, I2C1 remapped pins):
//    VCC = 3.3V , GND = GND , SDA = PB9 , SCL = PB8
//
//  HOW TO SET
//   1. Power on: 000.  Press SET -> 000 blinks 3 times, then steady.
//      (this is ALARM mode: the display shows the alarm minute)
//   2. INC/DEC to the alarm minute (leading zeros are hidden).
//   3. SHORT press SET  -> goes to DURATION mode (2 blinks). 
//      The display now shows the buzzer duration in MINUTES.
//      INC/DEC change the duration (hold = faster).
//   4. SHORT press SET again -> alarm + duration saved (1 beep + 1 blink)
//      and it comes back to ALARM mode. Repeat steps 2-4 for more points.
//   5. In ALARM mode, INC/DEC to the total time, then HOLD SET 3 sec
//                       = save countdown value (1 blink, no beep).
//   6. Press START once = countdown starts: the display blinks for about
//      2 sec (4 blinks) and the dot (DP) blinks once every 2 sec while
//      counting down. When the remaining time reaches a saved alarm point,
//      the buzzer sounds for the duration set for that point (the countdown
//      keeps running).
//      START again = hold (1 blink), START again = continue (2 sec blink).
//   7. SET at any time = stop, show 000, blink 3 times, set again.
//   At 000 the countdown stops, the display blinks 000 and the buzzer
//   turns ON and STAYS ON until RESET is pressed (or SET). After RESET
//   the display keeps showing blinking 000; press RESET again to go back
//   to the saved countdown value. If an alarm buzzer was still sounding
//   at that moment, it is replaced by this one.
//
//  RESET BUTTON (2 jobs)
//   - While the buzzer is sounding : RESET only STOPS the buzzer.
//                                    The countdown continues.
//   - When the buzzer is not sounding : RESET goes back to the saved
//                                    countdown value.
//
//  Example: alarm 100 for 2 min, alarm 50 for 3 min, total 130
//           -> buzzer 2 min at 100 left, 3 min at 50 left.
//
//  POWER CUT BEHAVIOUR (with RTC)
//   - Countdown value, buzzer points and durations are kept after power off.
//   - When START is pressed, the RTC time + minutes left are saved in
//     flash. If power is cut while RUNNING, the RTC keeps the time on
//     its battery. At power on the program reads the RTC, subtracts the
//     time that passed, and CONTINUES counting automatically from the
//     correct remaining time. If the time already ran out during the
//     power cut, the display shows blinking 000.
//   - Buzzer points that passed during the power cut are skipped.
//   - If it was paused / ready / setting at power off, it behaves as
//     before (shows the saved value, press START to continue).
//   - If no RTC is found, the old behaviour is used (no change).
//
//  NOTE: the saved-settings layout changed (durations added), so the
//  first time you upload this version, set the alarms and total again.
//
//  RTC TIME SETTING
//   The RTC only needs to be RUNNING, its exact clock time does not
//   matter (only the difference is used). A new / dead-battery RTC is
//   set automatically from the compile time. To force-set it, change
//   SET_RTC_TIME to 1, upload once, then change back to 0 and upload.
// ============================================================

#include <Wire.h>
#include <string.h>
#include <stdlib.h>

// ---------------- SEGMENTS ----------------
#define SEG_A PB12
#define SEG_B PB13
#define SEG_C PB14
#define SEG_D PB15
#define SEG_E PA8
#define SEG_F PA11
#define SEG_G PA12
#define SEG_DP PB0   // decimal point = "running" indicator

// ---------------- DIGITS (PA0 removed, only 3 digits) ---------
// PA15, PB3, PB4 are JTAG pins, so JTAG is disabled in setup()
#define DIGIT_1 PA15  // hundreds
#define DIGIT_2 PB3   // tens
#define DIGIT_3 PB4   // units

// ---------------- BUTTONS & BUZZER ----------------
#define BTN_SET   PB1
#define BTN_INC   PA2
#define BTN_DEC   PA3
#define BTN_RESET PB10
#define BTN_START PB11
#define BUZZER    PB5
#define RUN_LED   PB7   // running LED: blinks once every 1 sec until 000

// ---------------- POLARITY (working values) ----------------
#define SEG_ACTIVE_LOW    0   // 0 = pin HIGH lights the segment
#define SEG_OPEN_DRAIN    0   // 0 = normal push-pull output
#define DIGIT_ACTIVE_LOW  0   // 0 = pin HIGH selects the digit

#define SEG_ON     (SEG_ACTIVE_LOW ? LOW : HIGH)
#define SEG_OFF    (SEG_ACTIVE_LOW ? HIGH : LOW)
#define DIGIT_ON   (DIGIT_ACTIVE_LOW ? LOW : HIGH)
#define DIGIT_OFF  (DIGIT_ACTIVE_LOW ? HIGH : LOW)

// ---------------- SETTINGS ----------------
const int  MAX_VALUE      = 999;
const int  MAX_ALARMS     = 10;       // max buzzer points
const int  MAX_DURATION   = 999;      // max buzzer duration (minutes)
const int  DEFAULT_DURATION = 1;      // first duration shown (minutes)
const int  STEP_FAST      = 10;       // step after holding INC/DEC
const unsigned long FAST_AFTER_MS   = 2000;
const unsigned long SET_HOLD_MS     = 3000;  // hold SET to save final value
const unsigned long BLINK_PHASE_MS  = 250;   // one off or on phase of a blink
const unsigned long FINISH_BLINK_MS = 500;   // blink speed at 000
const unsigned long DEBOUNCE_MS     = 30;
const unsigned long REPEAT_DELAY    = 500;
const unsigned long REPEAT_RATE     = 150;
const unsigned long CONFIRM_BEEP_MS = 300;   // beep when a point is saved
const int           START_BLINKS    = 4;     // display blinks 4 times (about 2 sec) when the countdown starts
const unsigned long MINUTE_MS       = 60000UL;
const unsigned long RUN_DOT_PERIOD_MS = 2000; // running dot: one blink every 2 sec
const unsigned long RUN_DOT_ON_MS     = 1000; // how long the dot is ON in each period
const unsigned long RUN_LED_PERIOD_MS = 1000; // PB7 LED: one blink every 1 sec
const unsigned long RUN_LED_ON_MS     = 500;  // how long the PB7 LED is ON in each period

// ---------------- BRIGHTNESS ----------------
// 1 = dimmest ... 10 = full brightness. Change this number and upload.
#define BRIGHTNESS 3

const unsigned long SLOT_US = 2000;                       // time per digit
const unsigned long ON_US   = SLOT_US * BRIGHTNESS / 10;  // lit part of the slot

int segPins[7]   = {SEG_A, SEG_B, SEG_C, SEG_D, SEG_E, SEG_F, SEG_G};
int digitPins[3] = {DIGIT_1, DIGIT_2, DIGIT_3};

// Common cathode
byte numbers[10][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}  // 9
};

// ---------------- STATE ----------------
enum State { ST_READY, ST_SETTING, ST_RUNNING, ST_PAUSED, ST_FINISHED };
State state = ST_READY;

int setValue   = 0;                 // saved countdown total
int alarms[MAX_ALARMS];             // saved buzzer points
int alarmDur[MAX_ALARMS];           // saved buzzer duration (minutes) per point
int alarmCount = 0;

int editValue  = 0;                 // value shown while setting (alarm mode)
int editAlarms[MAX_ALARMS];         // buzzer points being entered
int editDurs[MAX_ALARMS];           // their durations
int editAlarmCount = 0;

bool durMode   = false;             // setting: false = alarm mode, true = duration mode
int  editDur   = DEFAULT_DURATION;  // duration shown in duration mode
int  pendingAlarm = 0;              // alarm minute waiting for its duration
int  lastDur   = DEFAULT_DURATION;  // last duration used (starting value)

int remaining  = 0;                 // minutes left
unsigned long msInMinute = 0;
unsigned long lastMs     = 0;

// SET button tracking while in setting mode
bool setPressValid = false;         // press started inside setting mode
bool setHoldFired  = false;         // 3 sec hold already handled

// blink sequencer (n blinks then steady)
int  blinkTimes = 0;
bool blinkVisible = true;
unsigned long blinkLast = 0;

// continuous blink at 000 (finished)
bool finishOn = true;
unsigned long finishLast = 0;

// running dot (DP) blink
bool runDotOn = false;
unsigned long runDotStart = 0;

// buzzer (non-blocking)
unsigned long beepUntil = 0;
bool beeping = false;               // timed beep (confirm beep)
bool alarmSounding = false;         // alarm buzzer ON (duration or RESET ends it)
bool finishBuzz = false;            // buzzer at 000: stays ON until RESET / SET
unsigned long alarmUntil = 0;

// ---------------- BUTTON HANDLING ----------------
enum { B_SET, B_INC, B_DEC, B_START, B_RESET, B_COUNT };
const uint8_t btnPins[B_COUNT] = {BTN_SET, BTN_INC, BTN_DEC, BTN_START, BTN_RESET};

bool rawState[B_COUNT];
bool stableState[B_COUNT];
bool ev[B_COUNT];                       // press event
bool rel[B_COUNT];                      // release event
unsigned long changedAt[B_COUNT];
unsigned long holdStart[B_COUNT];
unsigned long lastRepeat[B_COUNT];

void scanButtons() {
  unsigned long now = millis();
  for (int i = 0; i < B_COUNT; i++) {
    bool r = (digitalRead(btnPins[i]) == LOW);
    if (r != rawState[i]) {
      rawState[i] = r;
      changedAt[i] = now;
    }

    ev[i] = false;
    rel[i] = false;

    if ((now - changedAt[i]) >= DEBOUNCE_MS && r != stableState[i]) {
      stableState[i] = r;
      if (r) {
        ev[i] = true;
        holdStart[i] = now;
        lastRepeat[i] = now;
      } else {
        rel[i] = true;
      }
    }
    else if (stableState[i] && (i == B_INC || i == B_DEC) &&
             (now - holdStart[i]) >= REPEAT_DELAY &&
             (now - lastRepeat[i]) >= REPEAT_RATE) {
      ev[i] = true;
      lastRepeat[i] = now;
    }
  }
}

// ---------------- BUZZER ----------------
// timed beep (used for the "point saved" confirm beep)
void startBeep(unsigned long ms) {
  digitalWrite(BUZZER, HIGH);
  beeping = true;
  beepUntil = millis() + ms;
}

// alarm: buzzer ON for durMin minutes (RESET can stop it earlier)
void startAlarm(int durMin) {
  if (durMin < 1) durMin = 1;
  alarmSounding = true;
  beeping = false;
  alarmUntil = millis() + (unsigned long)durMin * MINUTE_MS;
  digitalWrite(BUZZER, HIGH);
}

// buzzer at 000: ON until RESET (or SET) is pressed, no time limit
void startFinishBuzzer() {
  alarmSounding = true;
  finishBuzz = true;
  beeping = false;
  digitalWrite(BUZZER, HIGH);
}

void stopAlarm() {
  alarmSounding = false;
  finishBuzz = false;
  beeping = false;
  digitalWrite(BUZZER, LOW);
}

void updateBuzzer() {
  unsigned long now = millis();
  if (beeping && (long)(now - beepUntil) >= 0) {
    beeping = false;
    if (!alarmSounding) digitalWrite(BUZZER, LOW);   // never cut an active alarm
  }
  if (alarmSounding && !finishBuzz && (long)(now - alarmUntil) >= 0) {
    stopAlarm();                       // duration finished
  }
}

// ---------------- BLINK ----------------
void startBlink(int n) {
  blinkTimes = n;
  blinkVisible = false;
  blinkLast = millis();
}

void cancelBlink() {
  blinkTimes = 0;
  blinkVisible = true;
}

void updateBlink() {
  unsigned long now = millis();

  if (blinkTimes == 0) {
    blinkVisible = true;
  }
  else if (now - blinkLast >= BLINK_PHASE_MS) {
    blinkLast = now;
    if (!blinkVisible) {
      blinkVisible = true;
      blinkTimes--;
    } else {
      blinkVisible = false;
    }
  }

  if (state == ST_FINISHED) {
    if (now - finishLast >= FINISH_BLINK_MS) {
      finishLast = now;
      finishOn = !finishOn;
    }
  } else {
    finishOn = true;
  }
}

// ---------------- DISPLAY ----------------
void allDigitsOff() {
  for (int i = 0; i < 3; i++) digitalWrite(digitPins[i], DIGIT_OFF);
}

void allSegmentsOff() {
  for (int i = 0; i < 7; i++) digitalWrite(segPins[i], SEG_OFF);
  digitalWrite(SEG_DP, SEG_OFF);
}

// running dot: blinks once every RUN_DOT_PERIOD_MS while counting down
void updateRunDot() {
  static State prev = ST_READY;
  unsigned long now = millis();
  if (state == ST_RUNNING && prev != ST_RUNNING) runDotStart = now;  // START pressed
  prev = state;

  if (state == ST_RUNNING)
    runDotOn = ((now - runDotStart) % RUN_DOT_PERIOD_MS) < RUN_DOT_ON_MS;
  else
    runDotOn = false;

  // PB7 LED: blinks once every 1 sec while counting, OFF otherwise (and at 000)
  bool ledOn = (state == ST_RUNNING) &&
               (((now - runDotStart) % RUN_LED_PERIOD_MS) < RUN_LED_ON_MS);
  digitalWrite(RUN_LED, ledOn ? HIGH : LOW);
}

void setSegments(int num) {
  for (int i = 0; i < 7; i++)
    digitalWrite(segPins[i], numbers[num][i] ? SEG_ON : SEG_OFF);
}

// non-blocking multiplex. Leading zeros hidden (0 shows 000).
void refreshDisplay(int value, bool visible) {
  static int cur = 0;
  static unsigned long lastUs = 0;
  static bool lit = false;

  unsigned long nowUs = micros();

  // brightness: switch the digit off early, before the slot ends
  if (lit && (nowUs - lastUs) >= ON_US) {
    allDigitsOff();
    lit = false;
  }

  if (nowUs - lastUs < SLOT_US) return;
  lastUs = nowUs;

  allDigitsOff();

  if (value < 0) value = 0;
  if (value > 999) value = 999;

  bool blank = !visible;
  if (value != 0) {
    if (cur == 0 && value < 100) blank = true;
    if (cur == 1 && value < 10)  blank = true;
  }

  if (!blank) {
    int d;
    if (cur == 0)      d = (value / 100) % 10;
    else if (cur == 1) d = (value / 10) % 10;
    else               d = value % 10;

    setSegments(d);
    digitalWrite(SEG_DP, (cur == 2 && runDotOn) ? SEG_ON : SEG_OFF);  // dot on units digit
    digitalWrite(digitPins[cur], DIGIT_ON);
  } else {
    allSegmentsOff();
  }

  lit = !blank;
  cur = (cur + 1) % 3;
}

// ---------------- FLASH MEMORY (kept when power is off) ----------------
// Uses the last 3 KB of the first 64 KB of flash (three 1 KB pages):
//   RUN_PAGE : RTC run records (see RTC section below)
//   CFG_PAGE : countdown value + buzzer points + durations (saved when you hold SET)
//   LOG_PAGE : remaining minutes, one small record per change. A page is
//              erased only once per 512 records, so the flash lasts long.
// Direct STM32F103 flash registers are used, so it works on any core.
#define MY_FLASH_KEYR (*(volatile uint32_t*)0x40022004UL)
#define MY_FLASH_SR   (*(volatile uint32_t*)0x4002200CUL)
#define MY_FLASH_CR   (*(volatile uint32_t*)0x40022010UL)
#define MY_FLASH_AR   (*(volatile uint32_t*)0x40022014UL)

#define CFG_PAGE   0x0800F800UL
#define LOG_PAGE   0x0800FC00UL
#define LOG_SLOTS  512
// layout: [0]=magic, [1]=total, [2]=count, [3..12]=points,
//         [13..22]=durations, [23]=checksum
#define CFG_WORDS  24
#define CFG_MAGIC  0xC0DF

int logPos = 0;                  // next free record in LOG_PAGE
int lastLogged = -1;             // last remaining value written to flash

void flashUnlock() {
  if (MY_FLASH_CR & (1UL << 7)) {
    MY_FLASH_KEYR = 0x45670123UL;
    MY_FLASH_KEYR = 0xCDEF89ABUL;
  }
}

void flashLock()  { MY_FLASH_CR |= (1UL << 7); }
void flashWait()  { while (MY_FLASH_SR & 1UL); }
void flashClear() { MY_FLASH_SR = 0x34UL; }

void flashErasePage(uint32_t addr) {
  flashWait();
  flashClear();
  MY_FLASH_CR |= (1UL << 1);          // PER
  MY_FLASH_AR = addr;
  MY_FLASH_CR |= (1UL << 6);          // STRT
  flashWait();
  MY_FLASH_CR &= ~(1UL << 1);
}

void flashWriteHalf(uint32_t addr, uint16_t v) {
  flashWait();
  flashClear();
  MY_FLASH_CR |= 1UL;                 // PG
  *(volatile uint16_t*)addr = v;
  flashWait();
  MY_FLASH_CR &= ~1UL;
}

uint16_t cfgChecksum(const uint16_t *w) {
  uint16_t sum = 0;
  for (int i = 1; i < CFG_WORDS - 1; i++) sum += w[i];
  return sum ^ 0x5A5A;
}

// save countdown value + buzzer points + durations
void saveConfig() {
  uint16_t w[CFG_WORDS];
  w[0] = CFG_MAGIC;
  w[1] = setValue;
  w[2] = alarmCount;
  for (int i = 0; i < MAX_ALARMS; i++) {
    w[3 + i]  = (i < alarmCount) ? alarms[i]   : 0;
    w[13 + i] = (i < alarmCount) ? alarmDur[i] : 0;
  }
  w[CFG_WORDS - 1] = cfgChecksum(w);

  flashUnlock();
  flashErasePage(CFG_PAGE);
  for (int i = 0; i < CFG_WORDS; i++) flashWriteHalf(CFG_PAGE + 2 * i, w[i]);
  flashLock();
}

// load countdown value + buzzer points + durations (000 if nothing valid saved)
void loadConfig() {
  uint16_t w[CFG_WORDS];
  for (int i = 0; i < CFG_WORDS; i++) w[i] = *(volatile uint16_t*)(CFG_PAGE + 2 * i);

  bool ok = (w[0] == CFG_MAGIC) && (w[CFG_WORDS - 1] == cfgChecksum(w)) &&
            (w[1] >= 1) && (w[1] <= MAX_VALUE) && (w[2] <= MAX_ALARMS);
  if (!ok) {
    setValue = 0;
    alarmCount = 0;
    return;
  }
  setValue = w[1];
  alarmCount = w[2];
  for (int i = 0; i < MAX_ALARMS; i++) {
    alarms[i] = w[3 + i];
    int d = w[13 + i];
    if (d < 1 || d > MAX_DURATION) d = DEFAULT_DURATION;
    alarmDur[i] = d;
  }
  if (alarmCount > 0) lastDur = alarmDur[alarmCount - 1];
}

// start a fresh progress log with this value
void logStartNew(int v) {
  flashUnlock();
  flashErasePage(LOG_PAGE);
  flashWriteHalf(LOG_PAGE, (uint16_t)v);
  flashLock();
  logPos = 1;
  lastLogged = v;
}

// write the current remaining minutes (only if it changed)
void logRemaining() {
  if (remaining == lastLogged) return;

  flashUnlock();
  if (logPos >= LOG_SLOTS) {
    flashErasePage(LOG_PAGE);
    logPos = 0;
  }
  flashWriteHalf(LOG_PAGE + 2 * logPos, (uint16_t)remaining);
  flashLock();
  logPos++;
  lastLogged = remaining;
}

// read the last saved remaining minutes, -1 if none
int logLoad() {
  int last = -1;
  logPos = 0;
  for (int i = 0; i < LOG_SLOTS; i++) {
    uint16_t v = *(volatile uint16_t*)(LOG_PAGE + 2 * i);
    if (v == 0xFFFF) break;
    if (v > MAX_VALUE) {                // damaged page: start again
      flashUnlock();
      flashErasePage(LOG_PAGE);
      flashLock();
      logPos = 0;
      return -1;
    }
    last = v;
    logPos = i + 1;
  }
  return last;
}

// ---------------- RTC (DS3231 on I2C1 remapped: SCL = PB8, SDA = PB9) ----------------
// How it works:
//   Every time the countdown starts / pauses / stops, one 8-byte record is
//   written to RUN_PAGE: seconds left + RTC time (seconds since 2000) +
//   running flag. Nothing is written every minute, so flash wear is tiny.
//   At power on, if the last record says "running", the RTC time now minus
//   the saved RTC time = how long the power was off -> remaining is
//   corrected and the countdown continues by itself.
#define RTC_SDA       PB9
#define RTC_SCL       PB8
#define RTC_ADDR      0x68
#define SET_RTC_TIME  0          // 1 = force-set RTC from compile time (upload once, then 0)

#define RUN_PAGE      0x0800F400UL
#define RUN_SLOTS     128        // 8 bytes per record, 1 KB page

bool rtcOk      = false;         // RTC found on the I2C bus
bool rtcTrusted = false;         // RTC kept its time (battery ok, not just set)
int  runPos     = 0;             // next free record in RUN_PAGE

uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

long daysFromCivil(int y, int m, int d) {
  y -= (m <= 2);
  long era = y / 400;
  long yoe = y - era * 400;
  long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + doe - 719468L;
}

// seconds since 2000-01-01 00:00:00
bool rtcRead(uint32_t &t) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)7) != 7) return false;

  uint8_t s  = bcd2dec(Wire.read() & 0x7F);
  uint8_t mi = bcd2dec(Wire.read() & 0x7F);
  uint8_t h  = bcd2dec(Wire.read() & 0x3F);
  Wire.read();                                   // day of week (not used)
  uint8_t d  = bcd2dec(Wire.read() & 0x3F);
  uint8_t mo = bcd2dec(Wire.read() & 0x1F);
  uint8_t y  = bcd2dec(Wire.read());

  if (mo < 1 || mo > 12 || d < 1 || d > 31) return false;

  long days = daysFromCivil(2000 + y, mo, d) - daysFromCivil(2000, 1, 1);
  t = (uint32_t)days * 86400UL + h * 3600UL + mi * 60UL + s;
  return true;
}

// set RTC from the time this sketch was compiled
void rtcSetFromCompile() {
  const char *mon = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char ms[4] = { __DATE__[0], __DATE__[1], __DATE__[2], 0 };
  const char *p = strstr(mon, ms);
  int mo = p ? ((p - mon) / 3 + 1) : 1;
  int d  = atoi(__DATE__ + 4);
  int y  = atoi(__DATE__ + 7) - 2000;
  int h  = atoi(__TIME__);
  int mi = atoi(__TIME__ + 3);
  int s  = atoi(__TIME__ + 6);

  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0);
  Wire.write(dec2bcd(s));
  Wire.write(dec2bcd(mi));
  Wire.write(dec2bcd(h));            // 24 hour mode
  Wire.write((uint8_t)1);            // day of week (not used)
  Wire.write(dec2bcd(d));
  Wire.write(dec2bcd(mo));
  Wire.write(dec2bcd(y));
  Wire.endTransmission();
}

void rtcInit() {
#if defined(ARDUINO_ARCH_STM32) && !defined(ARDUINO_ARCH_STM32F1)
  // official STM32duino core: move I2C1 to PB9 (SDA) / PB8 (SCL)
  Wire.setSDA(RTC_SDA);
  Wire.setSCL(RTC_SCL);
#endif
  Wire.begin();
  Wire.beginTransmission(RTC_ADDR);
  rtcOk = (Wire.endTransmission() == 0);
  rtcTrusted = false;
  if (!rtcOk) return;

  // status register 0x0F, bit 7 = OSF (oscillator stopped = time lost)
  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0x0F);
  Wire.endTransmission();
  Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)1);
  uint8_t st = Wire.available() ? Wire.read() : 0x80;

  bool lost = (st & 0x80) || SET_RTC_TIME;
  if (lost) {
    rtcSetFromCompile();
    Wire.beginTransmission(RTC_ADDR);
    Wire.write((uint8_t)0x0F);
    Wire.write((uint8_t)(st & ~0x80));   // clear OSF
    Wire.endTransmission();
    rtcTrusted = false;                  // old run record can not be trusted
  } else {
    rtcTrusted = true;
  }
}

// save: seconds left + RTC time + running flag
void runSave(bool running) {
  if (!rtcOk) return;
  uint32_t now;
  if (!rtcRead(now)) return;

  long secs = (long)remaining * 60 - (long)(msInMinute / 1000UL);
  if (secs < 0) secs = 0;

  uint16_t w0 = (uint16_t)secs;
  uint16_t w1 = (uint16_t)(now & 0xFFFF);
  uint16_t w2 = (uint16_t)(now >> 16);
  uint16_t w3 = (w0 ^ w1 ^ w2) ^ (running ? 0xA55A : 0x5AA5);

  flashUnlock();
  if (runPos >= RUN_SLOTS) {
    flashErasePage(RUN_PAGE);
    runPos = 0;
  }
  uint32_t a = RUN_PAGE + 8UL * runPos;
  // safety: slot must be erased, otherwise erase the page first
  if (*(volatile uint16_t*)(a) != 0xFFFF || *(volatile uint16_t*)(a + 2) != 0xFFFF ||
      *(volatile uint16_t*)(a + 4) != 0xFFFF || *(volatile uint16_t*)(a + 6) != 0xFFFF) {
    flashErasePage(RUN_PAGE);
    runPos = 0;
    a = RUN_PAGE;
  }
  flashWriteHalf(a,     w0);
  flashWriteHalf(a + 2, w1);
  flashWriteHalf(a + 4, w2);
  flashWriteHalf(a + 6, w3);          // written last = record complete
  flashLock();
  runPos++;
}

// read the last record. returns true if it is complete and valid
bool runLoad(uint16_t &secs, uint32_t &ep, bool &running) {
  bool valid = false;
  runPos = 0;
  for (int i = 0; i < RUN_SLOTS; i++) {
    uint32_t a = RUN_PAGE + 8UL * i;
    uint16_t w0 = *(volatile uint16_t*)(a);
    uint16_t w1 = *(volatile uint16_t*)(a + 2);
    uint16_t w2 = *(volatile uint16_t*)(a + 4);
    uint16_t w3 = *(volatile uint16_t*)(a + 6);
    if (w0 == 0xFFFF) break;             // empty slot = end of log
    runPos = i + 1;

    uint16_t x = w0 ^ w1 ^ w2;
    if (w3 == (uint16_t)(x ^ 0xA55A)) {
      valid = true; running = true;
    } else if (w3 == (uint16_t)(x ^ 0x5AA5)) {
      valid = true; running = false;
    } else {
      valid = false;                     // half written record
    }
    secs = w0;
    ep = ((uint32_t)w2 << 16) | w1;
  }
  return valid;
}

// called once in setup(): continue the countdown after a power cut
void restoreFromRtc() {
  if (!rtcOk) return;

  uint16_t secs = 0;
  uint32_t ep = 0;
  bool run = false;
  bool ok = runLoad(secs, ep, run);

  if (!rtcTrusted || !ok || !run || setValue <= 0 || secs == 0) return;

  uint32_t now;
  if (!rtcRead(now) || now < ep) return;

  uint32_t el = now - ep;                // seconds the power was off (+ run time)
  if (el >= secs) {
    // time ran out while power was off
    remaining  = 0;
    msInMinute = 0;
    state      = ST_FINISHED;
    finishOn   = true;
    finishLast = millis();
    logRemaining();
    runSave(false);
    startFinishBuzzer();                 // countdown finished: buzzer ON until RESET
  } else {
    uint32_t S = secs - el;              // seconds still left
    remaining  = (int)((S + 59) / 60);
    msInMinute = (unsigned long)remaining * 60000UL - S * 1000UL;
    lastMs     = millis();
    state      = ST_RUNNING;             // continue automatically
  }
}

// ---------------- ACTIONS ----------------
void enterSetup() {
  editValue = 0;
  editAlarmCount = 0;
  durMode = false;
  pendingAlarm = 0;
  msInMinute = 0;
  stopAlarm();                         // buzzer off
  state = ST_SETTING;
  startBlink(3);                       // 000 blinks 3 times, then steady
  runSave(false);                      // RTC: not running any more
}

// alarm mode, short SET: take this minute and go to duration mode
void beginDuration() {
  if (editValue <= 0) return;
  for (int i = 0; i < editAlarmCount; i++)
    if (editAlarms[i] == editValue) return;          // already saved
  if (editAlarmCount >= MAX_ALARMS) return;

  pendingAlarm = editValue;
  editDur = lastDur;
  durMode = true;
  startBlink(2);                       // 2 blinks = duration mode
}

// duration mode, short SET: save alarm + duration, back to alarm mode
void commitAlarm() {
  editAlarms[editAlarmCount] = pendingAlarm;
  editDurs[editAlarmCount]   = editDur;
  editAlarmCount++;
  lastDur = editDur;
  durMode = false;
  startBlink(1);                       // blink once
  startBeep(CONFIRM_BEEP_MS);          // one buzzer
}

void confirmFinal() {
  if (editValue <= 0) return;          // need a countdown value

  setValue = editValue;
  alarmCount = editAlarmCount;
  for (int i = 0; i < alarmCount; i++) {
    alarms[i]   = editAlarms[i];
    alarmDur[i] = editDurs[i];
  }

  remaining = setValue;
  msInMinute = 0;
  state = ST_READY;
  startBlink(1);                       // blink once, no buzzer

  saveConfig();                        // keep value + points + durations
  logStartNew(remaining);              // keep progress from the start
  runSave(false);                      // RTC: ready, not running
}

void doReset() {
  remaining  = setValue;
  msInMinute = 0;
  logRemaining();                      // keep progress in flash
  stopAlarm();
  durMode = false;
  state = ST_READY;
  cancelBlink();
  runSave(false);                      // RTC: not running
}

void handleButtons() {
  unsigned long now = millis();

  // ---- SET ----
  if (ev[B_SET]) {
    if (state == ST_SETTING) {
      setPressValid = true;            // press started inside setting
      setHoldFired  = false;
    } else {
      enterSetup();                    // from ready / running / paused / finished
      setPressValid = false;           // ignore this press's release
    }
  }

  if (state == ST_SETTING && setPressValid && !setHoldFired &&
      stableState[B_SET] && (now - holdStart[B_SET]) >= SET_HOLD_MS) {
    setHoldFired = true;               // 3 sec hold
    if (!durMode) confirmFinal();      // final save only from alarm mode
  }

  if (rel[B_SET]) {
    if (state == ST_SETTING && setPressValid && !setHoldFired) {
      if (durMode) commitAlarm();      // duration mode: save alarm + duration
      else         beginDuration();    // alarm mode: go to duration mode
    }
    setPressValid = false;
  }

  // ---- INC / DEC (only while setting) ----
  if (state == ST_SETTING) {
    if (ev[B_INC]) {
      int step = (now - holdStart[B_INC] >= FAST_AFTER_MS) ? STEP_FAST : 1;
      if (durMode) {
        editDur += step;
        if (editDur > MAX_DURATION) editDur = MAX_DURATION;
      } else {
        editValue += step;
        if (editValue > MAX_VALUE) editValue = MAX_VALUE;
      }
      cancelBlink();
    }
    if (ev[B_DEC]) {
      int step = (now - holdStart[B_DEC] >= FAST_AFTER_MS) ? STEP_FAST : 1;
      if (durMode) {
        editDur -= step;
        if (editDur < 1) editDur = 1;
      } else {
        editValue -= step;
        if (editValue < 0) editValue = 0;
      }
      cancelBlink();
    }
  }

  // ---- START (press once = start, again = hold, again = continue) ----
  if (ev[B_START]) {
    if ((state == ST_READY || state == ST_PAUSED) && remaining > 0) {
      state = ST_RUNNING;              // countdown starts / continues
      lastMs = now;
      startBlink(START_BLINKS);        // display blinks for about 2 sec
      runSave(true);                   // RTC: remember start time
    }
    else if (state == ST_RUNNING) {
      state = ST_PAUSED;               // hold
      startBlink(1);                   // 1 blink = paused
      runSave(false);                  // RTC: not running
    }
  }

  // ---- RESET ----
  if (ev[B_RESET]) {
    if (alarmSounding || beeping) {
      stopAlarm();                     // buzzer sounding: only silence it,
                                       // countdown keeps running
    } else {
      doReset();                       // normal: back to the saved value
      startBlink(1);                   // 1 blink = button pressed
    }
  }
}

void updateCountdown() {
  if (state != ST_RUNNING) return;

  unsigned long now = millis();
  msInMinute += (now - lastMs);
  lastMs = now;

  while (msInMinute >= MINUTE_MS && remaining > 0) {
    msInMinute -= MINUTE_MS;
    remaining--;
    logRemaining();                    // keep progress in flash

    if (remaining == 0) {
      state = ST_FINISHED;             // stop, display blinks 000
      msInMinute = 0;
      finishOn = true;
      finishLast = now;
      runSave(false);                  // RTC: finished, not running
      stopAlarm();                     // any alarm still sounding goes off
      startFinishBuzzer();             // buzzer ON until RESET
    }
    else {
      for (int i = 0; i < alarmCount; i++) {
        if (alarms[i] == remaining) {
          startAlarm(alarmDur[i]);     // buzzer for this point's duration
          break;
        }
      }
    }
  }
}

// ---------------- SETUP / LOOP ----------------
void setup() {
  // PA15 / PB3 / PB4 are JTAG pins at reset: release them (SWD stays)
#if defined(ARDUINO_ARCH_STM32F1)          // Roger Clark core
  afio_cfg_debug_ports(AFIO_DEBUG_SW_ONLY);
#elif defined(ARDUINO_ARCH_STM32)          // official STM32duino core
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_AFIO_REMAP_SWJ_NOJTAG();
#endif

  // digits OFF first, then segments OFF
  for (int i = 0; i < 3; i++) pinMode(digitPins[i], OUTPUT);
  allDigitsOff();
  for (int i = 0; i < 7; i++) {
#if SEG_OPEN_DRAIN
    pinMode(segPins[i], OUTPUT_OPEN_DRAIN);
#else
    pinMode(segPins[i], OUTPUT);
#endif
  }
#if SEG_OPEN_DRAIN
  pinMode(SEG_DP, OUTPUT_OPEN_DRAIN);
#else
  pinMode(SEG_DP, OUTPUT);
#endif
  allSegmentsOff();

  for (int i = 0; i < B_COUNT; i++) {
    pinMode(btnPins[i], INPUT_PULLUP);
    rawState[i] = false;
    stableState[i] = false;
    ev[i] = false;
    rel[i] = false;
  }

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  pinMode(RUN_LED, OUTPUT);
  digitalWrite(RUN_LED, LOW);

  rtcInit();                           // start I2C + check the RTC

  // load what was saved before power off
  loadConfig();                        // countdown value + points + durations
  int saved = logLoad();               // remaining minutes when power went off
  lastLogged = saved;

  if (setValue > 0) {
    // 1..setValue = continue from there, otherwise (finished / nothing) = start value
    remaining = (saved >= 1 && saved <= setValue) ? saved : setValue;
  } else {
    remaining = 0;                     // nothing saved: shows 000
  }

  state = ST_READY;                    // press START to continue, RESET = start value

  restoreFromRtc();                    // if it was running at power off: continue
}

void loop() {
  scanButtons();
  handleButtons();
  updateCountdown();
  updateBuzzer();
  updateBlink();
  updateRunDot();

  int shown = (state == ST_SETTING) ? (durMode ? editDur : editValue) : remaining;
  refreshDisplay(shown, blinkVisible && finishOn);
}

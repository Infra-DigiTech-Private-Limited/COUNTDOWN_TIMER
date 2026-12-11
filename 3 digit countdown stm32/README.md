# 3 Digit Countdown – STM32

A 3-digit (000–999 minutes) countdown timer on a common-cathode 7-segment display, driven by an **STM32 Blue Pill** (STM32F103C8T6) with a **DS3231 RTC** so it keeps counting correctly through power cuts. Up to 10 buzzer alarm points can be set from the buttons, each with its own buzzer duration.

## Folders

| Folder / file | What it is |
|---|---|
| [3DigitCountDownTimer](3DigitCountDownTimer/) | Arduino sketch (`3DigitCountDownTimer.ino`) |
| [docs/Countdown_Timer_Circuit_Diagram.pdf](docs/Countdown_Timer_Circuit_Diagram.pdf) | Wiring diagram |
| [docs/Countdown_Timer_Operation_Manual_1.pdf](docs/Countdown_Timer_Operation_Manual_1.pdf) | Customer operation manual (PDF) |
| [docs/Countdown_Timer_Operation_Manual_3.docx](docs/Countdown_Timer_Operation_Manual_3.docx) | Customer operation manual (Word) |

## Pins

| Function | Pin |
|---|---|
| Segments a–g | PB12, PB13, PB14, PB15, PA8, PA11, PA12 |
| DP (running dot, units digit) | PB0 |
| Digits (hundreds, tens, units) | PA15, PB3, PB4 (JTAG disabled in `setup()`) |
| SET / INC / DEC | PB1 / PA2 / PA3 |
| START / RESET | PB11 / PB10 |
| Buzzer / alarm relay (HIGH = ON) | PB5 |
| RUN LED (HIGH = ON, blinks 1 s while counting) | PB7 |
| DS3231 SDA / SCL | PB9 / PB8 (3.3 V) |

Buttons go to GND and use the internal pull-ups.

## Features

- Total countdown 1–999 minutes, counts down 1 per minute
- Up to 10 alarm points, each with a buzzer duration of 1–999 minutes
- START = start / pause / resume; RESET silences an active buzzer, otherwise returns to the saved total
- Running dot blinks once every 2 s while counting
- RUN LED on PB7 blinks once a second (0.5 s on / 0.5 s off) while counting, off otherwise
- At 000: display blinks 000 and the buzzer stays ON until RESET (or SET) is pressed
- Settings and progress saved in flash; with the DS3231 the countdown resumes automatically after a power cut, skipping alarm points that passed while off

See the operation manual for the full button steps.

## Build

Works with either the Roger Clark STM32F1 core or the official STM32duino core. Only the built-in `Wire` library is needed. Brightness is set with `#define BRIGHTNESS` (1–10).

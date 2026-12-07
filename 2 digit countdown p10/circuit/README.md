# Circuit — 2 Digit Countdown P10

The same wiring drawn two ways:

| Style | File |
|---|---|
| KiCad-style schematic sheet | [`../schematic/2-digit-countdown-p10.svg`](../schematic/2-digit-countdown-p10.svg) (+ `.png`) |
| Bold colour circuit diagram | [`2-digit-countdown-p10.svg`](2-digit-countdown-p10.svg) (+ `.png`) |

![Schematic](../schematic/2-digit-countdown-p10.svg)
![Circuit](2-digit-countdown-p10.svg)

Both sketch pairs (`P10 uno pgm` + `COUNTDOWN_ESP_2DIGIT`, and `coundown buzzer`) use this wiring. The only difference is the buzzer polarity.

## Connections

| From | To |
|---|---|
| ESP8266 TX0 / GPIO1 | UNO D0 (RX), 9600 baud, ESP → UNO only |
| ESP8266 3V3 + EN/CH_PD | 3.3 V |
| UNO D2 | Buzzer input |
| UNO D9 / D6 / D7 / D8 / D11 / D13 | P10 HUB12 pin 1 OE / 3 A / 5 B / 11 LAT / 13 R / 9 CLK |
| GND | ESP, UNO, buzzer and P10 (even HUB12 pins) all joined |

| Sketch pair | Buzzer on D2 | Alarm at 00 |
|---|---|---|
| `P10 uno pgm` + `COUNTDOWN_ESP_2DIGIT` | active LOW | 3 s fixed |
| `coundown buzzer` (uno + esp) | active HIGH | 0–60 s, set on the web page |

- Upload the UNO sketch with the ESP disconnected from D0.
- One P10 panel (32 × 16), DMD2 `SPIDMD(1, 1)`, brightness 40. The panel's 5 V supply is not drawn.
- For the P10 pinout and the other P10 projects, see the "P10 Common Circuit Diagram" folder in the P10-gps-clock-display repo.

## Editing

Both drawings are made by [`tools/gen_2digit_countdown.py`](tools/gen_2digit_countdown.py):

```
python3 tools/gen_2digit_countdown.py ..
```

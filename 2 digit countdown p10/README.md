# 2 Digit Countdown – P10

A 2-digit countdown timer (00–99) shown on a single P10 LED panel (32 × 16). An **Arduino UNO** drives the panel, and an **ESP8266** creates its own Wi-Fi network with a web page that controls it. The ESP8266 sends text commands to the UNO over serial.

## Folders

| Folder | What it is | Pairs with |
|---|---|---|
| [P10 uno pgm](P10%20uno%20pgm/) | UNO + P10 sketch with a fixed 3-second alarm at 00 | `COUNTDOWN_ESP_2DIGIT` |
| [COUNTDOWN_ESP_2DIGIT](COUNTDOWN_ESP_2DIGIT/) | ESP8266 web controller (Wi-Fi `TIMER01`): set, start, hold, reset | `P10 uno pgm` |
| [coundown buzzer](coundown%20buzzer/) | UNO + ESP8266 pair where the buzzer time (0–60 s) is set from the web page (Wi-Fi `DTTIMER`) | — (both sketches inside) |
| [schematic](schematic/) · [circuit](circuit/) | Circuit diagrams for both pairs (KiCad style + bold colour) | — |

Use **either** the `P10 uno pgm` + `COUNTDOWN_ESP_2DIGIT` pair **or** the `coundown buzzer` pair.

**Circuit:** KiCad-style schematic in [schematic](schematic/), bold colour diagram and connection table in [circuit](circuit/).

## How it works

```
Phone ──Wi-Fi──▶ ESP8266 (web page at 192.168.4.1)
                    │  TX0 / GPIO1 ──▶ UNO RX / D0   (9600 baud)
                    │  GND ─────────▶ GND
                    ▼
               Arduino UNO ──▶ P10 panel (DMD2)  +  buzzer on D2
```

## Serial commands (ESP8266 → UNO)

| Command | Action |
|---|---|
| `SET,n` | Set the count to n (0–99) |
| `BUZ,s` | Set the buzzer time to s seconds (0–60). Buzzer version only |
| `START` | Start or resume the countdown |
| `HOLD` / `PAUSE` | Pause the countdown |
| `RESET` | Go back to the set value |

Each command ends with a newline.

## Libraries

- UNO: [DMD2](https://github.com/freetronics/DMD2) (uses the `Arial_Black_16` font)
- ESP8266: the ESP8266 Arduino core (`ESP8266WiFi`, `ESP8266WebServer`)

## Notes

- Upload the UNO sketch **before** you connect the ESP8266 TX to UNO D0. D0 is also the USB programming line.
- The ESP8266 must not print debug text to `Serial`, because everything on UART0 goes to the UNO.
- The default Wi-Fi password in both ESP sketches is `12345678`. Change `AP_PASSWORD` before you install a timer anywhere public.

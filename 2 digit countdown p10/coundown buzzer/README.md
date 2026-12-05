# coundown buzzer

2-digit P10 countdown (00–99) where the **buzzer time is set from the web page**. This folder holds both sketches: one for the Arduino UNO and one for the ESP8266.

## Files

| File | Board | Description |
|---|---|---|
| `uno_countdown/uno_countdown.ino` | Arduino UNO | Drives the P10 panel and the buzzer |
| `esp_countdown/esp_countdown.ino` | ESP8266 | Wi-Fi web page that sends commands to the UNO |

## Behaviour

- The countdown runs once per second from the set value.
- The buzzer rings **only** when the count reaches 00, for the number of seconds set on the web page (0 = off, max 60, default 3).

## Wi-Fi and web page

| Setting | Value |
|---|---|
| Wi-Fi name (SSID) | `DTTIMER` |
| Password | `12345678` (change `AP_PASSWORD` in the sketch) |
| Web page | http://192.168.4.1 |

The page has a count field (0–99), a buzzer-time field (0–60 s) and **Set**, **Start**, **Hold** and **Reset** buttons.

## Serial commands (ESP8266 → UNO, 9600 baud)

`SET,n` · `BUZ,s` · `START` · `HOLD` / `PAUSE` · `RESET`

## Hardware

| Item | Connection |
|---|---|
| P10 panel | Standard DMD2 `SPIDMD` wiring on the UNO |
| Buzzer | UNO D2, **active HIGH** (`BUZZER_ACTIVE_HIGH = true`) |
| ESP8266 TX0 / GPIO1 | UNO RX / D0 |
| GND | Common ground |

## Libraries

- UNO: [DMD2](https://github.com/freetronics/DMD2)
- ESP8266: the ESP8266 Arduino core

## Upload

1. Upload `uno_countdown.ino` to the UNO with the ESP8266 disconnected from D0.
2. Upload `esp_countdown.ino` to the ESP8266.
3. Connect ESP8266 TX0 to UNO D0 and the two GNDs, then power both.

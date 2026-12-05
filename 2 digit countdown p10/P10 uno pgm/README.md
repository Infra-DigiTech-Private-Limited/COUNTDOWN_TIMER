# P10 uno pgm

Arduino UNO sketch that shows a 2-digit countdown (00–99) on one P10 LED panel (32 × 16) and sounds a buzzer when it reaches 00.

Use it with the ESP8266 controller in [`../COUNTDOWN_ESP_2DIGIT`](../COUNTDOWN_ESP_2DIGIT/).

## Files

| File | Description |
|---|---|
| `p10_uno_countdown/p10_uno_countdown.ino` | UNO sketch (open this folder in the Arduino IDE) |

## Behaviour

- Counts down once per second from the value it receives with `SET,n`.
- At 00 the display blinks and the buzzer sounds for **3 seconds** (`ALARM_DURATION_MS`).
- Accepts the commands `SET,n`, `START`, `HOLD` / `PAUSE` and `RESET` at 9600 baud on the hardware serial port.

## Hardware

| Item | Connection |
|---|---|
| P10 panel | Standard DMD2 `SPIDMD` wiring on the UNO |
| Buzzer | D2, **active LOW** (`BUZZER_ACTIVE_HIGH = false`) |
| ESP8266 TX0 | UNO RX (D0) |
| GND | Common ground with the ESP8266 |

## Library

- [DMD2](https://github.com/freetronics/DMD2)

## Upload

1. Disconnect the ESP8266 from D0.
2. In the Arduino IDE choose **Arduino Uno**, then upload `p10_uno_countdown.ino`.
3. Reconnect the ESP8266 TX to D0.

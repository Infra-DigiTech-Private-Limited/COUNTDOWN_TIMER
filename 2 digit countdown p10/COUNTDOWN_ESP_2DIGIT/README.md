# COUNTDOWN_ESP_2DIGIT

ESP8266 sketch that creates a Wi-Fi network with a web page for controlling the 2-digit P10 countdown. It sends commands to the Arduino UNO running [`../P10 uno pgm`](../P10%20uno%20pgm/).

## Files

| File | Description |
|---|---|
| `COUNTDOWN_ESP_2DIGIT.ino` | ESP8266 sketch |

## Wi-Fi and web page

| Setting | Value |
|---|---|
| Wi-Fi name (SSID) | `TIMER01` |
| Password | `12345678` (change `AP_PASSWORD` in the sketch) |
| Web page | http://192.168.4.1 |

The page lets you enter a count from 0 to 99 and has **Set**, **Start**, **Hold** and **Reset** buttons.

| URL | Command sent to UNO |
|---|---|
| `/set?n=..` | `SET,n` |
| `/start` | `START` |
| `/hold` | `HOLD` |
| `/reset` | `RESET` |

## Wiring

| ESP8266 | Arduino UNO |
|---|---|
| TX0 / GPIO1 | RX / D0 |
| GND | GND |

The link runs at 9600 baud. Don't add `Serial.print` debug lines, because everything on UART0 goes to the UNO.

## Upload

In the Arduino IDE (with the ESP8266 board package installed), select your ESP8266 board and upload `COUNTDOWN_ESP_2DIGIT.ino`.

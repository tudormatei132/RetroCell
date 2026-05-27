# RetroCell

A bare-metal mini operating system for the ATmega328P microcontroller, featuring a cooperative scheduler, Nokia 5110 display UI, GSM telephony, and several built-in apps.

## Hardware

| Component | Details |
|---|---|
| MCU | ATmega328P @ 16 MHz |
| Display | Nokia 5110 (84×48px, PCD8544, SPI) |
| RTC | DS3231 (software I²C on PC4/PC5) |
| GSM | SIM800L (UART0 9600 baud, PD0/PD1) |
| Input | 5-button resistor ladder on ADC0 (PC0) |
| Buzzer | Passive buzzer on PD3 (Timer2 CTC toggle) |
| Backlight | PWM on PD5 (Timer0 Fast PWM) |

## Features

- **Clock** — displays and sets time + date (HH:MM:SS, DD/MM/YY) backed by DS3231
- **Music** — plays a song stored in PROGMEM through the buzzer
- **Snake** — playable Snake game with sound effects and pause menu
- **Phone** — dial any number with 5-button input, active call management
- **SMS Inbox** — list, read, and auto-delete messages from SIM storage
- **Incoming calls** — non-blocking RING detection, ringtone via buzzer, one-button reject
- **Brightness** — adaptive (ADC light sensor) or manual PWM backlight control
- **Sleep** — SLEEP_MODE_PWR_DOWN after 30 s idle, wake on button press via PCINT1


## Build & Flash

Requires [PlatformIO](https://platformio.org/).

```bash
pio run                  # build
pio run --target upload  # flash
```


## Wiring

| Signal | Pin |
|---|---|
| Nokia CLK | PB5 |
| Nokia DIN | PB3 |
| Nokia CE | PB2 |
| Nokia RST | PD6 |
| Nokia DC | PD7 |
| DS3231 SCL | PC4 |
| DS3231 SDA | PC5 |
| SIM800L TX → RX | PD0 |
| SIM800L RX ← TX | PD1 |
| Buttons (ladder) | PC0 |
| Buzzer | PD3 |
| Backlight PWM | PD5 |

> **SIM800L power:** requires a dedicated 3.4–4.4 V supply capable of ~2 A peaks. Do not power from the Arduino 5 V pin.

## Configuration

Set your SIM PIN in `src/gsm.c`:
```c
#define GSM_SIM_PIN  "0000"
```
If your SIM has no PIN, leave it as-is — the init sequence detects `+CPIN: READY` and skips the unlock step.

# PicoNav
![Platform](https://img.shields.io/badge/Platform-Raspberry%20Pi%20Pico-red)
![Language](https://img.shields.io/badge/Language-C%2B%2B-blue)
![CAD](https://img.shields.io/badge/CAD-Onshape-orange)
![Status](https://img.shields.io/badge/Status-In%20Development-yellow)

[CAD design ](https://cad.onshape.com/documents/691eec64c1d640c89740fbd9/w/350c37ef7693d5af9a8f9a4c/e/a13e511df7be747c2fcfc565)

A small handheld GPS I'm building with a Raspberry Pi Pico. It has a touch screen, a compass, a barometer, an SD card for logging, and a LoRa radio to send my position to a second module or my mobile phone.

The board is a stack: only the pcbwith a few spacers and the backplate is also another pcb 

**Status:** the firmware isn't tested on the real board yet. 

## What it does

- Shows position, speed, satellites, HDOP and time (Qatar time, UTC+3)
- Compass with a needle
- Altitude from GPS and from the barometer (the barometer gets its sea level from the GPS once)
- Trip stats: distance, max speed, average speed, moving time
- Save a waypoint, then it shows the distance, the bearing and an arrow to it
- Logs the track to the SD card every 5 seconds
- Sends my position over LoRa every 15 seconds and shows how far the other module is (if any)
- Battery voltage and percent

## Parts

| Part | Used for |
|---|---|
| Raspberry Pi Pico | brain |
| NEO-6M GPS module + antenna | position |
| ILI9341 2.8" SPI screen with XPT2046 touch | screen and touch |
| QMC5883L | compass |
| BMP280 | pressure, temperature, altitude |
| microSD module | track log |
| E22-900T22D (UART) | LoRa |
| LiPo, switch, 1N5819 diode | power |
| 2 x 100k resistors, 100nF cap | battery voltage divider |

Currently i am not going to use any battery because it is stupidly expensive to ship any battery in Qatar(where i live) and there are no local alternates also  so i am just goinnf to use usb poer

## Pins

| What | Pico pin |
|---|---|
| Screen CS / DC / RST | GP17 / GP20 / GP21 |
| Touch CS | GP22 |
| SD card CS | GP13 |
| SPI | GP16 MISO, GP18 SCK, GP19 MOSI |
| I2C (compass + barometer) | GP4 SDA, GP5 SCL |
| GPS | GP0 / GP1 (Serial1) |
| LoRa | GP8 / GP9 (Serial2), AUX GP7, M0 GP10, M1 GP11 |
| Battery divider | GP26 |



## To do

- Load the saved waypoint again after a restart
- Real compass calibration
- Charger on the board
- Sun and moon positions, satellite passes
- Offline map (the Pico probably doesn't have enough RAM, so maybe an ESP32 later)

## Credits

- The feature ideas came from looking at [IceNav v3](https://github.com/jgauchia/IceNav-v3) and [pocket-esp32-gps](https://github.com/snacsnoc/pocket-esp32-gps). I didn't copy any of their code.
- Libraries: Adafruit GFX, Adafruit ILI9341, XPT2046_Touchscreen, TinyGPSPlus, Adafruit BMP280, QMC5883LCompass.
- The code was written with help from AI (Claude).

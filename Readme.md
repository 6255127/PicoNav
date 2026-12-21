# PicoNav
![Platform](https://img.shields.io/badge/Platform-Raspberry%20Pi%20Pico-red)
![Language](https://img.shields.io/badge/Language-C%2B%2B-blue)
![CAD](https://img.shields.io/badge/CAD-Onshape-orange)
![Status](https://img.shields.io/badge/Status-In%20Development-yellow)



<img width="790" height="524" alt="Screenshot 2026-12-09 111909" src="https://github.com/user-attachments/assets/b79530c2-7bfd-4840-8caf-c1f56ed547c6" />
.

[CAD design ](https://cad.onshape.com/documents/691eec64c1d640c89740fbd9/w/350c37ef7693d5af9a8f9a4c/e/a13e511df7be747c2fcfc565)


A small handheld GPS I'm building with a Raspberry Pi Pico. It has a touch screen, a compass, a barometer, an SD card for logging, and a LoRa radio to send my position to a second module or my mobile phone.

The board is a stack: only the PCB with a few spacers and the backplate is also another pcb 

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

## PCB
<img width="479" height="721" alt="Screenshot 2026-12-09 103300" src="https://github.com/user-attachments/assets/548f4757-5d35-43e6-8fc3-1eecc85b0048" />
<img width="333" height="557" alt="Screenshot 2026-12-09 103307" src="https://github.com/user-attachments/assets/4d09474c-184c-423b-acf1-b547d091475f" />

- 2 layers, portrait, about 65 x 105 mm so it fits one hand
- 8 mounting holes (H1 to H8), rounded corners
- GPS and LoRa both on the top edge, as far apart as possible, with the LoRa antenna sticking up off the board
- The Pico is on the left with its USB port on the board edge
- Screen sits in the middle, plugged into headers on both sides
- microSD is bottom left, battery connector and power switch on the bottom edge
- Compass and barometer are on the right side, away from the battery wires
- Ground pour on both layers
- Female headers for the Pico and the modules
- Silkscreen has pin labels on the headers (microSD, BAT, BMP280, QMC5883L, PWR)
## Assembly
<img width="956" height="745" alt="Screenshot 2026-12-21 145304" src="https://github.com/user-attachments/assets/98fb4cd0-4ccc-455f-82d6-4f91e75018e8" />



Initially i was planning to use another acrylic sheet as backplate but then i realized that i am going to have extra PCB so i can just them as a bacplate and i think the   PCB  s stacked using spacers like this looks really cool but i made a case also if i wanted to use that

## Case
<img width="1000" height="770" alt="image" src="https://github.com/user-attachments/assets/79132d9d-87ca-4aa4-a50f-97b72db69df3" />


## BOM

| Ref | Part | Notes | Qty | Unit $ | Total $ | Link |
|---|---|---|---|---|---|---|
| U1 | Raspberry Pi Pico | RP2040 board | 1 | 4.50 | 4.50 | [search](https://www.aliexpress.com/wholesale?SearchText=Raspberry+Pi+Pico+RP2040+with+header) |
| - | Female header 1x20 2.54mm | sockets for the Pico (2 rows) | 2 | 0.50 | 1.00 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x20) |
| U2 | E22-900T22D LoRa module | UART version. Frequency band must be legal where you live | 1 | 14.00 | 14.00 | [search](https://www.aliexpress.com/wholesale?SearchText=E22-900T22D+LoRa+module) |
| - | Female header 1x7 2.54mm | for U2 (M0 M1 RXD TXD AUX VCC GND) | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x7) |
| - | LoRa antenna |  | 1 | 2.00 | 2.00 | [search](https://www.aliexpress.com/wholesale?SearchText=915MHz+SMA+LoRa+antenna) |
| J2 | GPS module NEO-6M | With active antenna and cable (check the antenna is included) | 1 | 7.00 | 7.00 | [search](https://www.aliexpress.com/wholesale?SearchText=NEO-6M+GPS+module+with+antenna) |
| - | Female header 1x4 2.54mm | for J2 | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x4) |
| J3 | QMC5883L compass module | I2C. Some "HMC5883L" boards are really QMC | 1 | 2.00 | 2.00 | [search](https://www.aliexpress.com/wholesale?SearchText=QMC5883L+compass+module) |
| - | Female header 1x5 2.54mm | for J3 | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x5) |
| J4 | BMP280 barometer module | I2C. 3.3V version | 1 | 1.50 | 1.50 | [search](https://www.aliexpress.com/wholesale?SearchText=BMP280+3.3V+module) |
| - | Female header 1x6 2.54mm | for J4 | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x6) |
| J5 | ILI9341 2.8 in SPI screen with XPT2046 touch | 14 pin | 1 | 9.00 | 9.00 | [search](https://www.aliexpress.com/wholesale?SearchText=ILI9341+2.8+inch+SPI+touch+screen) |
| - | Female header 1x14 2.54mm | for J5 | 1 | 0.60 | 0.60 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x14) |
| J8 | microSD SPI module | 6 pin | 1 | 1.00 | 1.00 | [search](https://www.aliexpress.com/wholesale?SearchText=micro+SD+SPI+module) |
| - | Female header 1x6 2.54mm | for J8 | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=2.54mm+female+header+1x6) |
| - | microSD / TF card | 16 to 32 GB. FAT32 | 1 | 5.00 | 5.00 | [search](https://www.aliexpress.com/wholesale?SearchText=micro+SD+card+16GB) |
| J1 | JST connector for the battery | 2 pin. Match the battery plug | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=JST+PH+2.0+2+pin+connector) |
| - | LiPo battery | 1500 to 2000 mAh with JST plug | 1 | 6.00 | 6.00 | [search](https://www.aliexpress.com/wholesale?SearchText=3.7V+LiPo+2000mAh+JST) |
| SW1 | Slide switch | Power on/off | 1 | 0.30 | 0.30 | [search](https://www.aliexpress.com/wholesale?SearchText=SS12D00+slide+switch) |
| D1 | 1N5819 Schottky diode | Battery to VSYS | 1 | 0.10 | 0.10 | [search](https://www.aliexpress.com/wholesale?SearchText=1N5819+diode) |
| R1 R2 | Resistor 100k | Battery divider. 1/4 W | 2 | 0.05 | 0.10 | [search](https://www.aliexpress.com/wholesale?SearchText=100k+ohm+resistor+1%2F4W) |
| C1 | Capacitor 100nF | Ceramic. Battery divider | 1 | 0.05 | 0.05 | [search](https://www.aliexpress.com/wholesale?SearchText=100nF+ceramic+capacitor) |
| C3 | Capacitor 100nF | Ceramic. LoRa 3V3 | 1 | 0.05 | 0.05 | [search](https://www.aliexpress.com/wholesale?SearchText=100nF+ceramic+capacitor) |
| C2 | Capacitor 10uF 16V | Electrolytic. LoRa 3V3 | 1 | 0.10 | 0.10 | [search](https://www.aliexpress.com/wholesale?SearchText=10uF+16V+electrolytic+capacitor) |
| H1-H8 | M3 standoff | About 10 to 12 mm. Check clearance | 8 | 0.25 | 2.00 | [search](https://www.aliexpress.com/wholesale?SearchText=M3+standoff+10mm) |
| - | M3 screw | 16 for 8 spacers. Plastic near the compass | 16 | 0.10 | 1.60 | [search](https://www.aliexpress.com/wholesale?SearchText=M3+nylon+screw) |
| - | PCB | Main board (KiCad). Maker sells 5, the spare is the back plate | 1 | 5.00 | 5.00 | [search](https://jlcpcb.com) |
| - | Hookup wire / solder / heat shrink | Misc | 1 | 2.00 | 2.00 | [search](https://www.aliexpress.com/wholesale?SearchText=hookup+wire+kit) |
| - | Battery charger (TP4056 board or outside charger) | There is no charger on the PCB | 1 | 1.00 | 1.00 | [search](https://www.aliexpress.com/wholesale?SearchText=TP4056+charging+module+type+c) |
| - | PCB back plate | Spare board from the same batch, no extra cost | 1 | 0.00 | 0.00 | [search](https://jlcpcb.com) |
| - | 3D printed case | Optional. Current design is an open stack, no case | 1 | 3.00 | 3.00 | [search](https://www.aliexpress.com/wholesale?SearchText=PETG+filament+1kg) |
| - | M3 heat-set inserts | Optional, only for a printed case | 8 | 0.10 | 0.80 | [search](https://www.aliexpress.com/wholesale?SearchText=M3+heat+set+inserts) |
| - | M3 screw for case | Optional, only for a printed case | 8 | 0.10 | 0.80 | [search](https://www.aliexpress.com/wholesale?SearchText=M3+screw+8mm) |
| - | Antenna extension / SMA bulkhead | Optional, only for a printed case | 1 | 2.00 | 2.00 | [search](https://www.aliexpress.com/wholesale?SearchText=SMA+female+bulkhead+pigtail) |
| | **TOTAL** | | | | **74.30** | |

## Credits

- The feature ideas came from looking at [IceNav v3](https://github.com/jgauchia/IceNav-v3) and [pocket-esp32-gps](https://github.com/snacsnoc/pocket-esp32-gps). I didn't copy any of their code.
- Libraries: Adafruit GFX, Adafruit ILI9341, XPT2046_Touchscreen, TinyGPSPlus, Adafruit BMP280, QMC5883LCompass.
- The code was written with help from AI (Claude).

# Hardware

## Parts

| Part | Details | Status |
| --- | --- | --- |
| Raspberry Pi Pico 2 | RP2350, 4 MB QSPI flash ([product page](https://www.raspberrypi.com/products/raspberry-pi-pico-2/)), soldered male headers, micro-USB. No Wi-Fi or Bluetooth. BOOTSEL button readable in software. | Owned |
| [Waveshare Pico-Audio](https://waveshare.com/wiki/Pico-Audio), original version | PCM5101A DAC, APA2068 speaker amp, 3.5 mm jack, 4-wire speaker header, speaker volume trimmer. Female header for the Pico, male header for stacking. Connectors are on the male-pin side. | Owned |
| Loudspeakers | Two, included with the audio board, stereo connector, 8 Ω, 5 W. See dimensions below. | Owned |
| Potentiometer | Mono, 3 pins, value unknown | Owned |
| Basic components | Jumper wires, resistors, capacitors, push buttons, breadboard | Owned |
| [Waveshare Pico-LCD-1.3](https://www.waveshare.com/wiki/Pico-LCD-1.3) | 240x240 colour screen (ST7789), joystick and 4 keys, female header. Supported, optional. | Owned |

### Loudspeaker dimensions

| Measure | Value |
| --- | --- |
| Length | 99.4 mm |
| Width | about 45 mm |
| Screw hole spacing | 92 x 36 mm |
| Depth | 21.8 mm |
| Screw flange from back face | 11.5 mm, flange included |
| Depth in front of the flange | 10.3 mm (21.8 − 11.5) |

The screw holes are not flush: the flange sits partway down the side.

### Volume reference

Volume levels in `tuning.h` are tuned against this setup:

- Pico-Audio trimmer at its factory midpoint, as it came out of the box.
- The two included loudspeakers.

With it, a volume of -12 dB is low but audible. `VOLUME_MIN_DB` in `tuning.h` is set lower, a starting guess to tune by ear. Nothing here was measured. Moving the trimmer or changing the speaker shifts the range: retune `VOLUME_MIN_DB`.

## Pins and breadboard wiring

The audio board needs 6 connections and does not use GP22. Signals come from the [Waveshare Pico-Audio wiki](https://waveshare.com/wiki/Pico-Audio), pin numbers from the [official Pico 2 pinout](https://github.com/raspberrypi/documentation/blob/master/documentation/asciidoc/microcontrollers/pico-series/images/pico-2-r4-pinout.svg). Checked 27 November 2026; the schematic wiring was not checked.

| Signal | Pico GPIO | Pico pin no. |
| --- | --- | --- |
| VSYS (power input) | n/a | 39 |
| GND | n/a | 38 |
| 3V3 | n/a | 36 |
| DIN (audio data) | GP26 | 31 |
| BCK (bit clock) | GP27 | 32 |
| LRCK (left/right clock) | GP28 | 34 |

- GP26 to GP28 are the Pico's only exposed analog inputs, so the potentiometer can't be read as analog.
- The screen's GPIOs don't clash with the audio board's. GP0, GP1, GP4 to GP7, GP14 and GP22 are used by neither.
- For breadboard testing, put the Pico on the breadboard. Join the 6 pins to the same positions on the audio board's top sockets with male-to-male jumpers.

### Screen

Optional. Turned half a turn from Waveshare's demo, keys on the left:

| Seen by the user | Waveshare name |
| --- | --- |
| Keys, top to bottom | Y, X, B, A |
| Joystick up / down | down / up |
| Joystick left / right | right / left |

- SPI clock limit: `SPI_BAUD` in [lcd.cpp](../src/lcd.cpp).
- Keys and joystick connect to ground, using the internal pull-ups.

### Screen pins

The names are Waveshare's: the turned screen swaps up and down, and left and right (table above). GPIOs match the [Waveshare Pico-LCD-1.3 wiki](https://www.waveshare.com/wiki/Pico-LCD-1.3) and [Waveshare's demo code](https://github.com/waveshare/Pico_code/blob/HEAD/Python/Pico-LCD-1.3/Pico-LCD-1.3.py). Pin numbers are from the official Pico 2 pinout.

| Signal | Pico GPIO | Pico pin no. |
| --- | --- | --- |
| DC (data/command) | GP8 | 11 |
| CS (chip select) | GP9 | 12 |
| CLK (clock) | GP10 | 14 |
| DIN (data) | GP11 | 15 |
| RST (reset) | GP12 | 16 |
| BL (backlight) | GP13 | 17 |
| Key A | GP15 | 20 |
| Key B | GP17 | 22 |
| Key X | GP19 | 25 |
| Key Y | GP21 | 27 |
| Joystick up | GP2 | 4 |
| Joystick down | GP18 | 24 |
| Joystick left | GP16 | 21 |
| Joystick right | GP20 | 26 |
| Joystick press | GP3 | 5 |

## Sources

- [Pico 2 datasheet](datasheets/pico-2-datasheet.pdf): analog inputs, no wireless
- [Raspberry Pi BOOTSEL button example](https://github.com/raspberrypi/pico-examples/blob/HEAD/picoboard/button/button.c)
- [Waveshare Pico-Audio product page](https://www.waveshare.com/product/raspberry-pi/boards-kits/pico-audio.htm): headers and onboard parts
- [Waveshare Pico-LCD-1.3 product page](https://www.waveshare.com/pico-lcd-1.3.htm): screen header and controls
- [ST7789V datasheet](https://www.rhydolabz.com/documents/33/ST7789.pdf): serial timing, reset, scan direction
- [Speaker set 100 x 45 x 21 mm](https://www.anodas.lt/en/speaker-5w-8w-100x45x21mm-2pcs-waveshare-14595) and [hole spacing 92 x 36 mm](https://www.pishop.ca/product/waveshare-8-5w-speaker/): Waveshare 14595 listings
- [Waveshare Pico-Audio package listing](https://www.waveshare.com/pico-audio.htm): speaker rating, 8 Ω, 5 W (lists quantity 1)
- [Anodas listing](https://www.anodas.lt/en/audio-expansion-2x-speaker-5w-for-raspberry-pi-pico-waveshare-20167): two speakers

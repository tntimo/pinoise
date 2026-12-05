# pinoise

A bedside noise generator for tinnitus. Built from a Raspberry Pi Pico 2 and Waveshare boards.

![Testbed prototype: the Pico boards with the screen on, between the two loudspeakers in a temporary cardboard case](docs/testbed-prototype.webp)

The testbed prototype, in a temporary cardboard case.

## Use

Power the device over USB and it starts playing.

With the screen, held with the four keys on the left:

<img src="docs/screen.png" alt="The screen: key icons on the left, then a volume bar for the whole mix and one each for brown noise, rain and thunder" width="240">

| Control | Action |
| --- | --- |
| Joystick left / right | Select the whole mix (`ALL`) or a sound |
| Joystick up / down | Change its volume (hold to repeat) |
| Top key (power icon) | Switch it off or on |
| Second key (bulb icon) | Turn the display off |
| Third key (waves icon) | Switch between volumes and animation |

The display also turns off when idle. Press any key or the joystick to wake it.

### Animation

Slow changes of the sound; your volumes stay as set. Same controls.

| Bar | Sets |
| --- | --- |
| `WOBBLE` | How far the sounds swell and sink |
| `SPEED` | How fast |
| `FADE` | The final volume change: 32 is none, lower ends quieter, higher louder |
| `MINUTES` | Time to get there, from your set volume at switch-on |

These settings are saved. Wobble and fade start over when you power the device, or switch `ALL` off and on.

## Status

Work in progress, see the [plan](docs/plan.md).

- Brown noise, a rain loop and random thunder, mixed.
- A volume and an on/off switch for the whole mix and for each sound.
- Animation: a wobble of the sounds and a fade after switching on.
- Settings remembered across power cycles.
- Optional screen and joystick, with automatic display off.

## Supported hardware

- Raspberry Pi Pico 2
- Waveshare Pico-Audio (original version) with its two loudspeakers
- Waveshare Pico-LCD-1.3 (optional)

Parts and wiring: [docs/hardware.md](docs/hardware.md).

## Build

Requires the [Raspberry Pi Pico SDK](https://www.raspberrypi.com/documentation/microcontrollers/c_sdk.html) and CMake.

1. Open the folder in VS Code with the Raspberry Pi Pico extension and build, or run CMake with `PICO_SDK_PATH` set.
2. Hold BOOTSEL while plugging the Pico into USB.
3. Copy `build/pinoise.uf2` to the drive that appears.

To change or add sounds, see [sounds/README.md](sounds/README.md). Default volumes are in [tuning.h](src/tuning.h).

---

More in [requirements](docs/requirements.md) and [theory](docs/theory.md). License: [LICENSE](LICENSE).

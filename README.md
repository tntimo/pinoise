# pinoise

A standalone bedside noise generator for tinnitus, running on a Raspberry Pi Pico 2. It plays brown noise, with a rain loop and random thunder, through two small loudspeakers, with no phone needed.

The volume you set is remembered, so the device starts at the same level after being unplugged.

## Status

Work in progress. See [docs/plan.md](docs/plan.md).

- Brown noise mixed with a rain loop and random thunder through the Pico-Audio board.
- With the Pico-LCD-1.3: a bar for the whole mix and one per channel, set with the joystick, a key to switch each on or off, and a display that turns off when idle.
- Volumes and on/off switches are remembered across power cycles.
- The channels of the mix (generators, loops, stingers) are set in `tuning.h`, each with its own default level, and stingers with their own gaps.
- The BOOTSEL button on the Pico cycles all on, the samples alone and all off (test only).
- Hardware in use: the Pico 2, the Pico-Audio board with its speakers and, optionally, the screen. The potentiometer is not used.

## Supported hardware

Only this exact set is supported:

- Raspberry Pi Pico 2 (RP2350)
- Waveshare Pico-Audio (original version) with its two 8 Ω, 5 W loudspeakers
- Waveshare Pico-LCD-1.3 (optional): screen, joystick and buttons

Wiring: [docs/hardware.md](docs/hardware.md).

## Build

Requires the [Raspberry Pi Pico SDK](https://www.raspberrypi.com/documentation/microcontrollers/c_sdk.html) and CMake. The target board is `pico2`.

1. Open the folder in VS Code with the Raspberry Pi Pico extension and build, or run CMake with `PICO_SDK_PATH` set.
2. Hold BOOTSEL while plugging the Pico into USB.
3. Copy `build/pinoise.uf2` to the drive that appears.

The sound files are already converted and committed. To change or add sounds, see [sounds/README.md](sounds/README.md).

## Use

Power the device over USB. It starts at once, as it was last set: at first, the mix of brown noise, rain and random thunder.

With the screen, held with the four keys on the left:

| Control | Action |
| --- | --- |
| Joystick left / right | Select a bar: `ALL` (the whole mix) or a channel |
| Joystick up / down | Raise or lower its volume (hold to repeat) |
| Top key (power icon) | Switch it off and on again, keeping its volume |
| Second key (bulb icon) | Turn the display off |
| Other two keys | Not used yet |

The display also goes off after a minute without a press. Any key or the joystick turns it back on, without doing anything else.

Volumes and switches are saved 2 seconds after the last change.

The BOOTSEL button works with or without the screen. It cycles: all on, the samples alone (no noise), all off.

Channels and default volumes are set in `tuning.h`. Saved settings win over the defaults, until you change the list of channels or erase the flash (`picotool erase`, then flash again).

## Documentation

See [docs/](docs/): [plan](docs/plan.md), [requirements](docs/requirements.md), [hardware](docs/hardware.md), [sounds](sounds/README.md).

## License

See [LICENSE](LICENSE).

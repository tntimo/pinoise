# pinoise

A standalone bedside noise generator for tinnitus, running on a Raspberry Pi Pico 2. It plays brown noise, with a rain loop and random thunder, through two small loudspeakers, with no phone needed.

The volume you set is remembered, so the device starts at the same level after being unplugged.

## Status

Work in progress. See [docs/plan.md](docs/plan.md).

- Brown noise mixed with a rain loop and random thunder at a fixed low volume through the Pico-Audio board.
- The channels of the mix (generators, loops, stingers) are set in `tuning.h`, each with its own level, and stingers with their own gaps.
- The BOOTSEL button on the Pico cycles the full mix, the samples alone and silence (test only).
- Hardware in use: the Pico 2 and the Pico-Audio board with its speakers. The screen, joystick and potentiometer are not used yet.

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

1. Power the device over USB. The mix of brown noise, rain and random thunder starts at once.
2. Press the BOOTSEL button to cycle: the full mix, the samples alone (no noise), silence.

The volume and the channels of the mix are constants in `tuning.h`: change them and rebuild.

## Documentation

See [docs/](docs/): [plan](docs/plan.md), [requirements](docs/requirements.md), [hardware](docs/hardware.md), [sounds](sounds/README.md).

## License

See [LICENSE](LICENSE).

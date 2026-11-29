# pinoise

A standalone bedside noise generator for tinnitus, running on a Raspberry Pi Pico 2. It plays brown or gray noise through two small loudspeakers, with no phone needed.

The volume you set is remembered, so the device starts at the same level after being unplugged.

## Status

Work in progress. See [docs/plan.md](docs/plan.md).

- Brown noise mixed with a rain loop and random thunder at a fixed low volume through the Pico-Audio board (not yet heard on the device).
- The BOOTSEL button on the Pico turns the noise on and off (test only).

## Supported hardware

Only this exact set is supported:

- Raspberry Pi Pico 2 (RP2350)
- Waveshare Pico-Audio (original version) with its two 8 Ω, 5 W loudspeakers
- Waveshare Pico-LCD-1.3 (optional): screen, joystick and buttons

Without the screen, a mono potentiometer and a push button are used instead.

Wiring: [docs/hardware.md](docs/hardware.md).

## Build

Requires the [Raspberry Pi Pico SDK](https://www.raspberrypi.com/documentation/microcontrollers/c_sdk.html) and CMake. The target board is `pico2`.

1. Open the folder in VS Code with the Raspberry Pi Pico extension and build, or run CMake with `PICO_SDK_PATH` set.
2. Hold BOOTSEL while plugging the Pico into USB.
3. Copy `build/pinoise.uf2` to the drive that appears.

## Use

1. Power the device over USB. Brown noise starts at once.
2. Set the volume with the joystick (up/down) or the potentiometer.
3. Switch noise type and turn playback on or off with the buttons.

## Documentation

See [docs/](docs/): [plan](docs/plan.md), [requirements](docs/requirements.md), [hardware](docs/hardware.md).

## License

See [LICENSE](LICENSE).

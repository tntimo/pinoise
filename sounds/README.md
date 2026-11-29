# Sounds

- `original/`: source recordings in `loops/` and `stingers/`, and the one table of their licenses.
- `qoa/`: the conversion script [make-qoa.sh](qoa/make-qoa.sh) and the files it writes, in `loops/` and `stingers/` like `original/`. Each output keeps the name of its original, which links it to its license row. Each sound gets two files:
  - `<name>.qoa`: the firmware audio.
  - `<name>.loudness`: its measured level (ffmpeg EBU R128: integrated LUFS, loudness range, true peak). Sounds differ a lot in level, so the mixer needs this to match them. A sound is not used without it.

The script needs ffmpeg and gcc. It builds the encoder from [third_party/qoa/](../third_party/qoa/README.md). With MSYS2: `pacman -S mingw-w64-ucrt-x86_64-ffmpeg mingw-w64-ucrt-x86_64-gcc`.

Run `sounds/qoa/make-qoa.sh` to convert everything.

# IgnitionDC

A Sega Dreamcast port of *Ignition*, the 1997 PC racing game by Unique
Development Studios. IgnitionDC builds on the [Ignition reimplementation by xesf](https://github.com/xesf/ignition).

[Português](README.pt-BR.md)

> Building a playable CDI requires your own copy of *Ignition* for PC. The
> build extracts and packages the original game files on your computer.

## Features

- Races render at 320×240 and display at 640×480.
- The build caps the frame rate at 30 FPS and shows the measured FPS on screen.
- Stereo sound effects use the Dreamcast AICA at 22.05 kHz and mute during pause.
- Dreamcast controller support, an in-game button guide, Brazilian Portuguese,
  and VMU saves.

## Requirements

On Linux or WSL2, install a native C compiler, GNU Make, Python 3,
[KallistiOS](https://github.com/KallistiOS/KallistiOS) with the SH-4 toolchain,
and [mkdcdisc](https://gitlab.com/simulant/mkdcdisc). The port was built with
KallistiOS 2.2.3, SH-ELF GCC 13.2.0, and mkdcdisc 0.0.4.

## Building

```bash
git clone https://github.com/pedrobatistalopes/IgnitionDC.git
cd IgnitionDC
source /path/to/kos/environ.sh
./build.sh "/path/to/Ignition.cue"
```

Keep the files referenced by the CUE alongside it. You can also pass an
already extracted game directory containing `LEVELS/CANADA/CANADA.PIC`.
Use `KOS_BASE` to point to your KallistiOS installation if you haven't sourced
its environment. Set `MKDCDISC` to the executable path if it is outside `PATH`.

The generated disc is `build-dreamcast/320x240-fps/ignition-320x240-fps.cdi`.
Open it in [Flycast](https://github.com/flyinghead/flycast) or burn it to a CD-R
for a Dreamcast with MIL-CD support. See the [Dreamcast build guide](platforms/dreamcast/README.md)
for additional build options.

## License

IgnitionDC source code is available under the [GNU GPL v3](LICENSE).
The original game data belongs to its respective rights holders.

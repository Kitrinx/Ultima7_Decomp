# Origin Sound System Drivers (`U7STRAX.DRV`)

`U7STRAX.DRV` is Origin's external music driver archive for *The Black Gate* (loaded by `U7.EXE`, `INTRO.EXE`, and `MAINMENU.EXE`, and also shipped identically as `MAINMENU.DRV` in *Serpent Isle*).

It is a standard Origin Flex archive containing two real-mode driver images. At startup, `LoadSoundDriver` loads record `MusicDevice - 1` on a paragraph boundary and dispatches into it through the 13 entry-point offsets stored in its first 26 bytes (`describe`, `init`, `shutdown`, `timer`, `note`, `control`, `pitch`, `program`, `port`, `sysex`, `releaseChannel`, and `claimChannel`).

| File | Record | Size | Description |
| --- | --- | ---: | --- |
| `U7STRAX.ASM` | Header | 144 B | Flex archive header and two-record directory table |
| `MT32DRV.ASM` | 0 | 1,207 B | Roland MT-32 / LAPC-I driver via MPU-401 UART mode |
| `ADLIBDRV.ASM` | 1 | 4,028 B | AdLib (YM3812 / OPL2) FM synthesis driver (melodic and rhythm modes) |

Instrument timbre banks are loaded separately from `U7VOICE.FLX` (in-game) or `U7INTRO.TIM` (introduction and main menu). See [BUILD.md](BUILD.md) for build instructions.

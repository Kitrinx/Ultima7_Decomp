# Ultima VII Part Two: Serpent Isle, portable

A port of the reconstructed Ultima VII Part Two: Serpent Isle source (originally 16-bit Borland
C++ for DOS) to modern systems, built the same way as the Black Gate port beside it. The game
code talks to the machine only through a small platform layer; the first backend uses
[libmatoya](https://github.com/snowcone-ltd/libmatoya) for the window, input, video, audio and
files, [Munt](https://github.com/munt/munt) to emulate the Roland MT-32 and
[Nuked OPL3](https://github.com/nukeykt/Nuked-OPL3) to emulate the AdLib, for music and sound
effects.

**Status: in progress.** The program does not link yet. Everything below about running it
follows the Black Gate port and is untested for Serpent Isle until said otherwise.

Everything needed to build is in this folder and the shared folders beside it. You supply the
game data and, optionally, the MT-32 ROMs.

## Layout

```text
ultima7-portable/Serpent Isle/
  CMakeLists.txt         the build
  cmake/Libmatoya.cmake  builds libmatoya with its own makefiles
  game/                  the game: .c files are C, .cpp files are C++, as originally written
  game/serpent/          the launcher (SERPENT.COM)
  game/mainmenu/, intro/, endgame/, shared/   the other programs, and what they share
  game/usecode/          the usecode source (reference, not compiled)
  platform/plat.h        everything the game needs from the host
  platform/matoya/       the libmatoya backend (window, input, audio, files, timing)
  tools/si_new_game.py   sets up a new game with a named Avatar
```

Shared with the Black Gate port, one level up in `ultima7-portable/`:

```text
  third_party/libmatoya/ libmatoya, vendored at a pinned commit (MIT)
  third_party/munt/      Munt's mt32emu library, vendored at a pinned tag (LGPL 2.1+)
  third_party/nuked-opl3/ Nuked OPL3, vendored at a pinned commit (LGPL 2.1+)
  packaging/             the players' README (both games), the macOS Info.plist, notarizing
  assets/icons/          program icons
```

## Requirements

As the Black Gate port (see its README), not yet tried on Linux or Windows:

| | macOS | Linux x64 | Windows x64 |
| --- | --- | --- | --- |
| Compiler | Xcode command line tools (clang) | GCC 11+ or clang 14+ | clang-cl, from Visual Studio 2022 with "C++ Clang tools for Windows" |
| Build tools | CMake 3.20+, make | CMake 3.20+, make | CMake 3.20+, Ninja and nmake (both come with Visual Studio) |
| Extra | | `glslangValidator` (Ubuntu/Debian: `glslang-tools`), for libmatoya's shaders | |

## Build

```sh
cmake -S "ultima7-portable/Serpent Isle" -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target serpent
```

On Windows, from an "x64 Native Tools Command Prompt for VS 2022":

```bat
cmake -S "ultima7-portable/Serpent Isle" -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
cmake --build build --target serpent
```

The first build also builds libmatoya (through its own makefile, into
`../third_party/libmatoya/bin/`) and mt32emu (as a CMake subproject). The program is
`build/Serpent` (`build\Serpent.exe` on Windows, the app `build/Serpent.app` on macOS).

Options:

- `-DU7_MT32_ROM_DIR=/path/to/roms` bakes in a default ROM folder (see below).
- `-DCMAKE_BUILD_TYPE=Debug` for debugging.
- `-DU7_RESET_CHECK=ON` (clang, macOS or Linux; for testing only) reports, after each handoff
  between programs, any game global that differs from how the first program found it.

## What you need to supply

**Game data.** A folder holding an installed copy of Serpent Isle, with its `STATIC` folder
(and `GAMEDAT`, if you have a game in progress). File names are matched in any letter case. The
game writes to this folder, so use a copy.

**MT-32 ROMs.** Munt needs the Roland MT-32 control and PCM ROM images (any file names; they
are recognised by content). The game looks in the `U7_MT32_ROMS` folder, else the
`U7_MT32_ROM_DIR` build option, else the game data folder. Without them music and effects play
on the AdLib.

**AdLib.** An OPL3 (Nuked OPL3) at any port, filtered as a Sound Blaster 16's FM output; its
timers run on the program clock, so the drivers detect it as on DOS. `--adlib` picks it even
when the ROMs are found; `--roland` picks the MT-32 (with no ROMs it falls back to the AdLib).

**Sound setup.** `SERPENT.CFG` is the setup the DOS installer wrote: line 1 the music card and
port (`s 388` as shipped), line 2 the speech card's port, IRQ, DMA and `o` for the Sound
Blaster Pro driver (`220 7 1 o`). The game reads line 1 as Roland (`r 330`) when the MT-32
plays and AdLib (`a 388`) otherwise, and with no full speech line it reads `220 7 1 o`, whatever the file says
(`platform/matoya/files.c`). The file on disk is never changed. The in-game audio options
still turn each part off.

## Run

```sh
build/Serpent --data /path/to/serpent
```

- `--data` is the game data folder (or set `U7_DATA`). By default it is the current folder if
  that has `STATIC`, else the folder the program is in (on macOS, the folder holding
  `Serpent.app`), else `Documents/Serpent`. The game checks for its core files at launch and
  names any that are missing or empty.
- This is the launcher, as `SERPENT.COM` was: it runs the main menu, intro, game and endgame in
  turn, in one process and one window, each starting afresh as its own EXE did. Other arguments
  go on to the game, with `p` added.
- `--program <name> <args>` runs one program alone: `si p` for the game (`p` is the flag the
  launcher passes; the game will not start without it), `mainmenu v`, `intro hisss`,
  `endgame hisss`.
- `--help` lists every switch.

The game's own command-line options, as switches (with what SI.EXE took):

| Switch | Original | Effect |
| --- | --- | --- |
| `--cheat` | `manimal` | cheat keys |
| `--cheat-start` | `s` | with `--cheat`: move at once, move anything, an Avatar that can't die, debug output |
| `--speech` | `v` | speech on |
| `--adlib[=port]` | `a` | AdLib music and effects, even when the MT-32 ROMs are found |
| `--roland[=n]` | `r` | Roland MT-32 music and effects (the default when the ROMs are found) |
| `--shape-pool=KB` | `c` | size of the shape cache |
| `--overlay-size` | `b` | report the DOS overlay buffer size, then stop |
| `--version` | `?` | show the version, then stop |

Settings of this port, not in the original:

| Switch | Effect |
| --- | --- |
| `--quiet-weapons` | no crackle from the fire sword and firedoom staff |
| `--mt32-short-waits` | no pauses after MT-32 memory writes (timbre uploads at startup and for sound effects); the emulated MT-32 needs no settle time |

**Starting a new game.** Use the main menu's new game choice. For scripted runs that skip the
menu, this sets one up the way the menu does, and the game builds it on its next start:

```sh
python3 "ultima7-portable/Serpent Isle/tools/si_new_game.py" /path/to/serpent --name Jamie --female --skin 1
```

`--skin` is 0 (fair, the default), 1 or 2 (darkest), as the menu's six portraits. It copies the
current `GAMEDAT` next to the data folder first, because the game deletes it.

Other environment variables:

| Variable | Use |
| --- | --- |
| `U7_MT32_ROMS` | folder holding the MT-32 ROMs |
| `U7_AUDIO_DUMP` | write the mixed audio to this file (raw 16-bit stereo, 48 kHz) |
| `U7_TEST_INPUT` | scripted input for testing (see `platform/matoya/testinput.c`); the window stays hidden and no sound plays |

## Scripted runs

`--tas <script>` plays a script with no window or sound, as fast as the machine allows. Every run
of one build takes the same path, so two builds can be compared run for run. Everything the run
writes goes in its run folder (the script's name with `.run`, or `--tas-out <dir>`), which must be
new or empty; the game folder is only read. `saves <dir>` in the script, or `--tas-saves <dir>`,
starts from a copy of saved games, so a long playthrough can be split into segments.

```
game si
wait 20
key esc
wait 300t
click 160 147
wait 300t
type Avatar
key enter
wait 60t
click 88 183
until conversation within 5000
skip
until ready within 3000
talk 1
answer bye
walk 408 2487 0
checkpoint ashore
quit
```

`checkpoint` writes a screenshot and a state dump, with their digests in `trace.txt`; `dump`
writes the flags, the NPCs or the game's memory. A failed `until` or `expect` ends the run with exit
code 2 and `fail.ppm`. The commands are listed at the top of `platform/matoya/tas.c`.

A run plays the AdLib music path whatever this machine has.

## Dependencies

As the Black Gate port: the libraries are vendored as plain source at fixed versions (see
`../third_party/README.md`). Munt is under the GNU Lesser General Public License 2.1 or later:
if you distribute a binary, you must also make it possible to relink it against a modified
mt32emu, and include `../third_party/munt/mt32emu/COPYING.LESSER.txt`. Nuked OPL3 is under the
same licence (`../third_party/nuked-opl3/LICENSE`).

## Known limitations

- **Null-pointer reads** that the DOS game relied on are served by a fault handler that exists
  only for arm64 macOS, x64 Windows and x64 Linux so far (`platform/matoya/nullpage.c`).
  Elsewhere they crash. Each one found is meant to be fixed in the game code.

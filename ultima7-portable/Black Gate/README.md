# Ultima VII: The Black Gate, portable

This is a port of the reconstructed source of Ultima VII: The Black Gate, originally 16-bit
Borland C++ for DOS, to modern systems. The game reaches the computer only through a small platform
layer, which uses [libmatoya](https://github.com/snowcone-ltd/libmatoya) for the window, input,
video, audio and files. For music and sound effects, [Munt](https://github.com/munt/munt)
emulates the Roland MT-32 and [Nuked OPL3](https://github.com/nukeykt/Nuked-OPL3) emulates the
AdLib.

Everything needed to build is in this folder and the shared folders beside it. You supply the
game data and, if you want MT-32 sound, the MT-32 ROMs.

## Layout

```text
ultima7-portable/Black Gate/
  CMakeLists.txt         the build
  cmake/Libmatoya.cmake  builds libmatoya with its own makefiles
  game/                  the game: .c files are C, .cpp files are C++, as originally written
  game/ultima7/          the launcher (ULTIMA7.COM)
  game/mainmenu/, intro/, endgame/, shared/   the other programs, and what menu and intro share
  game/usecode/          the usecode source (for reference, not compiled)
  platform/plat.h        everything the game needs from the host
  platform/matoya/       the libmatoya backend (window, input, audio, files, timing)
  tools/u7_new_game.py   sets up a new game with a named Avatar
```

Shared with the Serpent Isle port, one level up in `ultima7-portable/`:

```text
  third_party/libmatoya/ a copy of libmatoya at a fixed commit (MIT)
  third_party/munt/      a copy of Munt's mt32emu library at a fixed release (LGPL 2.1+)
  third_party/nuked-opl3/ a copy of Nuked OPL3 at a fixed commit (LGPL 2.1+)
  packaging/             the README for players, the macOS Info.plist and the notarizing script
  assets/icons/          program icons
```

## Requirements

| | macOS (tested) | Linux x64 (tested under WSL2, Ubuntu 24.04) | Windows x64 (tested) |
| --- | --- | --- | --- |
| Compiler | Xcode command line tools (clang) | GCC 11+ or clang 14+ | clang-cl, from Visual Studio 2022 with "C++ Clang tools for Windows" |
| Build tools | CMake 3.20+, make | CMake 3.20+, make | CMake 3.20+, Ninja and nmake (both come with Visual Studio) |
| Extra | | `glslangValidator` (Ubuntu/Debian: `glslang-tools`), for libmatoya's shaders | |

On Linux, libmatoya loads X11, OpenGL or Vulkan, and ALSA when the program starts, so you need a
desktop session with those libraries installed to play.

Under WSL, WSLg provides the window but only offers PulseAudio for sound. If the game starts with
"no audio output", install `libasound2-plugins` and create a `~/.asoundrc` file containing
`pcm.!default { type pulse }` and `ctl.!default { type pulse }`.

## Build

```sh
cmake -S "ultima7-portable/Black Gate" -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target u7
```

On Windows, build from an "x64 Native Tools Command Prompt for VS 2022". Use clang-cl, because
Microsoft's own `cl` rejects some of the game's C++:

```bat
cmake -S "ultima7-portable/Black Gate" -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
cmake --build build --target u7
```

Make sure Git's `usr\bin` folder is not on your `PATH`. libmatoya's makefile needs the `mkdir`
built into `cmd`, and the build fails if it finds Git's version instead.

The first build also builds libmatoya with its own makefile, into
`../third_party/libmatoya/bin/`, and mt32emu as part of the CMake build. The program is `build/Ultima7`
(`build\Ultima7.exe` on Windows, the app `build/Ultima7.app` on macOS).

Options:

- `-DU7_MT32_ROM_DIR=/path/to/roms` sets a default folder for the MT-32 ROMs (see below).
- `-DCMAKE_BUILD_TYPE=Debug` makes a debug build. To look for memory bugs, also add
  `-DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize=alignment"` and the same for
  `CMAKE_CXX_FLAGS`, then run the game with
  `ASAN_OPTIONS=handle_segv=0:handle_sigbus=0:detect_leaks=0`.
- `-DU7_RESET_CHECK=ON` is for testing, and needs clang on macOS or Linux. The menu, intro, game
  and endgame should each start with fresh global variables. This reports any that were not reset.

## What you need to supply

**Game data.** You need a folder holding an installed copy of Ultima VII: The Black Gate, including
its `STATIC` folder and, if you have a game in progress, its `GAMEDAT` folder. Upper and lower
case in file names doesn't matter. The game writes to this folder, so use a copy.

**MT-32 ROMs.** These are optional and not included. Munt needs the control and PCM ROM images
from a Roland MT-32. The files can have any names, because the game recognises them by their
content. It does not use CM-32L ROMs or control ROMs split into halves. It looks in one
folder only: `U7_MT32_ROMS` if that is set, otherwise the `U7_MT32_ROM_DIR` folder chosen when
building, otherwise the game data folder. Without the ROMs, music and effects play on the AdLib.

**AdLib.** The game sees an AdLib card at whichever port it tries. The sound is filtered to match
the FM output of a Sound Blaster 16. `--adlib` uses the AdLib even when the ROMs are found.
`--roland` asks for the MT-32, but still falls back to the AdLib if there are no ROMs.

**Sound setup.** The DOS installer saved its sound settings in `U7.CFG`. This port never changes
that file, but gives the game its own values where needed. The music card is always read as
Roland (`r 330`) when the MT-32 plays and AdLib (`a 388`) otherwise. If the file has no speech
line, the game gets one (`220 7 1`) so that speech works. The code is in
`platform/matoya/files.c`. You can still turn each kind of sound off in the game's audio options.

## Run

```sh
build/Ultima7 --data /path/to/ultima7
```

On macOS, run the program inside the app. It takes the same options:
`build/Ultima7.app/Contents/MacOS/Ultima7 --data /path/to/ultima7`.

- `--data` names the game data folder. You can set `U7_DATA` instead. Without either, the game uses
  the first of these that has a `STATIC` folder: the current folder, the folder the program is in
  (on macOS, the folder holding `Ultima7.app`), then `Documents/Ultima7`. This means you can put
  the program in the game folder and double-click it. At launch it checks for the game's main
  files and names any that are missing or empty.
- On Windows, no console window opens. If you start the game from a terminal, it prints its
  messages there, and you can redirect them to a file or pipe as usual.
- Like the original `ULTIMA7.COM`, this runs the main menu, intro, game and endgame in turn. Here
  they all share one process and one window. Any other arguments are passed on to the game.
- `--program <name> <args>` runs one of those programs alone: `u7 -p` for the game, `mainmenu v`,
  `intro ereiamjh` or `endgame ereiamjh`. The arguments are the ones the launcher passes, and the
  game will not start without its `-p`.
- `--help` lists every switch.
- Alt-Enter (Option-Return on a Mac keyboard) toggles fullscreen.

These switches stand in for the original game's own options. The middle column shows what U7.EXE
took:

| Switch | Original | Effect |
| --- | --- | --- |
| `--cheat` | `ABCD` + Alt-255 | turns on the cheat keys (press F1 in the game to list them) |
| `--cheat-start` | `s` | with `--cheat`: the Avatar can move from the start and can't die, any object can be moved, and debug output is on |
| `--speech` | `v` | turns speech on |
| `--adlib[=port]` | `a` | plays AdLib music and effects, even when the MT-32 ROMs are found |
| `--roland[=n]` | `r` | plays Roland MT-32 music and effects (the default when the ROMs are found) |
| `--shape-pool=KB` | `c` | sets the size of the shape cache |
| `--overlay-size` | `b` | reports the DOS overlay buffer size, then stops |
| `--version` | `?` | shows the version, then stops |

These switches are new in this port:

| Switch | Effect |
| --- | --- |
| `--quiet-weapons` | stops the crackle of the fire sword and firedoom staff, and the hum of the magic sword, Hoe of Destruction, Magebane and Death Scythe |
| `--mt32-short-waits` | skips the pauses in the ending's music that gave a real MT-32 time to load data; the emulated one doesn't need them |

**Starting a new game.** Choose "Start New Game" in the main menu. For scripted runs that skip the
menu, this script does the same job, and the game builds the new game the next time it starts:

```sh
python3 "ultima7-portable/Black Gate/tools/u7_new_game.py" /path/to/ultima7 --name Jamie --female
```

The game deletes the current `GAMEDAT` when it does this, so the script first saves a copy next to
the data folder.

Environment variables:

| Variable | Use |
| --- | --- |
| `U7_MT32_ROMS` | folder holding the MT-32 ROMs |
| `U7_AUDIO_DUMP` | writes everything the game plays to this file (raw 16-bit stereo, 48 kHz) |
| `U7_TEST_INPUT` | plays scripted input for testing, such as `"4000 key i; 6000 shot frame.ppm; 7000 quit"` (see `platform/matoya/testinput.c`); the window stays hidden and no sound plays |

## Scripted runs

`--tas <script>` plays a script of mouse and keyboard input with no window or sound, as fast as
the computer allows. The same build always gives the same result for the same script, so you can
use it to compare two builds.

Everything the run writes goes into its own run folder, which must be new or empty. By default
this is the script's name with `.run` on the end, or you can choose one with `--tas-out <dir>`.
The game folder is only read. To start from saved games, put `saves <dir>` in the script or pass
`--tas-saves <dir>`. The run uses a copy of them, so you can split a long playthrough into parts.

```
game bg
wait 20
key esc
wait 1200t
click 160 147
wait 300t
type Avatar
key enter
wait 60t
click 88 183
until conversation within 20000
skip
until conversation within 1500
skip
until conversation within 1500
skip
answer Yes
skip
answer No
skip
until ready within 3000
checkpoint trinsic
quit
```

`checkpoint` saves a screenshot and a dump of the game's state, and records a checksum of each in
`trace.txt`. `dump` saves the flags, the NPCs or the game's memory. If an `until` or `expect`
fails, the run stops with exit code 2 and saves the screen as `fail.ppm`. The top of
`platform/matoya/tas.c` lists every command.

A scripted run always uses the AdLib music, even if you have the MT-32 ROMs.

## Dependencies

The libraries are included as plain source at fixed versions (see `../third_party/README.md`), so
you don't need network access or git submodules.

**libmatoya** has no CMake project of its own. `cmake/Libmatoya.cmake` runs the library's makefile
(`GNUmakefile` on macOS and Linux, `makefile` with nmake on Windows), then links the result with
the system libraries it needs. To build it by hand:

```sh
cd ultima7-portable/third_party/libmatoya
make -f GNUmakefile TARGET=macosx ARCH=arm64    # or TARGET=linux ARCH=x86_64 / aarch64
```

**mt32emu** is built from `../third_party/munt/mt32emu` as a static library. The ROMs are loaded
when the game runs and are never part of the program. Munt is under the GNU Lesser General Public
License 2.1 or later. If you distribute a binary, you must make it possible to relink it against
a modified mt32emu, for example by offering the game's object files or by building mt32emu as a
shared library with `-Dlibmt32emu_SHARED=ON`. You must also include
`../third_party/munt/mt32emu/COPYING.LESSER.txt`.

**Nuked OPL3** (`../third_party/nuked-opl3/opl3.c`) is compiled into the program. It has the same
license as Munt and the same obligations. Its license text is `../third_party/nuked-opl3/LICENSE`.

## Known limitations

- **Null pointers.** In places the DOS game read from address zero, which was harmless there but
  crashes a modern program. A fault handler (`platform/matoya/nullpage.c`) catches these reads on
  arm64 macOS, x64 Windows and x64 Linux. On other systems, such as arm64 Linux, the game crashes.
- **Game speed** is held to 10 world updates a second. The original ran as fast as the computer
  could draw.

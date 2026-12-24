# Ultima VII Modern

Ultima VII Modern is one program that plays both Ultima VII: The Black Gate and Ultima VII Part
Two: Serpent Isle. It is built on the Serpent Isle port in `ultima7-portable/`. The portable ports
stay as close to the original games as they can. This one makes some changes: it fixes bugs, brings
Serpent Isle's conveniences to Black Gate, and adds wide views, a start menu and its own save
folder. The core gameplay stays as it was in the originals.

## Folders

You need both games. By default the program looks for them in `Documents/Ultima7` (Black Gate) and
`Documents/Serpent` (Serpent Isle), or in folders with those names next to the program. To use
other folders, pass `--bg-data <dir>` and `--si-data <dir>`. The program only reads the game
folders and never writes to them.

Saved games, settings and anything else the games write go in the user data folder:

| System  | Folder |
|---------|--------|
| Windows | `%APPDATA%\Ultima7Modern` |
| macOS   | `~/Library/Application Support/Ultima7Modern` |
| Linux   | `$XDG_DATA_HOME/ultima7modern`, or `~/.local/share/ultima7modern` if that is not set |

```text
<user data>/settings.json             screen shape, sound, townsfolk pace, ...
<user data>/Saves/Black Gate/         GAMEDAT, GAMEnn.U7 and the rest, under their DOS names
<user data>/Saves/Serpent Isle/
```

If the `Ultima7` and `Serpent` game folders are both next to the program (on macOS, next to
`Ultima7Modern.app`), the settings and saves are kept there too, so everything is in one folder.
Set `U7_USER_DATA` to use a different place in either case. `--saves <dir>` moves only the saves.

Saves from the original games are not imported.

The program looks for MT-32 ROMs in both game folders and then the user data folder. If
`U7_MT32_ROMS` is set, it looks only there.

## Frame limit

**Frame limit** in the start menu sets how fast both games run, from 2 to 10 frames per second. The
default is 10. Lower values slow down game turns. Animations such as fires and water keep their usual
five steps a second down to 5, and slow down below that.

**Smooth walking** (off by default) shows every square you walk or sail. The original games moved up
to three squares between pictures. It changes neither your speed nor the game's.

## Sound

**Sound** in the start menu chooses what plays the music and effects, including those in the intros,
menus and endings:

- **Best available** (the default) uses MT32 if its ROMs were found, and OPL3 if not.
- **Adlib** is the original FM sound, as the OPL2 chip on an AdLib card played it.
- **MT32** is the Roland MT-32. You can only choose it if its ROMs were found.
- **OPL3** uses the same FM instruments as Adlib, but adds stereo and more voices. Where a game has
  a matching MT-32 version of a piece, OPL3 takes the stereo positions from it, along with any notes
  the AdLib version left out.

With OPL3, sound effects come from where they happen in the world, while steady background sounds
stay in the center. A note keeps the stereo position it started with, so a change of position only
affects later notes. The game files are never changed.

The volume setting covers music, effects and speech. The sound options inside each game still work.
`--adlib`, `--roland` and `--opl3` override the Sound setting for one run.

## Black Gate speech

Black Gate can play higher quality speech from a file named `u7hq.spc`. Put it in
`<user data>/Replacements/Black Gate/` (see below) or in the game's `STATIC` folder. The file is
optional and not included. If it is missing, or a clip in it can't be used, the game plays
the original speech instead.

`u7hq.spc` is a FLEX archive, the format the game uses for its own data. Each entry in use holds
one WAV file, which must be uncompressed 16-bit stereo at 48 kHz. The entries are:

| Entries | Speech |
| --- | --- |
| 0–33 | speech in the game and menus, numbered as in `U7SPEECH.SPC` |
| 34 | the Guardian's intro |
| 35–37 | the three speeches in the ending |

The usual speech option and volume setting apply.

## Replacement files

You can swap any file in a game's `STATIC` folder, such as its fonts (`FONTS.VGA`), without
changing the game. Put your copy, under the same name, in `<user data>/Replacements/Black Gate/` or
`<user data>/Replacements/Serpent Isle/`. To go back to the original, take it out again. Changes
take effect the next time you start the program.

Replacements must be in the game's own format; a TrueType font won't work. A file replaces the whole
original, so `FONTS.VGA` must hold every font. `USECODE`, `LINKDEP1` and `LINKDEP2` belong together:
replace all three or none.

## Usecode patches

Usecode is the script code that runs each game's conversations, items and events. A patch replaces
or adds single usecode functions without changing the game's files.

A patch is a `.ucp` file. To make one, use `u7ucpatch` from `ultima7-usecode`, which writes the
functions that differ between two `USECODE` files. Put patches in
`<user data>/Usecode Patches/Black Gate/` or `<user data>/Usecode Patches/Serpent Isle/`. They load
in name order, and if two change the same function, the later one wins.

**BG UCode Patches** and **SI UCode Patches** in the start menu turn each game's patches on or off.
Both are on by default. Patches keep the original function numbers, so your saves work with or
without them.

The game stops with a message if:

- a patch is damaged or calls a function that doesn't exist
- a function needs more than 35 functions or 65,389 bytes loaded in order to run
- there are more than 256 patches, or one is larger than 16 MB

## Scripted runs

`--tas <script>` plays a script of mouse and keyboard input with no window or sound, as fast as
the computer allows. The same build always gives the same result for the same script, so you can
use it to compare two builds.

Everything the run writes goes into its own run folder, which must be new or empty. By default
this is the script's name with `.run` on the end, or you can choose one with `--tas-out <dir>`.
The game folders are only read. To start from saved games, put `saves <dir>` in the script or pass
`--tas-saves <dir>`. The run uses a copy of them, so you can split a long playthrough into parts.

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

`checkpoint` saves a screenshot and a dump of the game's state, and records a checksum of each in
`trace.txt`. `dump` saves the flags, the NPCs or the game's memory. If an `until` or `expect`
fails, the run stops with exit code 2 and saves the screen as `fail.ppm`. The top of
`platform/matoya/tas.c` lists every command.

A scripted run ignores your own settings. It uses the defaults, plus any the script sets
(such as `set aspect 2`). It loads no usecode patches or replacement files and always
uses the MT-32 music, even if you don't have the ROMs.

## Layout

```text
ultima7-modern/
  CMakeLists.txt         the build
  cmake/                 the libmatoya build and the list of globals to reset
  game/                  the game: .c files are C, .cpp files are C++, as originally written
  game/serpent/          Serpent Isle's launcher and the program table
  game/blackgate/        Black Gate's launcher and programs
  game/startmenu/        the start menu and settings screen
  game/mainmenu/, intro/, endgame/, shared/   Serpent Isle's other programs
  game/usecode/          Serpent Isle's usecode source (for reference, not compiled)
  platform/              the layer between the game and the computer, built on libmatoya
  packaging/             the macOS Info.plist and the README for players
  assets/                the program icons and other art
  tools/                 helper scripts
```

The libraries (libmatoya, Munt's mt32emu and Nuked OPL3) are in `ultima7-portable/third_party/`, so
keep that folder beside this one.

Most of the paperdoll pictures added for Black Gate (companions' heads, clothing, armour and
weapons) are [Grant W. Chapman's art](https://github.com/GrantWChapman/Ultima-VII-Artwork), used
with his permission.

## Build

```sh
cmake -S ultima7-modern -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target modern
```

On Windows, build from an "x64 Native Tools Command Prompt for VS 2022":

```bat
cmake -S ultima7-modern -B build -G Ninja -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
cmake --build build --target modern
```

The program is `build/Ultima7Modern` (`build\Ultima7Modern.exe` on Windows, the app
`build/Ultima7Modern.app` on macOS). Run it with
`--help` to see its options. `--game bg` or `--game si` skips the start menu.

Don't build it at the same time as the portable ports, because they share libmatoya's build folder.

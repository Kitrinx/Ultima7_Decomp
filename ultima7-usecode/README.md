# Ultima VII usecode tools

These tools compile, link, decompile and check usecode, the script code of Ultima VII: The Black
Gate and Serpent Isle. The main one, `u7ucproj`, builds a folder of readable `.use` files into the
`USECODE`, `LINKDEP1` and `LINKDEP2` files the game reads.

Everything needed to build the tools is in this folder.

## Requirements

- A C17 compiler (clang or GCC).
- `make`, or CMake 3.16+.
- `sh`, `grep` and `sed`, for the tests.

You don't need any other libraries. On Windows, use a toolchain that provides POSIX functions, such
as MSYS2, because `u7ucdec` needs `mkdir` and `strcasecmp`.

## Build

```sh
make            # puts the tools in build/
make test       # unit tests and an edit-and-rebuild test
make install    # copies the tools to $(PREFIX)/bin, /usr/local by default
make clean
```

Or with CMake:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

With CMake, the tests can also check the `USECODE` files that came with the games. Put or link the
game folders in one place under these names, and pass that place as `-DU7_ROOT=<folder>`:

- `Ultima VII - The Black Gate + The Forge of Virtue`
- `Ultima VII - Serpent Isle + The Silver Seed`

## Building a usecode project

A project is a folder holding:

- `project.u7p`, which names the other files
- the `.use` source files
- `usecode.uh`, a header with the names they share
- `usecode.lnk`, the order to build the files in
- `usecode.map`, the number of each routine

`project.u7p` can also hold a `preserve_calls "Name";` line, for a routine that shipped with wrong
calls. The compiler then accepts that routine's calls as written, but writes nothing unless
`USECODE` has the sha256 given in the project.

```sh
make usecode PROJECT=path/to/project.u7p OUT=out   # writes out/USECODE, LINKDEP1, LINKDEP2
make check   PROJECT=path/to/project.u7p OUT=out   # also fails unless USECODE has the
                                                   # sha256 given in project.u7p
```

You must set `PROJECT`. `OUT` defaults to `build/usecode`. To play the result, copy the three output
files into the game's `STATIC` folder.

`make` can't handle spaces in these paths. If yours has any, as the Black Gate project in this
repository does, run the tool itself:

```sh
mkdir out                                  # the output folder must already exist
build/u7ucproj [--check] "path/to/project.u7p" out
```

To start a project from a game's own usecode:

```sh
build/u7ucdec --project myproject STATIC/USECODE
```

## The tools

| Tool | What it does |
| --- | --- |
| `u7ucproj` | Builds a project into `USECODE`, `LINKDEP1` and `LINKDEP2` |
| `u7ucdec` | Decompiles `USECODE` into one source file, or a project with `--project` |
| `u7uccomp` | Compiles one source file into `USECODE` |
| `u7uclink` | Rebuilds `LINKDEP1` and `LINKDEP2` for a `USECODE` |
| `u7ucpatch` | Compares two `USECODE` files and writes the changed and added functions as a patch for Ultima VII Modern |
| `u7ucdis` | Disassembles one function |
| `u7ucverify` | Checks a `USECODE` file's structure |
| `u7ucround` | Decompiles and recompiles each function and checks that the result is the same |
| `u7ucflow` | Reports the control flow of each function |
| `u7ucsym` | Reads names from the debug records in the Serpent Isle beta, and reports how many carry over to the finished game |

Run a tool with no arguments to see its options. `u7ucdec` and `u7uccomp --readable` can also take
function names from files given in the `U7_SYMBOLS` and `U7_INTRINSIC_NAMES` environment variables.
Set `U7_GAME` to `bg` or `si` to say which game's names to use.

## Layout

```text
include/u7/   library headers
src/          the library: reading, decompiling, compiling and linking usecode
tools/        one file per tool
tests/        unit tests, the edit-and-rebuild test, and the shipped-file checks
```

# Building `INTRO.EXE` (Serpent Isle Introduction)

## Requirements

- **Borland C++ 2.0** (`BCC.EXE` 2.0, `TLINK.EXE` 4.0, `TLIB.EXE` 3.01, and `MAKE.EXE` 3.5)
- **Turbo Assembler 2.51** (`TASM.EXE` on your DOS `PATH`)
- **DOS or DOSBox-X** with `decompiled/` (or the repository root) mounted as your build drive so `..\..\3rdparty\miles\` and `..\..\3rdparty\animator\` are reachable. Keep EMS disabled while compiling.

The Borland toolchain is commercial software and is not included in this repository.

## Building

Run Borland `MAKE` directly inside this directory (using `-DBC=` if Borland C++ is not in `C:\BORLANDC`):

```bat
make
```

or:

```bat
make -DBC=C:\BC20
```

Key build details:

- `MAKEFILE` and `INTRO.CFG` define all per-module compiler switches and include paths.
- `MODULES.LIB` (`MODULES.RSP` plus `unlinked\newlist.c`): `TLINK` inspects every member of a `.LIB` archive and places C++ virtual tables in the order it first encounters them. Archiving the tail modules together with `unlinked\newlist.c` ensures `DoubleList`'s virtual table precedes `cachelst.c`'s, matching the shipped binary.
- `FATALERR.LIB`: `main\mem\fatalerr.c` links from a separate library searched after Borland's `CM.LIB` so its data sits after the C runtime's data in `DGROUP`.
- `TLINK` runs with `/i` so uninitialized data and stack segments are emitted as explicit zero bytes, matching the shipped executable.
- `INTRO.LNK`: `TLINK` response file giving the complete link order.

## Output

The build produces a byte-exact copy of the retail `INTRO.EXE` (**108,528 bytes**, SHA-256 `3d9cdca419ab9e0db8fbdb852256eb6edcf5ed1329f615db155246aa928c9ff2`).

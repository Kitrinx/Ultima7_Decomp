# Building `U7.EXE` (The Black Gate)

## Requirements

- **Borland C++ 2.0** (`BCC.EXE` 2.0, `TLINK.EXE` 4.0, and `MAKE.EXE` 3.5, along with the standard headers and medium-model libraries)
- **Turbo Assembler 2.51** (`TASM.EXE` on your DOS `PATH`)
- **DOS or DOSBox-X** with `decompiled/` (or the repository root) mounted as a drive so `..\..\..\3rdparty\borland\overlay.asm` is reachable. Keep EMS disabled while compiling C++ files—Borland C++ 2.0 can hang if its symbol tables spill into expanded memory.

The Borland toolchain is commercial software and is not included in this repository.

## Building

Change into `main/` (the directory Origin compiled and linked from) and run Borland `MAKE`. If Borland C++ 2.0 is installed in `C:\BORLANDC`:

```bat
cd main
make
```

If Borland C++ is installed in a different directory, pass its path via `BC`:

```bat
cd main
make -DBC=C:\BC20
```

Running from `main/` matters because `__FILE__` strings baked into the original game record sibling folders as relative paths like `..\common\chunk.c` and `..\zevent\mouse.c`. All `.OBJ` files, `U7.EXE`, and the linker map are written into `main/`.

Key build files in `main/`:

- `MAKEFILE`: Compiler and assembler flags for every module.
- `U7.CFG`: Shared compiler switches and `-I` include paths generated automatically by `MAKE`.
- `U7.LNK`: `TLINK` response file specifying the exact module link order, overlay segments (`/o`), startup object (`C0M.OBJ`), and Borland libraries.

## Reproducing the Exact Retail Binary

The build produces a `U7.EXE` that matches the retail *Forge of Virtue* executable byte for byte (**689,248 bytes**, SHA-256 `4d588b12c775927c77c221531be4910eaf413864a8e2ec3f6f0d7a9c302b6e54`) when the final link step runs under the same environment Origin used:

1. **Output and map names**: `U7.LNK` names the executable `u7.exe` and the map file `objfile.map`. `TLINK` embeds the output filename and the first few characters of the map filename inside the FBOV overlay header.
2. **System date**: Set the DOS date to `06/02/1992` before linking (`TLINK` writes the link date into the overlay header).
3. **Expanded memory (EMS)**: Enable EMS for the `TLINK` step. Without EMS, `TLINK` swaps to disk and leaves uninitialized scratch bytes in the padding between overlays; with EMS enabled, that padding is cleanly zeroed.

In short: run `make` with EMS off to compile everything safely, then restart or reconfigure DOS with EMS enabled and re-link (adjusting `C:\BORLANDC` if your compiler lives elsewhere):

```bat
cd main
date 06/02/1992
C:\BORLANDC\tlink /m /s /c /d /LC:\BORLANDC\lib @U7.LNK
```

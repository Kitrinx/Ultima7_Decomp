# Building `SI.EXE` (Serpent Isle)

## Requirements

- **Borland C++ 2.0** (`BCC.EXE` 2.0, `TLINK.EXE` 4.0, and `MAKE.EXE` 3.5, with standard headers and medium-model libraries)
- **Turbo Assembler 2.51** (`TASM.EXE` on your DOS `PATH`)
- **DOS or DOSBox-X** with `decompiled/` (or the repository root) mounted as your build drive so `..\..\..\3rdparty\miles\` is reachable. Keep EMS disabled while compiling C++ files so `BCC` does not hang.

The Borland toolchain is commercial software and is not included in this repository.

## Building

Change into `main/` and run Borland `MAKE`. If Borland C++ 2.0 is installed in `C:\BORLANDC`:

```bat
cd main
make
```

If Borland C++ is installed in a different directory, pass its path via `BC`:

```bat
cd main
make -DBC=C:\BC20
```

All `.OBJ` files, `SI.EXE`, and the map file are written into `main/`.

Notes on how the build works:

- `main/MAKEFILE` and `main/SI.LNK` specify the exact per-file compiler flags, overlay layout (`/o`), and link order. Unlike *Black Gate*, *Serpent Isle* links Borland's stock `OVERLAY.LIB` without modification.
- `SI.CFG` and `SUB.CFG` are written automatically by `MAKE` with one `-I` flag per line (a single very long `-I` line causes `BCC 2.0` to hang).
- Every assertion string (`__FILE__`) in retail `SI.EXE` uses a bare filename (such as `chunk.c` or `voice.c`) with no directory prefix. Files outside `main/` that reference `__FILE__` therefore `cd` into their own folder to compile and write their `.OBJ` back to `..\main`.
- `main/inv_ov2.c` (the paperdoll and inventory gump overlay) compiles with `-y-` (line numbers off), because line-number nodes alter how Borland's `-O` optimizer merges branch tails in `InventoryGump::update`.

## Reproducing the Exact Retail Binary

The build produces an `SI.EXE` that matches the retail *Silver Seed* (`1.02s5 Final`) executable byte for byte (**754,240 bytes**, SHA-256 `9591cd8d6d8c9b05bcb99fe6849f637abfab5c5cd52608078b2bd0cddea3a8a3`) when linked under Origin's original link settings:

1. **Map name**: `SI.LNK` names the map `mapfile.map` (`TLINK` stores the first letters of the map filename inside the overlay header).
2. **System date**: Set the DOS date to `07/14/1993` before linking.
3. **Expanded memory (EMS)**: Enable EMS for the `TLINK` step so overlay padding is zero-filled instead of holding disk-swap leftovers.

Compile with `make` while EMS is off, then enable EMS and re-link (adjusting `C:\BORLANDC` if your compiler lives elsewhere):

```bat
cd main
date 07/14/1993
C:\BORLANDC\tlink /m /s /c /d /LC:\BORLANDC\lib @SI.LNK
```

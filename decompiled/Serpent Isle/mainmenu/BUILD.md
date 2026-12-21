# Building `MAINMENU.EXE` (Serpent Isle)

## Requirements

- **Borland C++ 2.0** (`BCC.EXE` 2.0, `TLINK.EXE` 4.0, and `MAKE.EXE` 3.5)
- **Turbo Assembler 2.51** (`TASM.EXE` on your DOS `PATH`)
- **DOS or DOSBox-X** with EMS disabled while compiling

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

- `MAKEFILE` and `MAINMENU.CFG` define every module's compiler switches and include paths. `sound\drv\midiplay.c` compiles with `-y` (line numbers enabled) because line-number markers keep Borland's optimizer from merging two branch tails in `SetMidiSfxControl` that remain separate in the shipped binary.
- `main\video\vidmode.asm` holds data and an empty `VIDMODE_TEXT` declaration so `main\video\vidmode.c`'s code segment is placed ahead of `crtport.asm`. Because both files share the `vidmode` stem, `vidmode.asm` writes its object to `main\video\vidmode.obj`.
- `TLINK` runs with `/i` (`MAINMENU.LNK`) so uninitialized data and stack space are zero-filled in the output file.

## Output

The build produces a byte-exact copy of the retail `MAINMENU.EXE` (**132,080 bytes**, SHA-256 `d1873a679dca562e6b0897f96b445549f09c09e6738de3b70bde632969ea2adc`).

# Building `SERPENT.COM`

`SERPENT.COM` is *Serpent Isle*'s small DOS launcher that chains execution between `MAINMENU.EXE`, `INTRO.EXE`, `SI.EXE`, and `ENDGAME.EXE`. Its assembly source (`serpent.asm`) is identical to *The Black Gate*'s `ULTIMA7.ASM` and is assembled with `/dSERPENT`.

## Requirements

- **Turbo Assembler 2.51** (`TASM.EXE`) and **Borland `TLINK` 4.0** (with `/t` `.COM` output)
- **Borland `MAKE` 3.5**, under DOS or DOSBox-X

## Building

Run `make` in this directory:

```bat
make
```

## Output

The build produces a byte-exact copy of the retail `SERPENT.COM` (**694 bytes**).

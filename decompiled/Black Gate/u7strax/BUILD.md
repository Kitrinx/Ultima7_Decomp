# Building `U7STRAX.DRV`

## Requirements

- **Turbo Assembler 2.51** (`TASM.EXE`) and **Borland `TLINK`** (any version supporting `/t` binary `.COM` output)
- **Borland `MAKE` 3.5** and DOS `COPY`, under DOS or DOSBox-X

The Borland tools are commercial software and are not included in this repository.

## Building

Run `make` in this directory:

```bat
make
```

Each `.ASM` file is assembled and linked into a flat `.COM` binary, and `COPY /B` concatenates the Flex header (`U7STRAX.COM`) with the two driver records (`MT32DRV.COM` and `ADLIBDRV.COM`) to form `U7STRAX.DRV`.

## Output

The build produces a byte-exact `U7STRAX.DRV` (**5,379 bytes**, SHA-256 `d31f1697e91b8e13c70b9b94ccd14bcac1ae00280589ff1f7f431f0ae5620393`):

- `U7STRAX.COM`: 144 bytes at offset `0x000` (Flex header and two-entry table)
- `MT32DRV.COM`: 1,207 bytes at offset `0x090` (Record 0 — Roland MT-32 / MPU-401 driver)
- `ADLIBDRV.COM`: 4,028 bytes at offset `0x547` (Record 1 — AdLib / Yamaha OPL2 driver)

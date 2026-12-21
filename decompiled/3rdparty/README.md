# Third-Party Libraries and Runtime Code

This directory holds the third-party middleware and compiler runtime modules shared across the *Black Gate* and *Serpent Isle* DOS builds. Keeping them here avoids duplicating identical vendor code inside each executable's source tree.

Because DOS and 16-bit Borland `MAKE` resolve paths strictly within 8.3 directory names, every folder in `3rdparty/` uses short lowercase 8.3 names. When building in DOS or DOSBox-X, mount `decompiled/` (or the repository root) as your build drive so relative paths such as `..\..\3rdparty\...` resolve properly.

## Contents

- **`miles/` — Miles Design Audio Interface Library (John Miles)**
  - `miles/include/` (`ail.h`, `ail.inc`, `ail.mac`): Shared C header, TASM equates, and macros used by both AIL versions.
  - `miles/ail200/ail.asm`: AIL Version 2.00 (September 24, 1991), linked into *Black Gate*'s `ENDGAME.EXE` and *Serpent Isle*'s `INTRO.EXE` and `ENDGAME.EXE`.
  - `miles/ail214/ail.asm`: AIL Version 2.14 (September 24, 1992), linked into *Serpent Isle*'s main game engine (`SI.EXE`).
- **`animator/` — Autodesk Animator FLI Decoders (Jim Kent)**
  - `flicbrun.asm`, `flicdlta.asm`, `flicclr.asm`: Public-domain 8086 assembly routines from Jim Kent's *Autodesk Animator* `FLILIB` SDK that unpack `BRUN`, `LC` (delta), and `COLOR` chunks during FLIC cutscene playback. Shared identically by *Black Gate* `ENDGAME.EXE` and *Serpent Isle* `INTRO.EXE` and `ENDGAME.EXE`.
- **`borland/` — Borland VROOMM Overlay Manager**
  - `overlay.asm`: The `OVRMAN` module linked into *Black Gate* `U7.EXE`. It matches Borland's `OVERLAY.LIB` implementation except that it opens the executable with plain read-only access (`AX = 3D00h`) rather than setting the DOS 3+ deny-write sharing bit (`20h`). *Serpent Isle* links stock Borland C++ 2.0 `OVERLAY.LIB` directly.

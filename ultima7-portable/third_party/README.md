# Third-party libraries

These are plain copies of each library's source at a fixed version, made with `git archive`. They
hold no build output and no git history. Update them only on purpose, and record the new version
here.

| Library | Upstream | Version | License | What is included |
| --- | --- | --- | --- | --- |
| libmatoya | https://github.com/snowcone-ltd/libmatoya | commit `952f2a22bdb4cf832db110c00aa3e57952358eae` | MIT (`libmatoya/LICENSE`) | the whole repository |
| Munt mt32emu | https://github.com/munt/munt | tag `libmt32emu_2_8_3`, commit `3b05ec276f9e605af86b0eaef7f5eda43477a31f` | LGPL 2.1 or later (`munt/mt32emu/COPYING.LESSER.txt`) | the `mt32emu` library only |
| Nuked OPL3 | https://github.com/nukeykt/Nuked-OPL3 | commit `765ec962e473aeb767e4cba74ffdc8f588ffbfe8` (source version 1.8) | LGPL 2.1 or later (`nuked-opl3/LICENSE`) | the whole repository, plus one fix to how it mixes negative zero in PCM output |
| FreeBSD console fonts | https://github.com/freebsd/freebsd-src, `share/syscons/fonts` | commit `2c7629f408` (1994) | BSD 2-clause (`freebsd-fonts/LICENSE`) | the VGA text fonts `cp437-8x8`, `8x14` and `8x16`, as the games' `vgafont*.h` |

To update one, clone its upstream repository, then run the commands for it from `ultima7-portable`.
Updating Nuked OPL3 removes the fix noted above, so apply it again afterwards.

```sh
rm -rf third_party/libmatoya && mkdir third_party/libmatoya
git -C /path/to/libmatoya archive <commit> | tar -x -C third_party/libmatoya

rm -rf third_party/munt && mkdir third_party/munt
git -C /path/to/munt archive <commit> mt32emu | tar -x -C third_party/munt

rm -rf third_party/nuked-opl3 && mkdir third_party/nuked-opl3
git -C /path/to/Nuked-OPL3 archive <commit> | tar -x -C third_party/nuked-opl3
```

Building libmatoya puts its output in `libmatoya/bin/`, which git ignores.

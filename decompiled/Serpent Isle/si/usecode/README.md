# *Serpent Isle* Usecode Source

This folder contains the complete decompiled Usecode scripts (`.use`) for *Ultima VII Part Two: Serpent Isle + The Silver Seed*—all 1,237 functions in readable source form. File boundaries and original script names were recovered from the *Serpent Isle* debug beta, and the files compile in the order listed in `usecode.lnk` against `usecode.uh`.

## Building

First build the Usecode compiler in `ultima7-usecode` (`make -C ultima7-usecode`), then build the project with `u7ucproj`:

```sh
u7ucproj project.u7p <output-directory>
```

This writes `USECODE`, `LINKDEP1`, and `LINKDEP2` for the game's `STATIC/` directory. Passing `--check` verifies that the compiled `USECODE` archive matches the original retail file byte for byte. Note that `u7ucproj` rewrites `usecode.map` in place before checking the digest, so run `--check` on a temporary copy of this folder if you want to leave the source tree untouched.

## Modifying Scripts

- **Function IDs**: Shape-bound functions ("usables") take their IDs from `usableindex` entries in `usecode.uh`. Other routines keep the IDs recorded in `usecode.map`, while newly added functions receive the next free ID automatically. Use `#id(0x...)` after a function's name if you rename it and want to preserve its existing ID.
- **Adding files**: Add new `.use` filenames to `usecode.lnk`.
- **Call validation & loader limits**: The compiler checks call argument counts and return-value usage, populates per-function link tables, and enforces the original DOS engine's runtime loader cap (**35 functions** and **65,389 bytes** maximum in any function's transitive call graph).
- **Preserved retail quirk (`OpenTrial_i`)**: In the shipped game, `OpenTrial_i` (`source/TRIAL.use`) calls `Bark_i` with zero arguments and `LordOrLady` with three arguments. `project.u7p` uses `preserve_calls "OpenTrial_i"` (locked to the exact retail SHA-256) so an unmodified build reproduces the retail `USECODE` archive byte for byte—this requires a `u7ucproj` build with `preserve_calls` support. If your `u7ucproj` predates `preserve_calls`, or if you edit the scripts to make custom changes, remove `preserve_calls "OpenTrial_i";` from `project.u7p` and fix those call sites in `TRIAL.use`.

# *The Black Gate* Usecode Source

This folder contains the decompiled Usecode scripts (`.use`) for *Ultima VII: The Black Gate + The Forge of Virtue*. The scripts compile in the order listed in `usecode.lnk` against the shared intrinsic and constant declarations in `usecode.uh`.

## Building

First build the Usecode toolchain in `ultima7-usecode`, then run `u7ucproj` against `project.u7p`:

```sh
u7ucproj project.u7p <output-directory>
```

This generates `USECODE`, `LINKDEP1`, and `LINKDEP2`, which go into the game's `STATIC/` directory. Passing `--check` verifies that the compiled `USECODE` archive matches the original retail file byte for byte. Note that `u7ucproj` rewrites `usecode.map` in place during every build (including `--check`), so run `--check` on a temporary copy of this folder if you do not want `usecode.map` touched.

## Modifying Scripts

- **Function IDs**: Shape-bound functions ("usables") get their IDs from `usableindex` entries in `usecode.uh`. Helper routines keep the IDs recorded in `usecode.map`; newly added routines are assigned the next available ID automatically. If you rename an existing routine and want it to keep its old ID, annotate it with `#id(0x...)`.
- **Adding files**: Append any new `.use` file to `usecode.lnk`.
- **Type and call checking**: The compiler automatically builds each function's external call table, sizes local variable slots, checks argument counts, and flags mismatched return-value usage.
- **Engine loader limits**: At runtime, the DOS interpreter loads a called function together with its entire transitive call graph—at most **35 functions** and **65,389 bytes** at once. The compiler refuses to write output if a call chain exceeds those limits so you cannot accidentally build an archive the original engine cannot load.

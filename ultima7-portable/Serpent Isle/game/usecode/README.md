# Usecode

This is the source for the usecode of Serpent Isle and The Silver Seed. All 1,237 functions are in
readable form.

`usecode.lnk` lists the `.use` files in the order they are built, `usecode.uh` holds the names they
share, and `usecode.map` holds each routine's number.

To build it, run these from the top of the repository:

```sh
make -C ultima7-usecode
mkdir out
ultima7-usecode/build/u7ucproj "ultima7-portable/Serpent Isle/game/usecode/project.u7p" out
```

The build writes `USECODE`, `LINKDEP1` and `LINKDEP2` into the output folder, which must already
exist. Copy all three into the game's `STATIC` folder. With `--check`, the build also fails unless
`USECODE` matches the shipped file.

When you change it:

- A usable takes its number from its `usableindex` line in `usecode.uh`.
- A routine keeps the number listed for its name in `usecode.map`. A new routine gets the next free
  number, and the build adds it to the map. If you rename a routine, the build treats it as new. To
  keep the old number, put `#id(0x...)` after the new name.
- Add any new file to `usecode.lnk`.
- The build works out which functions each function calls and how many local variables it needs. It
  refuses a call with the wrong number of arguments, a call that uses the result of a function that
  doesn't return one, and a call that ignores a result.
- To run a function, the game loads it along with everything it can call. It can load at most 35
  functions and 65,389 bytes at once. If any function would need more, the build writes nothing.

## Before you change anything

The original `OpenTrial_i`, in `TRIAL.use`, has a bug: it uses `Bark_i` and `LordOrLady` in each
other's place, so both get the wrong number of arguments. The `preserve_calls` line in `project.u7p`
lets the compiler accept this, but only while `USECODE` matches the shipped file. To build a changed
version, first:

1. Delete the `preserve_calls` line from `project.u7p`.
2. Swap the two names in the three lines of `OpenTrial_i` that call `LordOrLady`. For example, the
   first one becomes:

   ```text
   Bark_i(10, (("@" + ~LordOrLady()) + "...@"), v1);
   ```

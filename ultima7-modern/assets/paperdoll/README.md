# Paperdoll pictures

These are the pictures added to Black Gate's paperdoll for items and people that Serpent Isle's art
does not cover. They ship with the program, so don't put any art from the games here.

The `gwc-*.png` pictures are
[Grant W. Chapman's art](https://github.com/GrantWChapman/Ultima-VII-Artwork), used with his
permission. They were converted from his `.shp` files and keep the same hotspots. Their lines in
`pictures.txt` are grouped between two marker comments.

## Files

- One PNG per frame: 8-bit indexed, in the games' palette 0 (both games have the same one).
  Index 255 is transparent. The game uses only the index numbers, so keep all 256 palette entries
  in order. If your paint program has an option to optimise the palette, turn it off.
- `pictures.txt` has one line per frame:

  ```text
  # name          frame  x   y   file
  CLOAK_GREY      0      21  4   cloak-grey-0.png
  ```

  `name` becomes `DOLLPIC_<NAME>` in `game/main/dollpics.h` (letters, digits, `_`). `frame`
  counts up from 0 with no gaps. `x y` is the hotspot, the pixel that is placed on the doll's
  attachment point for that part. Each name is given a picture number that Serpent Isle doesn't
  use, in the order the names first appear. In code, use the name and never the number.

- `derived.txt` lists pictures the game makes when it runs, by recolouring one of Serpent Isle's
  from the player's own files. No Serpent Isle art is stored here. Each line gives the name, the
  Serpent Isle picture number, the frames to leave empty (`2-7`, `0,3` or `-` for none) and the
  ranges of colours to change (`118-131:73` changes colours 118–131 to 73–86):

  ```text
  # name           SI picture  empty frames  colour runs moved
  DEATH_SCYTHE     93          -             118-131:73 136-144:79
  ```

## Adding a picture

1. Draw the frames. To see what size, frames and hotspot you need, look at a Serpent Isle picture
   that is used the same way. These commands save one, and the palette, as PNGs from your own game
   files. Save them outside the repository:

   ```sh
   python3 ultima7-modern/tools/dollart.py reference <Serpent Isle folder> 128 /tmp/head
   python3 ultima7-modern/tools/dollart.py palette <either game folder> /tmp/palette.png
   ```

2. Add the lines to `pictures.txt` and run `python3 ultima7-modern/tools/dollart.py`. It writes
   `game/main/dollpics.{h,cpp}`; commit those with the PNGs. To check that they are up to
   date, add `--check`.
3. Use the picture's name in the code. Items go in `BgOwnPictures` in `game/main/dollart.cpp`, along
   with the Serpent Isle item whose arm pose and slot rules they follow. The heads of Black Gate
   companions go in `game/main/dollheads.cpp`, by NPC number.

## Which frames each part needs

These match Serpent Isle's own pictures.

| Use | Frames | Example |
| --- | --- | --- |
| Body armour | 0 female body, 1 male body; arms 2-7: pose 0, 1, 2, female then male | 57 leather armour |
| Head | 0 bare, 1 under a helmet; the Avatar has a pair per skin colour | 128 male Avatar |
| Helmet, legs, feet | 0 female, 1 male | 59 helm |
| Neck | one frame per item frame | 0 amulet |
| Weapon or held item | 0 in the hand, 1 on the back or belt | 107 sword |

The base body, arms, body armour and legs all share one attachment point, so their hotspots must
agree. Heads have an attachment point of their own.

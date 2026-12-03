# Level import experiments (2026-11-30)

The Python converters for bringing Aggressive Inline and Dave Mirra 2 levels
into BMX After Dark (the setup, src/setup, does the same in C). They use
Aggro Royale's chunk reader and LZO decoder, copied here as zaxis_port.py
(MIT, same author).

- `ai_to_xxx.py <AI level dir> <base> <out dir> <scene>`: an Aggressive Inline
  level in BMX XXX's terms. MATI/TGIH/TGCI are already the same; surfaces are
  renumbered BMX's way, TGFE/TGFT narrowed (24/28 -> 8/12 bytes), the
  environment cut to two distances (fog start, fog end), path nodes widened
  (6 -> 11 links plus a word), and a PLAYERONE spawn added where AI's
  scriptObj_playerOne stands.
- `dm2_to_xxx.py <DM2 level dir> <out dir> <scene>`: a Dave Mirra 2 level.
  MATI 156 -> 160 with AI-style texture stages, TGIH 108 -> 112, TGCI rebuilt
  with listed leaves, path nodes 100 -> 104, ZPVS dropped. Surfaces, the
  environment and TGFE/TGFT already match BMX XXX.
- `inspect_lvl.py <dir A> <dir B>`: chunk counts and record sizes, side by side.

Test: write into `mods/<name>/media/assets/levels/CHL_MULY/` (the ZIT named
CHL_MULY.ZIT, pointing at the other files) and run with
`RECOMP_MODS=<that mod folder>`. Movie Lot and Woodward both load and ride in
place of The Bronx (Woodward at ~36 fps without its visibility sets).

## The mod and the level select (step 1, 2026-11-30)

`build_mod.py --xxx <BMX XXX> --ai <AI> --dm2 <BMX 2>` writes
`mods/imported-levels/`: each level in `media/assets/levels/<FOLDER>/` (plus
Rampage's anims/cutscene/models and an empty objectives file), BMX XXX's
Scene.txt with a `local.<FOLDER>` scene per level, and `levels.txt`
("NAME | FOLDER"). The exe lays every folder in `mods/` over the game
(main.c `bad_mods`).

In the game (recomp_manual.c): `bmxmenuscriptGetLevelNames` (sub_0008EEF0)
is replaced -- the eight levels as the original lists them, then the
imported ones by name. When the pick handler reads SelectedIndex
(sub_000943C0 returning to 0x0008C36D), an index of 8 or more points slot 8
(the unused Secret Level) at that level's folder and name and becomes 8.
Slot 8 is unlocked for every rider. Both test levels load and ride at 60 fps.

Still open (step 2): the level select's description (`$KSTR_LEVELINFOMENU_<n>`)
and picture follow the list position, so imported levels show a raw key or
the park editor's text; slot 8 runs with a countdown timer; only two levels
are in the list so far.

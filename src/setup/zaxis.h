/*
 * Z-Axis level conversion for BMX After Dark's setup (bad_setup.exe): a level
 * from the player's own Aggressive Inline or Dave Mirra Freestyle BMX 2,
 * rewritten as an extra BMX XXX level in a mod, and the Scene.txt that names
 * the added levels. The C form of tools/levels/ai_to_xxx.py, dm2_to_xxx.py
 * and build_mod.py, which document the formats.
 */
#ifndef BAD_ZAXIS_H
#define BAD_ZAXIS_H

#include <stddef.h>
#include "setup_src.h"

/* Progress lines for the player (setup.c). */
void setup_log(const char *fmt, ...);

/* Level `level` (a folder in media/assets/levels of `src`; from Aggressive
 * Inline when from_ai, else from BMX 2) into mod folder `mod_dir` as the
 * added level `folder`, called `display` on the level select, and listed in
 * the mod's levels.txt. `xxx_dir` is the player's BMX XXX: the start point
 * template and the animation libraries a level needs come from it. 1 on
 * success; 0 with a reason in err. */
int zx_port_level(ArSrc *src, int from_ai, const char *level, const char *folder,
                  const char *mod_dir, const char *display, const char *xxx_dir,
                  char *err, size_t errn);

/* mods_dir\!levels-scene\media\Scene.txt: BMX XXX's own, plus a scene for
 * every level in every mod's levels.txt. The number of levels (0: none, the
 * mod removed), or -1 with a reason in err. */
int zx_build_scene(const char *mods_dir, const char *xxx_dir, char *err, size_t errn);

/* Folder helpers the setup shares. */
int zx_make_dirs(const char *path);
int zx_write_file(const char *path, const void *data, size_t size);
void *zx_read_file(const char *path, size_t *size);
int zx_remove_tree(const char *path);

#endif /* BAD_ZAXIS_H */

/*
 * The game check: the program runs only on the player's own copy of the
 * supported BMX XXX release (North American, title 4143000E, version 1).
 * The recompiled code is tied to that exact program, and the download holds
 * no game files, so a release build checks default.xbe before it starts.
 */
#ifndef BAD_GAME_CHECK_H
#define BAD_GAME_CHECK_H

#include <stddef.h>

/* The project's name: windows, messages, the saves folder. The ini and the
 * window title come from RECOMP_APP_NAME in CMakeLists.txt. */
#define BAD_APP "BMX After Dark"

/* SHA-1 of the supported default.xbe. build.bat checks the same value. */
#define BAD_XBE_SHA1 "666619b4b103b41c33f66d07ed4ee9245e2df934"

/* 1 if `xbe` (the whole default.xbe, `size` bytes) is the supported release.
 * `found` receives its SHA-1 as 40 lower-case hex digits (empty if it could
 * not be computed); it must hold 41 characters. */
int bad_game_check(const void *xbe, size_t size, char found[41]);

#endif /* BAD_GAME_CHECK_H */

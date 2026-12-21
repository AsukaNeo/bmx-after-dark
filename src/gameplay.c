/*
 * The Gameplay tab in the settings menu (F10): options of BMX After Dark's
 * own, kept under [gameplay] in bmxafterdark.ini and never in the game's
 * saves. Each takes effect as it changes.
 */
#include <stddef.h>

#include "game_options.h"       /* the toolkit's Gameplay tab */
#include "gameplay.h"

enum { OPT_EVERY, OPT_SHUFFLE, OPT_SONG_TITLES, OPT_HUD, OPT_COUNT };

static const XboxGameOption s_options[OPT_COUNT] = {
    { "every_soundtrack", "Every soundtrack", "Music",
      "Plays the songs you imported as well as the game's own. Off keeps to BMX XXX's "
      "own soundtrack, as the game does.", NULL, 0, NULL, 1 },
    { "shuffle", "Shuffle", "Music",
      "Plays the songs in a random order, each once before any repeats. Off plays them "
      "in order.", NULL, 0, NULL },
    { "song_titles", "Song titles", "Music",
      "Shows the song and its artist in the corner for a few seconds when one starts.",
      NULL, 0, NULL, 1 },
    { "hide_hud", "Hide HUD", "View",
      "Hides the score, the meters and the trick names, for clean screenshots. F7 "
      "switches it as you ride. The pause menu still shows.", NULL, 0, NULL },
};

void bad_gameplay_init(void)
{
    xbox_FramebufferSetGameOptions(s_options, OPT_COUNT, NULL);
}

int bad_music_every(void)   { return xbox_FramebufferGameOption(OPT_EVERY); }
int bad_music_shuffle(void) { return xbox_FramebufferGameOption(OPT_SHUFFLE); }
int bad_music_titles(void)  { return xbox_FramebufferGameOption(OPT_SONG_TITLES); }
int bad_hud_hidden(void)    { return xbox_FramebufferGameOption(OPT_HUD); }

void bad_hud_set_hidden(int on)
{
    xbox_FramebufferSetGameOption(OPT_HUD, on ? 1 : 0);
}

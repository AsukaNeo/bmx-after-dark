/* The music: every soundtrack, shuffle, and the song-title card (music.c). */
#ifndef BAD_MUSIC_H
#define BAD_MUSIC_H

#define BAD_MUSIC_MODE 0x21E530u        /* 1 menus, 2 playing in a level, 3 paused */

/* Once a frame, on the game's thread, before the game's music update. */
void bad_music_frame(void);

/* Start the thread that shows the song card. */
void bad_music_start(void);

#endif

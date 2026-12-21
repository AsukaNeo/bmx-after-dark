/* The Gameplay tab: options of BMX After Dark's own (gameplay.c). */
#ifndef BAD_GAMEPLAY_H
#define BAD_GAMEPLAY_H

/* Register the tab. Before the settings are loaded. */
void bad_gameplay_init(void);

int  bad_music_every(void);     /* Music: every soundtrack */
int  bad_music_shuffle(void);   /* Music: shuffle */
int  bad_music_titles(void);    /* Music: song titles */
int  bad_hud_hidden(void);      /* View: hide HUD */
void bad_hud_set_hidden(int on);

#endif

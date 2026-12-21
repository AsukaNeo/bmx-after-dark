/*
 * The music: every soundtrack, shuffle, and the song-title card.
 *
 * The game's soundtracks: its own, "BMX-XXX Soundtrack" from MUSIC.ZSD
 * ([0x287034]), and the Xbox custom soundtracks in ST.DB, which main.c
 * writes for the imported music. A soundtrack holds its song count at +0xC
 * and at +0x10 a pointer to its songs, eight bytes each: pointers to the name
 * and the artist. The game's own songs are named by string keys
 * ("$KSTR_SONGINFO_00_SONGNAME"); the custom ones by the names in ST.DB, the
 * artist being the soundtrack's name.
 *
 * At start (sub_00018B60) the game lays every song of every soundtrack in
 * one playlist ([0x28703C], [0x287038] entries of { soundtrack, song, on }),
 * with only its own soundtrack's songs on. Nothing switches them later.
 *
 * Playing (sub_00018E60, once a frame): the song playing is a place in
 * that playlist ([0x228154], 0xFF before the first). When the music is
 * playing ([0x21E530] 2, [0x21E534] 1 or 3), the song's voice ([0x287040],
 * its state byte at +2) has stopped (1 or 4), or a song was asked for
 * ([0x21E55E], 0xFF for none), and the pause between songs ([0x287048],
 * frames, counted down first) is over, it plays the song asked for; with
 * none asked, the level's first song (the first one on from there), or if
 * the game moves on ([0x21E564]; else it repeats the song) the next one.
 *
 * Every soundtrack switches all the songs on; shuffle and the order across
 * soundtracks step in just before the game's update by asking for a song.
 *
 * The card: a thread watches the song playing and shows each new one's
 * title and artist. The game's own songs are looked up in its string table
 * ([0x286EF8]: a word, a count, then { key hash, offset } pairs, the text at
 * the table plus the offset), with the game's own hash of the key, without
 * its '$' (sub_00093FF0, which reads letters through the upper-case table at
 * 0x215253).
 */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "gen/recomp_types.h"
#include "game_options.h"
#include "gameplay.h"
#include "music.h"

extern int bad_song_lookup(const char *name, char *title, size_t tn, char *artist, size_t an);

#define OWN_ST       0x287034u
#define PLAYLIST     0x28703Cu
#define PL_COUNT     0x287038u
#define MUSIC_SUB    0x21E534u
#define VOICE        0x287040u
#define SONG_PAUSE   0x287048u
#define MUSIC_BUSY   0x287050u
#define SONG_ASKED   0x21E55Eu
#define SONG_NOW     0x228154u
#define MOVES_ON     0x21E564u
#define STRINGS      0x286EF8u
#define UPPER        0x215253u
#define MAX_SONGS    1024

static uint8_t  s_played[MAX_SONGS];    /* shuffle: played since the last round */
static int      s_played_total;
static uint32_t s_rng;

static uint32_t rnd(void)
{
    if (!s_rng)
        s_rng = GetTickCount() | 1;
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return s_rng;
}

static int playlist(uint32_t *pl)
{
    uint32_t n = MEM32(PL_COUNT);
    *pl = MEM32(PLAYLIST);
    return *pl && n && n <= MAX_SONGS ? (int)n : 0;
}

void bad_music_frame(void)
{
    uint32_t pl, own, voice, sub;
    int n, i, every, shuffle, now, pick = -1, left = 0;
    uint8_t vs;

    n = playlist(&pl);
    if (!n)
        return;
    every = bad_music_every();
    shuffle = bad_music_shuffle();
    own = MEM32(OWN_ST);
    for (i = 0; i < n; i++) {           /* every soundtrack: all on, else the game's own */
        uint32_t on = every || MEM32(pl + i * 12) == own;
        if (MEM32(pl + i * 12 + 8) != on)
            MEM32(pl + i * 12 + 8) = on;
    }
    if (!every && !shuffle)
        return;                         /* the game's own order */
    sub = MEM32(MUSIC_SUB);
    voice = MEM32(VOICE);
    if (MEM32(BAD_MUSIC_MODE) != 2 || (sub != 1 && sub != 3) || !voice
        || MEM32(SONG_PAUSE) > 1 || MEM32(MUSIC_BUSY) || MEM8(SONG_ASKED) != 0xFF)
        return;
    vs = MEM8(voice + 2);
    if (vs != 1 && vs != 4)
        return;                         /* the game will not change songs now */
    now = MEM8(SONG_NOW);
    if (now == 0xFF) {
        if (!shuffle)
            return;                     /* the level's own first song */
        now = -1;
    } else if (!MEM8(MOVES_ON)) {
        return;                         /* set to repeat the song */
    }
    if (shuffle) {
        int k;
        if (n != s_played_total) {
            memset(s_played, 0, sizeof s_played);
            s_played_total = n;
        }
        for (k = 0; k < n; k++)
            if (MEM32(pl + k * 12 + 8) && !s_played[k] && k != now)
                left++;
        if (!left) {                    /* every song has played: a new round */
            memset(s_played, 0, sizeof s_played);
            for (k = 0; k < n; k++)
                if (MEM32(pl + k * 12 + 8) && k != now)
                    left++;
            if (!left)
                return;
        }
        left = (int)(rnd() % (uint32_t)left);
        for (k = 0; k < n; k++)
            if (MEM32(pl + k * 12 + 8) && !s_played[k] && k != now && left-- == 0) {
                pick = k;
                break;
            }
        if (pick < 0)
            return;
        s_played[pick] = 1;
    } else {
        for (i = 1; i <= n; i++) {
            int k = (now + i) % n;
            if (MEM32(pl + k * 12 + 8)) {
                pick = k;
                break;
            }
        }
        if (pick < 0)
            return;
    }
    MEM8(SONG_ASKED) = (uint8_t)pick;
}

/* ── The card ──────────────────────────────────────────────── */

static uint32_t key_hash(const char *s)
{
    uint32_t h = 0, hi;
    for (; *s; s++) {
        uint8_t c = (uint8_t)*s;
        if (c >= 'a' && c <= 'z')
            c = MEM8(UPPER + c);
        h = (h << 4) + c;
        hi = h & 0xF0000000u;
        if (hi)
            h ^= hi >> 24;
        h &= ~hi;
    }
    return h;
}

/* The game's text for a string key ("$KSTR_..."), or NULL. */
static const char *game_string(const char *key)
{
    uint32_t t = MEM32(STRINGS), n, h, i;
    if (!t)
        return NULL;
    if (*key == '$')
        key++;
    h = key_hash(key);
    n = MEM32(t + 4);
    for (i = 0; i < n && i < 100000; i++)
        if (MEM32(t + 8 + i * 8) == h)
            return (const char *)XBOX_PTR(t + MEM32(t + 12 + i * 8));
    return NULL;
}

/* The game's 8-bit text (Windows-1252) as UTF-8 for the card. */
static void to_utf8(const char *in, char *out, int n)
{
    WCHAR w[128];
    MultiByteToWideChar(1252, 0, in, -1, w, 128);
    w[127] = 0;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL);
}

static void copy_str(uint32_t p, char *out, int n)
{
    out[0] = 0;
    if (p) {
        memcpy(out, (const void *)XBOX_PTR(p), (size_t)n - 1);
        out[n - 1] = 0;
    }
}

static void show(uint32_t st, uint32_t song)
{
    char name[80], key[80], title[192], artist[192];
    uint32_t songs = MEM32(st + 0x10);
    const char *a, *b;
    if (!songs)
        return;
    copy_str(MEM32(songs + song * 8), name, sizeof name);
    copy_str(MEM32(songs + song * 8 + 4), key, sizeof key);
    if (name[0] == '$') {               /* one of the game's own */
        a = game_string(name);
        b = key[0] == '$' ? game_string(key) : NULL;
        to_utf8(a ? a : name, title, sizeof title);
        to_utf8(b ? b : "", artist, sizeof artist);
    } else if (!bad_song_lookup(name, title, sizeof title, artist, sizeof artist)) {
        to_utf8(name, title, sizeof title);
        artist[0] = 0;
    }
    xbox_FramebufferShowNowPlaying(title, artist, 5000);
    fprintf(stderr, "[MUSIC] now playing: %s%s%s\n", title, artist[0] ? " - " : "", artist);
}

static DWORD WINAPI watch_thread(LPVOID unused)
{
    uint32_t last_pause = 0;
    int last_song = -1;
    (void)unused;
    for (;;) {
        uint32_t pause, pl;
        int song, n;
        Sleep(200);
        song = MEM8(SONG_NOW);
        pause = MEM32(SONG_PAUSE);
        n = playlist(&pl);
        /* A song starting sets the pause to 120 frames: that, or a change
         * of song, is a new one (a repeated song is the same song again). */
        if (song != 0xFF && song < n && (song != last_song || pause > last_pause)
            && MEM32(BAD_MUSIC_MODE) == 2 && bad_music_titles()) {
            uint32_t st = MEM32(pl + song * 12), k = MEM32(pl + song * 12 + 4);
            if (st && k < MEM32(st + 0xC))
                show(st, k);
        }
        last_song = song;
        last_pause = pause;
    }
}

void bad_music_start(void)
{
    HANDLE h = CreateThread(NULL, 0, watch_thread, NULL, 0, NULL);
    if (h)
        CloseHandle(h);
}

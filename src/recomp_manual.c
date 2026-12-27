/**
 * Manual function overrides and ICALL diagnostics
 *
 * This file provides:
 *   - recomp_lookup_manual()  : intercept specific Xbox VAs with hand-written code
 *   - recomp_icall_fail_log() : log when an indirect call target can't be resolved
 *   - ICALL trace ring buffer  : globals used by the RECOMP_ICALL macro
 *
 * The recomp pipeline generates an auto-dispatch table (recomp_lookup) that
 * resolves most function addresses. recomp_lookup_manual() is called FIRST,
 * giving you a chance to override any function with a custom implementation.
 *
 * Common reasons to add manual overrides:
 *   - Trace a function to understand call flow (wrap the generated version)
 *   - Fix a function the lifter translated incorrectly
 *   - Stub out a function that crashes (return early, set eax to a safe value)
 *   - Redirect a function to a native implementation (e.g., skip CRT init)
 *   - Intercept D3D/audio calls for custom rendering or sound
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* ── ICALL trace ring buffer ───────────────────────────────── */

/*
 * These globals are written by the RECOMP_ICALL macro (defined in
 * recomp_types.h) every time an indirect call is dispatched. When a
 * crash occurs, the VEH handler or recomp_icall_fail_log() can dump
 * the last 16 call targets to help you trace what happened.
 *
 * The runtime owns them: xbox_kernel defines all three in
 * src/kernel/xbox_memory_layout.c, and recomp_types.h declares them extern.
 * Declare, do not define -- a definition here as well is a duplicate symbol,
 * and a project copied from this template failed to link on all three:
 *
 *   xbox_memory_layout.obj : error LNK2005: g_icall_count already defined
 *                            in recomp_manual.obj
 */
extern volatile uint32_t g_icall_trace[16];
extern volatile uint32_t g_icall_trace_idx;
extern volatile uint64_t g_icall_count;

typedef void (*recomp_func_t)(void);

/* ── Register state (defined in xbox_memory_layout.c) ──────── */

#include "gen/recomp_types.h"   /* thread-local register model (replaces a plain extern) */
__declspec(dllimport) unsigned long __stdcall GetCurrentThreadId(void);
extern ptrdiff_t g_xbox_mem_offset;


/* ── Manual function overrides ─────────────────────────────── */

/*
 * Return a function pointer to override the given Xbox VA, or NULL
 * to fall through to the auto-generated dispatch table.
 *
 * This is called on every indirect call (RECOMP_ICALL) and every
 * direct call through the dispatch table, so keep it fast. A chain
 * of if-statements on uint32_t compiles to a simple comparison
 * sequence; for large override tables, consider a sorted array
 * with binary search.
 *
 * Examples of common override patterns:
 *
 *   // Trace wrapper: log entry/exit around the generated function
 *   extern void sub_00012345(void);
 *   static void traced_sub_00012345(void) {
 *       fprintf(stderr, "[TRACE] sub_00012345 entered, eax=0x%08X\n", g_eax);
 *       sub_00012345();
 *       fprintf(stderr, "[TRACE] sub_00012345 returned, eax=0x%08X\n", g_eax);
 *   }
 *
 *   // Stub: skip a function entirely (return 0 in eax)
 *   static void stub_00067890(void) {
 *       g_eax = 0;
 *   }
 *
 *   // Fix: replace a broken lifted function with correct C
 *   static void fixed_sub_000ABCDE(void) {
 *       // Read arguments from stack/registers per calling convention
 *       uint32_t arg1 = g_ecx;
 *       uint32_t arg2 = MEM32(g_esp + 4);
 *       // ... correct implementation ...
 *       g_eax = result;
 *   }
 */
recomp_func_t recomp_lookup_manual(uint32_t xbox_va)
{
    /*
     * TODO: Add your overrides here. Examples:
     *
     * if (xbox_va == 0x00012345) return traced_sub_00012345;
     * if (xbox_va == 0x00067890) return stub_00067890;
     * if (xbox_va == 0x000ABCDE) return fixed_sub_000ABCDE;
     */

    (void)xbox_va;
    return (recomp_func_t)0;
}

/* ── ICALL failure logging ─────────────────────────────────── */

/*
 * Called when RECOMP_ICALL cannot resolve a target address.
 * This usually means one of:
 *   - A vtable dispatch to an address not in the dispatch table
 *   - A function pointer loaded from uninitialized or corrupt memory
 *   - A kernel thunk address that the bridge doesn't handle
 *
 * During early bring-up you will see many of these. Most are harmless
 * (the ICALL macro pops the dummy return address and continues).
 * Focus on the ones that cause crashes or incorrect behavior.
 */
void recomp_icall_fail_log(uint32_t va)
{
    fprintf(stderr, "[ICALL] Failed to resolve VA 0x%08X (total calls: %llu)\n",
            va, (unsigned long long)g_icall_count);

    /* Dump last 16 call targets from the ring buffer */
    fprintf(stderr, "  Recent ICALL targets:\n");
    for (int i = 0; i < 16; i++) {
        int idx = (g_icall_trace_idx - 16 + i) & 15;
        if (g_icall_trace[idx])
            fprintf(stderr, "    [%2d] 0x%08X\n", i, g_icall_trace[idx]);
    }
    fflush(stderr);
}

/* An indirect call whose target is not code: a null or wild function pointer.
 *
 * Skipping these is right -- calling a data address is worse -- but skipping
 * them *silently* is not. They almost always arrive inside a loop, so the
 * symptom is a hang with no output rather than a diagnosable null vtable call.
 *
 * Rate-limited per address: a spin can produce millions of these, and the
 * useful information is which addresses occur, not how often.
 */
void recomp_icall_not_code_log(uint32_t va)
{
    enum { SLOTS = 16 };
    static uint32_t seen[SLOTS];
    static uint64_t hits[SLOTS];
    static int count;
    int i;

    for (i = 0; i < count; i++)
        if (seen[i] == va)
            break;
    if (i == count) {
        if (count == SLOTS)
            return;
        seen[count] = va;
        hits[count] = 0;
        count++;
    }
    hits[i]++;
    /* Report at 1, 10, 100, 1000 ... rather than once. A single line says a
     * wild pointer was skipped; the progression says it is being skipped in a
     * loop, which is the difference between a curiosity and the reason the
     * title is hung. */
    {
        uint64_t n = hits[i];
        while (n >= 10 && n % 10 == 0)
            n /= 10;
        if (n != 1)
            return;
    }
    fprintf(stderr, "[NULLCALL] ret=%08X arg0=%08X eax=%08X ecx=%08X edx=%08X esi=%08X edi=%08X ebx=%08X"
                    " esp=%08X\n", (unsigned)MEM32(g_esp), (unsigned)MEM32(g_esp+4), (unsigned)g_eax,
            (unsigned)g_ecx, (unsigned)g_edx, (unsigned)g_esi, (unsigned)g_edi, (unsigned)g_ebx, (unsigned)g_esp);
    { uint32_t o = g_esi - 16; int q; if (o < 0x08000000u) { fprintf(stderr, "[NULLOBJ] esi-16:");
      for (q = 0; q < 80; q++) fprintf(stderr, "%s%02X", (q%16==0)?"\n  ":" ", (unsigned)MEM8(o+q));
      fprintf(stderr, "\n"); } }
    fprintf(stderr, "[ICALL] target 0x%08X is not code -- skipped %llu time(s) "
                    "(null or wild function pointer, at call #%llu)\n",
            va, (unsigned long long)hits[i],
            (unsigned long long)g_icall_count);
    fflush(stderr);
}

/* ── Untranslated instructions ───────────────────────────────────────────
 *
 * The lifter emits RECOMP_UNIMPL(text, va) at every instruction it has no
 * translation for, in place of the bare comment it used to leave. The
 * instruction is still a no-op; this only stops the omission being silent.
 * RECOMP_UNIMPL_TRAP=1 aborts at the first hit, at the guest address of the
 * cause rather than wherever the damage surfaces. */
#include <stdlib.h>

int xbox_gdlock_insn(const char *text, uint32_t va);   /* gd1 */
void recomp_unimpl(const char *text, uint32_t va)
{
    extern int xbox_gdlock_insn(const char *text, uint32_t va);
    /* cli and sti around a few memory accesses: hold off ISRs and DPCs, as on
     * the console, instead of doing nothing (kernel_hal.c, gd1). */
    if (xbox_gdlock_insn(text, va))
        return;
    if (xbox_gdlock_insn(text, va)) return;   /* gd1: cli/sti */
    static int printed;
    const char *trap = getenv("RECOMP_UNIMPL_TRAP");
    int stop = trap && *trap && *trap != '0';

    if (printed < 50 || stop) {
        printed++;
        fprintf(stderr,
                "[UNIMPL] untranslated instruction REACHED: `%s` at 0x%08X"
                " (a no-op; set RECOMP_UNIMPL_TRAP=1 to stop here)\n",
                text, va);
        fflush(stderr);
    }
    if (stop) abort();
}

/* ── BMX After Dark overrides ──────────────────────────────── */

#include <windows.h>
#include <math.h>

/* Every round of a spin-wait loop (lift.sh SPIN). The sites, found by
 * Aggressive Inline's and UC2's byte patterns in this XBE:
 *   0x0019C0DB  D3D, the fence loop in BlockOnFence's neighbour (AI 0x17CEEB)
 *   0x0019C47A  D3D, waits for PGRAPH 0x100410 bit 16 (AI 0x17D24A)
 *   0x0015273E  DirectSound's AC97 channel reset: `mov cl, [eax+FEC0010B];
 *               and cl, 2; test cl, cl; jne $` reads once and loops on cl.
 *               Each round reads again. UC2's toolkit also finishes a reset
 *               the write trap missed (xbox_Ac97CompleteReset); this branch
 *               has no such call yet. */
static void bad_spin_wait_hook(uint32_t va)
{
    static __declspec(thread) uint64_t n;
    static __declspec(thread) uint32_t last_va;

    if (va != last_va) {
        last_va = va;
        n = 0;
    }
    n++;
    if (va == 0x0015273Eu && g_eax < 0x80u) {
        SET_LO8(g_ecx, MEM8(0xFEC0010Bu + g_eax) & 2u);
        return;
    }
    if (n != 1000 && n != 100000 && n % 10000000 != 0)
        return;
    fprintf(stderr, "[spin] %08X round %llu tid %lu: eax %08X ecx %08X edx %08X"
                    " esi %08X edi %08X\n",
            va, (unsigned long long)n, GetCurrentThreadId(), g_eax, g_ecx,
            g_edx, g_esi, g_edi);
    fflush(stderr);
}

/* sub_00096450: the engine's hand-written memcpy(dst, src, n), cdecl,
 * returns dst, byte for byte Aggressive Inline's sub_00089F20. It copies the
 * bytes around an aligned run by computing an address inside a run of
 * movsb/movsd and jumping there (`add ecx, 0x9649C; jmp ecx`), which the
 * lifter can only send through the dispatch table: "Failed to resolve VA
 * 0x00096497 / 0x0009649C / 0x0009660D", then a bad pointer. Done natively;
 * memmove is safe either way. */
void sub_00096450(void)
{
    uint32_t dst = MEM32(g_esp + 4);
    uint32_t src = MEM32(g_esp + 8);
    uint32_t n   = MEM32(g_esp + 12);

    if (n)
        memmove((void *)XBOX_PTR(dst), (const void *)XBOX_PTR(src), n);
    g_eax = dst;
    g_esp += 4;                 /* ret: pop the return address */
}

/* sub_00122CB0: the C runtime's memcpy (MSVC's, overlap-safe), cdecl, the
 * same bytes as AI's sub_000F6BB0. Its tails go through jump tables into
 * `leave; ret` pieces that lift as functions with no frame. Done natively
 * before it bites. */
void sub_00122CB0(void)
{
    uint32_t dst = MEM32(g_esp + 4);
    uint32_t src = MEM32(g_esp + 8);
    uint32_t n   = MEM32(g_esp + 12);

    if (n)
        memmove((void *)XBOX_PTR(dst), (const void *)XBOX_PTR(src), n);
    g_eax = dst;
    g_esp += 4;                 /* ret: pop the return address */
}

/* Everything unlocked ([game] unlock_all, BAD_UNLOCK_ALL=1): what the cheat
 * "XXX RATED CHEAT" gives. The cheats are a table of (name, code) pairs at
 * 0x215510, 0x36 of them, matched in sub_0008E850; code bits 0-7 are the
 * category, bits 8-15 the item (0xFF = all), and XXX RATED CHEAT is 0xFF0F.
 * Rider records are 17 of 0x1FF4 bytes:
 *   1 levels:  byte 0x2921B7 + rider + level * 0x206 |= 1   (12 levels)
 *   2 movies:  dword 0x2B3960 + i * 4 |= 1                  (20)
 *   4 riders:  byte 0x291A24 + rider &= ~1                  (the lock bit)
 *   8 bikes:   byte 0x291A67 + rider = 5                    (bikes owned)
 * Applied once a second, only ever raising, so a new profile is unlocked as
 * soon as it exists; whatever the cheat screen also records is not set. */
#define BAD_RIDER_BASE  0x291A00u
#define BAD_RIDER_SIZE  0x1FF4u
#define BAD_RIDERS      17u
#define BAD_LEVEL_FLAG  0x7B7u      /* 0x2921B7 - BAD_RIDER_BASE */
#define BAD_LEVEL_SIZE  0x206u
#define BAD_LEVELS      12u
#define BAD_MOVIE_BITS  0x2B3960u
#define BAD_MOVIES      20u

/* sub_0011BD26: D3DXMatrixPerspectiveFovLH, LTCG form: fovy, aspect, zn,
 * zf on the stack (ret 16), the matrix out in ecx. The two cameras
 * (sub_00109E10 with a fixed 1.33, sub_00109F00 from the viewport) ask for
 * 4:3 only. With widescreen on ([display] widescreen and aspect) a 4:3
 * aspect becomes the window's, so the view widens at the sides (Hor+) and
 * the 640x480 frame is drawn anamorphic for the window to stretch back out.
 * [display] fov (percent) widens fovy too. Other aspects (split screen)
 * pass through. As Aggro Royale's sub_001003C2. */
extern int xbox_FramebufferWindowWidescreen(void);
extern float xbox_FramebufferWindowAspect(void);
extern int xbox_FramebufferWindowFov(void);
extern void sub_0011BD26_gen(void);
void sub_0011BD26(void)
{
    float aspect = MEMF(g_esp + 8);
    if (aspect > 1.32f && aspect < 1.34f) {
        int fov = xbox_FramebufferWindowFov();
        if (xbox_FramebufferWindowWidescreen())
            MEMF(g_esp + 8) = xbox_FramebufferWindowAspect();
        if (fov > 0) {
            float fovy = MEMF(g_esp + 4);
            MEMF(g_esp + 4) = 2.0f * atanf(tanf(fovy * 0.5f) * (1.0f + fov / 100.0f));
        }
    }
    sub_0011BD26_gen();
}

/* Imported levels: Aggressive Inline's and Dave Mirra 2's, converted into a
 * mod by tools/levels. Its levels.txt lists them, one "Name | FOLDER" a line;
 * its Scene.txt has a "local.<FOLDER>" scene for each.
 *
 * The level table (0x2206A0) has 12 slots of 16 bytes -- string code (for
 * string<code>.eus), folder, display name, flags -- and the rider records
 * room for 12 levels; the game uses 8. The level select lists 8 entries
 * (bmxmenuscriptGetLevelNames, sub_0008EEF0) in the order at 0x220694, and
 * on a pick the UI handler takes that order[SelectedIndex] as the level
 * (sub_0008BC90, after sub_000943C0 reads SelectedIndex; 12 or more is
 * refused). The imported levels are listed after the eight; picking one
 * points slot 8 (the unused "Secret Level", CMP_SCRT, whose files were
 * never shipped) at it and hands the handler 8. The folder and name live in
 * the test levels' strings (slots 9-11, never listed), rewritten. */
#define BAD_LEVEL_TABLE     0x2206A0u
#define BAD_LEVEL_ORDER     0x220694u
#define BAD_PLAYERS         0x220690u
#define BAD_PLAYER_RIDERS   0x2B39B3u   /* + player * 0x25: rider number */
#define BAD_SLOT_IMPORTED   8u
#define BAD_IMPORT_FOLDER   0x1E8218u   /* 32 bytes, was "MULLALY" etc. */
#define BAD_IMPORT_NAME     0x1E8238u   /* 72 bytes, up to 0x1E8280 */
#define BAD_LISTED          8u

typedef struct { char name[64], folder[32]; } BadImported;
static BadImported s_imported[64];
static int s_imported_count = -1;
static int s_imported_picked;      /* the last level picked was an imported one */

static void imported_load(void)
{
    const char *mods = getenv("RECOMP_MODS");
    s_imported_count = 0;
    while (mods && *mods) {
        const char *end = strchr(mods, ';');
        size_t n = end ? (size_t)(end - mods) : strlen(mods);
        char path[512], line[256];
        FILE *f;
        if (n && n < sizeof path - 16) {
            memcpy(path, mods, n);
            strcpy(path + n, "\\levels.txt");
            if ((f = fopen(path, "r")) != NULL) {
                int before = s_imported_count;
                while (fgets(line, sizeof line, f) && s_imported_count < 64) {
                    char name[64], folder[32];
                    if (line[0] == '#' || sscanf(line, " %63[^|]| %31[^| \t\r\n]", name, folder) != 2)
                        continue;
                    n = strlen(name);
                    while (n && (name[n - 1] == ' ' || name[n - 1] == '\t'))
                        name[--n] = 0;
                    snprintf(s_imported[s_imported_count].name, 64, "%s", name);
                    snprintf(s_imported[s_imported_count].folder, 32, "%s", folder);
                    s_imported_count++;
                }
                fclose(f);
                /* Every mod's list, in the mods' order (bad_setup makes one
                 * per game: ai-levels, dm2-levels). */
                if (s_imported_count > before)
                    fprintf(stderr, "[BAD] %d imported levels (%s)\n", s_imported_count - before, path);
            }
        }
        mods = end ? end + 1 : NULL;
    }
}

static int imported_count(void)
{
    if (s_imported_count < 0)
        imported_load();
    return s_imported_count;
}

static void imported_select(int k)
{
    uint32_t slot = BAD_LEVEL_TABLE + BAD_SLOT_IMPORTED * 16u;
    snprintf((char *)XBOX_PTR(BAD_IMPORT_FOLDER), 32, "%s", s_imported[k].folder);
    snprintf((char *)XBOX_PTR(BAD_IMPORT_NAME), 72, "%s", s_imported[k].name);
    MEM32(slot + 4) = BAD_IMPORT_FOLDER;
    MEM32(slot + 8) = BAD_IMPORT_NAME;
    fprintf(stderr, "[BAD] imported level %d: %s (%s) in slot %u\n", k,
            s_imported[k].name, s_imported[k].folder, BAD_SLOT_IMPORTED);
    fflush(stderr);
}

/* bmxmenuscriptGetLevelNames(var): the level select's items. The original's
 * eight, built the same way -- "!" before a level no player has unlocked,
 * or one marked single-player (flag 4) when there are two players -- and
 * then the imported levels by name. cdecl. */
void sub_0008EEF0(void)
{
    uint32_t arg = MEM32(g_esp + 4), var = arg ? MEM32(arg) : 0;   /* a variable reference */
    uint32_t save = g_esp, buf, players = MEM8(BAD_PLAYERS), i, p;
    int extra = imported_count();
    char *out;
    size_t len = 0;

    g_esp -= 0x1000;
    buf = g_esp + 0x40;
    out = (char *)XBOX_PTR(buf);
    out[0] = 0;
    for (i = 0; i < BAD_LISTED; i++) {
        uint32_t level = MEM8(BAD_LEVEL_ORDER + i);
        int unlocked = 0, locked;
        for (p = 0; p < players; p++) {
            uint32_t rider = MEM8(BAD_PLAYER_RIDERS + p * 0x25u);
            if (MEM8(0x2921B7u + rider * 0x1FF4u + level * 0x206u) & 1u)
                unlocked = 1;
        }
        locked = (players > 1 && (MEM8(BAD_LEVEL_TABLE + level * 16u + 12) & 4u)) ? 1 : !unlocked;
        len += snprintf(out + len, 0xF00 - len, "%s%s$KSTR_COM_LEVEL_OPT_%02u",
                        len ? "\n" : "", locked ? "!" : "", level);
    }
    for (i = 0; i < (uint32_t)extra && len < 0xE00; i++)
        len += snprintf(out + len, 0xF00 - len, "\n%s", s_imported[i].name);
    {
        static int shown;
        if (shown++ < 4) {
            fprintf(stderr, "[BAD] level list (players %u, var %08X type %X, order %02X %02X %02X %02X %02X %02X %02X %02X): %s\n",
                    players, var, var ? MEM32(var + 0xC) : 0,
                    MEM8(BAD_LEVEL_ORDER), MEM8(BAD_LEVEL_ORDER + 1), MEM8(BAD_LEVEL_ORDER + 2), MEM8(BAD_LEVEL_ORDER + 3),
                    MEM8(BAD_LEVEL_ORDER + 4), MEM8(BAD_LEVEL_ORDER + 5), MEM8(BAD_LEVEL_ORDER + 6), MEM8(BAD_LEVEL_ORDER + 7), out);
            fflush(stderr);
        }
    }
    if (var && (MEM32(var + 0xC) & 0xFu) == 2u) {
        uint32_t target = MEM32(MEM32(var + 0x1C) + 0x2C);
        recomp_func_t fn = recomp_lookup(target);
        if (fn) {
            g_esp -= 4; MEM32(g_esp) = buf;
            g_esp -= 4; MEM32(g_esp) = var;
            g_esp -= 4; MEM32(g_esp) = 0x0008F004u;   /* as the original's call */
            fn();
        }
    }
    g_esp = save + 4;                       /* ret */
}

/* The level select's preview movie. Its script picks a movie by list
 * position (0-7) and, past those, starts the last one again at every step:
 * Launch Pad's, restarted over and over while the imported levels are
 * browsed, and twice in 19 test runs the game hung in that restart (it
 * stopped while streaming menu\NASA.xmv). So while an imported level is
 * highlighted no preview is started. The highlighted entry comes from
 * bmxmenuscriptGetCharacterLvlInfo (sub_0008F8E0), which the script calls at
 * every step just before it starts the movie (sub_0008DA50,
 * bmxmenuscriptPlayMovie, half a second later). Both take a list of
 * variable references; an integer's value is read with its getter,
 * [[var+0x1C]+0x3C](var, &out). */
static uint32_t s_ls_index = 0xFFFFFFFFu;
static DWORD s_ls_when;

static int var_int(uint32_t var, uint32_t *out)
{
    uint32_t target;
    recomp_func_t fn;
    if (!var || (MEM32(var + 0xC) & 0xFu) != 2u || !MEM32(var + 0x1C))
        return 0;
    target = MEM32(MEM32(var + 0x1C) + 0x3C);
    if (!target || !(fn = recomp_lookup(target)))
        return 0;
    {
        uint32_t save = g_esp, slot;
        g_esp -= 0x20;
        slot = g_esp + 0x10;
        MEM32(slot) = 0;
        g_esp -= 4; MEM32(g_esp) = slot;
        g_esp -= 4; MEM32(g_esp) = var;
        g_esp -= 4; MEM32(g_esp) = 0x0008F911u;   /* as the original's call */
        fn();
        *out = MEM32(slot);
        g_esp = save;
    }
    return 1;
}

extern void sub_0008F8E0_gen(void);
void sub_0008F8E0(void)
{
    uint32_t args = MEM32(g_esp + 4), idx;
    if (args && var_int(MEM32(args + 4), &idx)) {
        s_ls_index = idx;
        s_ls_when = GetTickCount();
    }
    sub_0008F8E0_gen();
}

extern void sub_0008DA50_gen(void);
void sub_0008DA50(void)
{
    if (s_ls_index != 0xFFFFFFFFu && s_ls_index >= BAD_LISTED &&
        GetTickCount() - s_ls_when < 2000u) {
        g_esp += 4;                         /* ret: no preview for an imported level */
        return;
    }
    sub_0008DA50_gen();
}

/* sub_00011D40: posts a UI message. The level select's pick posts 0x4D
 * (returning to 0x0008C3BC) just after setting the game mode at 0x28B5BD
 * (0 from the tour; 3 when the menu state 0x224CE4 is 12).
 * BAD_FORCE_MODE=<n>: that mode instead, to see what each one plays. */
extern void sub_00011D40_gen(void);
void sub_00011D40(void)
{
    static int force = -2;
    if (force == -2) {
        const char *v = getenv("BAD_FORCE_MODE");
        force = v && *v ? atoi(v) : -1;
    }
    if (MEM32(g_esp) == 0x0008C3BCu) {
        /* Free ride (mode 2: no clock, no objectives, no score): the game
         * keeps it for its demo (sub_00014D60) and never offers it. Here
         * an imported level always starts in it, and any level does when
         * Y is held as it is picked. Modes: 0 challenge (the tour), 1
         * competition, 2 free ride, 3 session (the two-minute clock). */
        extern int usb_gamepad_report(int pad, uint8_t *out, int max);
        uint8_t report[20] = {0};
        int y_held = usb_gamepad_report(0, report, (int)sizeof report) >= 8 && report[7] > 0x40;
        int free_ride = (s_imported_picked && MEM8(0x28B5C2u) == BAD_SLOT_IMPORTED) || y_held;
        if (free_ride && MEM8(0x28B5BDu) == 0)
            MEM8(0x28B5BDu) = 2;
        if (force >= 0)
            MEM8(0x28B5BDu) = (uint8_t)force;
        fprintf(stderr, "[BAD] level start: level %u mode %u (menu state %u)%s%s\n",
                MEM8(0x28B5C2u), MEM8(0x28B5BDu), MEM32(0x224CE4u),
                free_ride ? ", free ride" : "", force >= 0 ? ", forced" : "");
    }
    sub_00011D40_gen();
}

/* sub_000943C0: reads a script variable into [esi]. At the level select's
 * pick (returning to 0x0008C36D, the variable SelectedIndex) an imported
 * level's index becomes slot 8, pointed at it. */
extern void sub_000943C0_gen(void);
void sub_000943C0(void)
{
    uint32_t ra = MEM32(g_esp), out = g_esi;
    sub_000943C0_gen();
    if (ra == 0x0008C36Du) {
        uint32_t v = MEM32(out);
        s_imported_picked = 0;
        if (imported_count() && v >= BAD_LISTED && v < BAD_LISTED + (uint32_t)s_imported_count) {
            imported_select((int)(v - BAD_LISTED));
            MEM32(out) = BAD_SLOT_IMPORTED;
            s_imported_picked = 1;
        }
    }
}

/* Secret features: bit n of the word at 0x291A00 is "unlocked" (a won
 * competition ORs it in) and of 0x291A02 "switched on" (the Cheats menu
 * toggles it). Create-a-rider offers the _TOPLESS parts only while bit 6
 * is on (sub_00075B30), and _HUL (green skin, MAKEMEANGRY) needs bit 5.
 * Bit 6 has no cheat: on the console it takes first place in both
 * competitions (Rampage, UGP Roots). */
#define BAD_FEATURES_UNLOCKED 0x291A00u
#define BAD_FEATURES_ON       0x291A02u
#define BAD_FEATURE_TOPLESS   0x40u

static int s_unlock_all, s_unlock_movies, s_topless, s_unlock_modes;

/* [tl] BAD_TOPLESS_PROBE=1: the create-a-rider filter's name tests
 * (sub_00123DB0, a strstr, called from sub_00075B30 for "_HUL" and
 * "_TOPLESS"): each asset name, the answer and the mode bits. */
extern void sub_00123DB0_gen(void);
void sub_00123DB0(void)
{
    static int on = -1;
    uint32_t ra = MEM32(g_esp), hay = MEM32(g_esp + 4), needle = MEM32(g_esp + 8);
    if (on < 0) {
        const char *v = getenv("BAD_TOPLESS_PROBE");
        on = v && *v == '1';
    }
    sub_00123DB0_gen();
    if (on && (ra == 0x00076598u || ra == 0x000765D7u)) {
        static unsigned shown;
        if (shown++ < 400) {
            fprintf(stderr, "[tl] %s in \"%s\": %s (modes on %04X, unlocked %04X)\n",
                    needle ? (const char *)XBOX_PTR(needle) : "?", hay ? (const char *)XBOX_PTR(hay) : "?",
                    g_eax ? "yes" : "no", MEM16(0x291A02u), MEM16(0x291A00u));
            fflush(stderr);
        }
    }
}

static DWORD WINAPI unlock_thread(LPVOID unused)
{
    unsigned applied = 0;
    (void)unused;
    for (;;) {
        uint32_t r, i;
        int changed = 0;
        Sleep(1000);
        if (s_unlock_all)
            for (r = 0; r < BAD_RIDERS; r++) {
                uint32_t rec = BAD_RIDER_BASE + r * BAD_RIDER_SIZE;
                for (i = 0; i < BAD_LEVELS; i++) {
                    uint32_t a = rec + BAD_LEVEL_FLAG + i * BAD_LEVEL_SIZE;
                    if (!(MEM8(a) & 1u)) { MEM8(a) |= 1u; changed = 1; }
                }
                if (MEM8(rec + 0x24) & 1u) { MEM8(rec + 0x24) &= 0xFEu; changed = 1; }
                if (MEM8(rec + 0x67) < 5u) { MEM8(rec + 0x67) = 5u; changed = 1; }
            }
        if (s_unlock_all || s_unlock_movies)
            for (i = 0; i < BAD_MOVIES; i++)
                if (!(MEM32(BAD_MOVIE_BITS + i * 4) & 1u)) {
                    MEM32(BAD_MOVIE_BITS + i * 4) |= 1u;
                    changed = 1;
                }
        /* The imported levels' slot, open to every rider. */
        if (s_imported_count > 0)
            for (r = 0; r < BAD_RIDERS; r++) {
                uint32_t a = BAD_RIDER_BASE + r * BAD_RIDER_SIZE + BAD_LEVEL_FLAG
                             + BAD_SLOT_IMPORTED * BAD_LEVEL_SIZE;
                if (!(MEM8(a) & 1u)) { MEM8(a) |= 1u; changed = 1; }
            }
        /* Unlocked and, the moment it is unlocked here, switched on; after
         * that the Cheats menu toggle is the player's and is left alone. */
        if (s_topless && !(MEM16(BAD_FEATURES_UNLOCKED) & BAD_FEATURE_TOPLESS)) {
            MEM16(BAD_FEATURES_UNLOCKED) |= BAD_FEATURE_TOPLESS;
            MEM16(BAD_FEATURES_ON) |= BAD_FEATURE_TOPLESS;
            changed = 1;
        }
        /* [game] unlock_modes: every other special mode in the Special
         * Modes list (bits 0-7), unlocked but left switched off. */
        if (s_unlock_modes && (MEM16(BAD_FEATURES_UNLOCKED) & 0xFFu) != 0xFFu) {
            MEM16(BAD_FEATURES_UNLOCKED) |= 0xFFu;
            changed = 1;
        }
        if (changed && applied++ < 8) {
            fprintf(stderr, "[BAD] unlocks set:%s%s%s\n", s_unlock_all ? " levels, riders, bikes" : "",
                    (s_unlock_all || s_unlock_movies) ? " movies" : "", s_topless ? " topless rider" : "");
            fflush(stderr);
        }
    }
}

static int env_is_1(const char *name)
{
    const char *v = getenv(name);
    return v && *v == '1';
}

/* Called from main.c once the image is mapped, before the entry point. */
void bad_manual_init(void)
{
    extern void (*g_xbox_spin_wait_hook)(uint32_t va);
    g_xbox_spin_wait_hook = bad_spin_wait_hook;
    {
        /* Screen-space 2D (HUD, menus) carries this z on every vertex, as
         * in Aggressive Inline: squeezed to the side when widescreen. */
        extern void xbox_Nv2aWidescreenHud(float z_marker);
        extern void xbox_Nv2aWidescreenHudSides(float left, float right);
        xbox_Nv2aWidescreenHud(1.52596e6f);
        /* No edges: the whole HUD stays one 4:3 layout around the centre.
         * The goal text is drawn a few words at a time right of centre, so
         * pulling elements to the nearest edge tore its lines apart (with
         * the thirds, and with the outer fifths too). */
        xbox_Nv2aWidescreenHudSides(0.0f, 1.0f);
    }
    s_unlock_all = env_is_1("BAD_UNLOCK_ALL");
    s_unlock_movies = env_is_1("BAD_UNLOCK_MOVIES");
    s_topless = env_is_1("BAD_TOPLESS_RIDER");
    s_unlock_modes = env_is_1("BAD_UNLOCK_MODES");
    if (s_unlock_all || s_unlock_movies || s_topless || s_unlock_modes || imported_count() > 0)
        CreateThread(NULL, 0, unlock_thread, NULL, 0, NULL);
}

/* [olist] The object list (head 0x26170C, tail 0x261710) is built from a
 * pool of 512 20-byte nodes at 0x265D30: next, prev, the object, two more.
 * sub_000BC770 adds an object at the tail, taking the first node whose
 * object is 0; sub_000BCA30 removes one by zeroing its node's object and
 * never unlinks it (the list is only cleared with the level). So a removed
 * node still in the list can be taken again and appended a second time:
 * after the last-added object is removed, the next add links the tail to
 * itself, and the next walk of the list (sub_000BCD50, every frame) never
 * ends. Imported Civic Center (AI) does this while loading and froze on
 * the loading screen. Removed nodes still in the list are hidden from the
 * pool search, so an add always takes a node that isn't linked. */
#define OLIST_HEAD   0x26170Cu
#define OLIST_POOL   0x265D30u
#define OLIST_NODES  512
extern void sub_000BC770_gen(void);
void sub_000BC770(void)
{
    uint32_t hidden[OLIST_NODES];
    int n = 0, steps = 0;
    uint32_t p;
    for (p = MEM32(OLIST_HEAD); p && steps < OLIST_NODES; p = MEM32(p), steps++)
        if (p >= OLIST_POOL && p < OLIST_POOL + OLIST_NODES * 20 && MEM32(p + 8) == 0) {
            MEM32(p + 8) = 1;           /* not free: still in the list */
            hidden[n++] = p;
        }
    sub_000BC770_gen();
    while (n)
        MEM32(hidden[--n] + 8) = 0;
}

/* [tgit] An instance's TGIT chunk (handler sub_001133B0) is kept as a blob:
 * sub_000C26B0 allocates 0x14 header bytes plus the chunk's bytes from the
 * size-class pools, and the instance points at it (+0x160). A script message
 * handler (sub_0007B0B0) copies a fixed 0x41-byte block (a 64-char name) to
 * blob data +4, so it expects at least 0x45 data bytes; BMX XXX's own levels
 * always have that. Imported AI Movie Lot carries shorter TGITs for objects
 * that get that message: the copy ran 5 bytes into the next block's
 * free-list header, the pool's free list looped, and leaving the level hung
 * in sub_00093B10 (black screen, GitHub issue #1). Short TGIT blobs are
 * padded with zeros. */
#define TGIT_MIN_DATA 0x48u
extern void sub_000C26B0_gen(void);
void sub_000C26B0(void)
{
    uint32_t d, n;
    if (MEM32(g_esp) != 0x001133ECu) { sub_000C26B0_gen(); return; }
    d = MEM32(g_edi);
    n = (d >> 4) & 0x3FFu;
    if ((d & 0xFFFFC00Fu) != 0x4003u || n >= TGIT_MIN_DATA) { sub_000C26B0_gen(); return; }
    MEM32(g_edi) = (d & ~0x3FF0u) | (TGIT_MIN_DATA << 4);
    sub_000C26B0_gen();
    MEM32(g_edi) = d;
    if (g_eax)
        memset((void *)XBOX_PTR(g_eax + 0x14u + n), 0, TGIT_MIN_DATA - n);
}

/* [tgitcache] sub_000BCCC0 finds an object's script data (the instance's
 * TGIT chunk, kept as a blob) and keeps the last answer (object 0x286A7C ->
 * data 0x286A80), cleared only when a level starts. An object freed while a
 * level loads can leave a new one at the same address, and the cache then
 * hands back the old object's data. In imported Museum (AI) a
 * DynamicsObject's init (sub_00025030) stored its rider record in stale
 * data and its own stayed 0; its messages then used a null record (a crash
 * at ride start, another on leaving). Before this, Movie Lot hung every
 * time; with the padding above alone it still did now and then.
 * The lookup is a few loads, so it is simply done every time. The key is
 * cleared after it too: three functions (around 0x806CB, 0x82264, 0x84814)
 * do the same lookup inline against the same cache, and with nothing left
 * in it they can only hit an entry they just made. */
extern void sub_000BCCC0_gen(void);
void sub_000BCCC0(void)
{
    MEM32(0x286A7Cu) = 0;
    sub_000BCCC0_gen();
    MEM32(0x286A7Cu) = 0;
}

/* [gp] The Gameplay tab's per-frame parts. sub_00018E60 is the music's
 * update, run once a frame on the game's thread in every mode: Hide HUD and
 * the music's every soundtrack and shuffle (hud.c, music.c) run just before
 * it. */
#include "hud.h"
#include "music.h"

extern void sub_00018E60_gen(void);
void sub_00018E60(void)
{
    uint32_t a = g_eax, c = g_ecx, d = g_edx;
    bad_hud_frame();
    bad_music_frame();
    g_eax = a; g_ecx = c; g_edx = d;
    sub_00018E60_gen();
}

/* [pace] The frame timer (sub_00096150, once a frame) times each frame by
 * QueryPerformanceCounter (sub_00121B6E, called from 0x0009615A), clamps it
 * to 16.7..33.3 ms and moves the world by the average of the last eight. On
 * the console the frame loop wakes right at each vblank, so every frame
 * reads a whole number of vblanks and the step is steady. Here the loop
 * reads the clock at an uneven point in the frame: the short readings clamp
 * to 16.7 and the long ones stay, so the step wobbled from frame to frame
 * (the camera's turn stepping unevenly, judder with frame generation off)
 * and the game ran fast. So that one caller gets a clock that moves by the
 * vblanks raised since its last call (xbox_VblankCount, the guest's 60 Hz),
 * as the console's would. Every other caller reads the real counter, and so
 * does this one while no vblank is being raised. */
extern uint32_t xbox_VblankCount(void);
extern void sub_00121B6E_gen(void);
void sub_00121B6E(void)
{
    static uint64_t s_frame_clock;
    static uint32_t s_vb_prev;
    static int s_started;
    uint64_t freq;
    uint32_t vb, out;

    vb = xbox_VblankCount();
    if (MEM32(g_esp) != 0x0009615Fu || vb == 0) {
        sub_00121B6E_gen();
        return;
    }
    freq = (uint64_t)MEM32(0x25C2D8u) | ((uint64_t)MEM32(0x25C2DCu) << 32);
    if (!s_started) {
        s_frame_clock = xbox_ReadTimeStampCounter();
        s_started = 1;
    } else {
        s_frame_clock += (uint64_t)(uint32_t)(vb - s_vb_prev) * (freq / 60u);
    }
    s_vb_prev = vb;
    out = MEM32(g_esp + 4);
    MEM32(out) = (uint32_t)s_frame_clock;
    MEM32(out + 4) = (uint32_t)(s_frame_clock >> 32);
    g_eax = 1;
    g_esp += 8;                           /* ret 4 */
}

/* Hide HUD (Gameplay > View, or F7): the riding HUD (score, meters, trick
 * names) goes, for clean screenshots; the pause menu stays.
 *
 * Each frame the game sets its riding HUD, the script object UI_overlay,
 * visible or not from one byte, [0x28B5B0] (sub_0001D230: Visible is set
 * when the byte is 0). Nothing else in the game reads it, and the game never
 * sets it in play, so hiding is that byte at 1. The pause menu is drawn
 * inside the same object, so the byte goes back to 0 while the game is
 * paused (the music's state then says 3) and to 1 again on the way back. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>

#include "gen/recomp_types.h"
#include "input/keyboard.h"
#include "gameplay.h"
#include "music.h"
#include "hud.h"

#define HUD_OFF 0x28B5B0u

static int s_set;                       /* we have the byte at 1 */

void bad_hud_frame(void)
{
    uint32_t mode = MEM32(BAD_MUSIC_MODE);
    int want;

    if (mode == 2 && xbox_FramebufferKeyPresses(VK_F7))
        bad_hud_set_hidden(!bad_hud_hidden());
    want = bad_hud_hidden() && mode == 2;
    if (want) {
        if (!s_set)
            fprintf(stderr, "[HUD] hidden\n");
        MEM8(HUD_OFF) = 1;
        s_set = 1;
    } else if (s_set) {
        MEM8(HUD_OFF) = 0;
        s_set = 0;
        fprintf(stderr, "[HUD] shown\n");
    }
}

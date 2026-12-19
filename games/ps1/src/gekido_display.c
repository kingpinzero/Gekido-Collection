/*
 * Gekido 60 Hz support: vertical screen position.
 *
 * The game keeps a user "screen position" (Options menu, 0..40) in its
 * settings block (*0x800A45CC + 0x5B4 = X, + 0x5B6 = Y) and copies it into
 * 0x800B67E8/0x800B67EA and both DISPENV screen rects (0x800C6F24/26,
 * 0x800C6FC4/C6) before every buffer swap. The PAL default Y of 30 centres
 * 240 lines in the 288-line PAL frame; in NTSC (the "60 Hz" mod) the same
 * offset pushes the bottom 30 lines past the end of the 240-line frame, which
 * cut off the loading bar. The recompiled runtime shows the whole display
 * (there is no TV overscan to compensate), so in NTSC the vertical offset is
 * held at 0. The horizontal offset is left to the player.
 */
#include "mod_plugins.h"

#include <stdint.h>

#define ADDR_NTSC_FLAG      0x800B67ECu
#define ADDR_SETTINGS_PTR   0x800A45CCu
#define SETTINGS_SCREEN_Y   0x5B6u
#define ADDR_SCREEN_Y       0x800B67EAu
#define ADDR_DISP0_SCREEN_Y 0x800C6F26u
#define ADDR_DISP1_SCREEN_Y 0x800C6FC6u

static void zero_half(uint32_t addr)
{
    if (psx_mod_read_half(addr) != 0)
        psx_mod_write_half(addr, 0);
}

static void ntsc_screen_position(void)
{
    if (psx_mod_read_half(ADDR_NTSC_FLAG) == 0)
        return;
    uint32_t settings = psx_mod_read_word(ADDR_SETTINGS_PTR);
    if ((settings & 0xFFE00000u) == 0x80000000u)   /* inside main RAM */
        zero_half(settings + SETTINGS_SCREEN_Y);
    zero_half(ADDR_SCREEN_Y);
    zero_half(ADDR_DISP0_SCREEN_Y);
    zero_half(ADDR_DISP1_SCREEN_Y);
}

PSX_MOD_CONSTRUCTOR(gekido_register_display)
{
    psx_mod_register_vblank_plugin("gekido.display.ntsc-screen-position",
                                   ntsc_screen_position);
}

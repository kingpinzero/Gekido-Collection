/*
 * Gekido Collection TV frame: original artwork (assets/bezel_tv.png, made by
 * the collection's art/make_bezels.py) drawn behind the 4:3 game image in the
 * side margins. The path is relative to the executable's directory.
 */
#include "mod_plugins.h"

static void tv_frame(void)
{
    (void)psx_mod_set_bezel_artwork("assets/bezel_tv.png");
}

PSX_MOD_CONSTRUCTOR(gekido_register_bezel)
{
    psx_mod_register_activation_plugin("gekido.presentation.tv-frame", tv_frame);
}

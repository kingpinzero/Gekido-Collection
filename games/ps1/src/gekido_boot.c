/*
 * Gekido boot options (SLES-01241).
 *
 * Language: the front-end overlay (entry 0x80128028, gp 0x801677FC) opens on
 * the language menu unless the settings block has "back from game" (+0x1AF)
 * or +0xE4 set; in that case it takes its own shortcut, stores language 1
 * (English) in gp+4 and settings+0xF4, loads the texts (0x801377D4) and opens
 * the main menu. We make that shortcut unconditional and give it the language
 * chosen in the Mods page:
 *   0x80128D10  bnez v0, +5        -> beq zero, zero, +5
 *   0x80128D14  addiu s0, zero, 1  -> addiu s0, zero, <language>
 * The patch is applied from the entry of the Exec wrapper 0x80010760, i.e.
 * after the overlay is in RAM and before any of its code runs. Every word is
 * checked first, so another overlay at the same address is never touched.
 * Language ids are the menu order + 1: 1 English, 2 Deutsch, 3 Francais,
 * 4 Espanol, 5 Italiano.
 */
#include "mod_plugins.h"

#include <string.h>

#define LANG_BRANCH      0x80128D10u
#define LANG_BRANCH_OLD  0x14400005u /* bnez v0, 0x80128D28 */
#define LANG_BRANCH_NEW  0x10000005u /* b    0x80128D28     */
#define LANG_VALUE       0x80128D14u
#define LANG_VALUE_OLD   0x24100001u /* addiu s0, zero, 1   */
#define LANG_STORE_GP    0x80128D28u
#define LANG_STORE_GP_W  0xAF900004u /* sw s0, 4(gp)        */
#define LANG_STORE_SET   0x80128D30u
#define LANG_STORE_SET_W 0xAC7000F4u /* sw s0, 0xF4(v1)     */

static uint32_t s_language = 5;

static void boot_language_activate(void)
{
    char v[16];
    s_language = 5;
    if (!psx_mod_current_option_value("language", v, sizeof v) || !v[0])
        return;
    if (!strcmp(v, "en")) s_language = 1;
    else if (!strcmp(v, "de")) s_language = 2;
    else if (!strcmp(v, "fr")) s_language = 3;
    else if (!strcmp(v, "es")) s_language = 4;
    else s_language = 5;
}

static void boot_language_exec(struct CPUState *cpu, uint32_t address)
{
    (void)cpu; (void)address;
    if (psx_mod_read_word(LANG_BRANCH) != LANG_BRANCH_OLD ||
        psx_mod_read_word(LANG_VALUE) != LANG_VALUE_OLD ||
        psx_mod_read_word(LANG_STORE_GP) != LANG_STORE_GP_W ||
        psx_mod_read_word(LANG_STORE_SET) != LANG_STORE_SET_W)
        return;
    psx_mod_write_code_word(LANG_BRANCH, LANG_BRANCH_NEW);
    psx_mod_write_code_word(LANG_VALUE, 0x24100000u | s_language);
    psx_mod_counter_add("gekido.boot.language.patched", 1);
}

PSX_MOD_CONSTRUCTOR(gekido_register_boot)
{
    psx_mod_register_activation_plugin("gekido.boot.language", boot_language_activate);
    psx_mod_register_function_entry_plugin("gekido.boot.language", 0x80010760u,
                                           boot_language_exec);
}

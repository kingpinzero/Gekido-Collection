/*
 * Gekido: Urban Fighters (PAL, SLES-01241) — progress cheats.
 *
 * The progress block lives at 0x800B4xxx in the PAL build: the USA GameShark
 * addresses shifted by -0x2B80. Verified in the recompiled runtime:
 *   0x800B41A4  P1 character id (Travis = 1, Michelle = 3)
 *   0x800B41DA  continues (3 at the start of Urban Fighters)
 *   0x800B45F0  unlocked-character mask, 0x005A on a new game:
 *               bits 1,3,4,6 = Travis, Michelle, Tetsuo, Ushi.
 *               The two secret fighters are bit 2 (Gorilla) and bit 5 (Kobuchi).
 *   0x800B46A0 / A6AC / 46B8 / 46C4  Shadow Fighter / Team Battle /
 *               Survival / Street Gang Battle mode flags (USA layout).
 *
 * Gameplay values (verified in the recompiled runtime, Urban Fighters):
 *   0x800A4682  stage timer in ticks, 180 per displayed second
 *               (the HUD shows ticks / 180: 14993 -> "83").
 *   0x800BB3C8  player 1 fighter record; players 2-4 follow every 0x1A0
 *               (the game's own init loops over the four records with that
 *               stride, 0x80026C60). In each record:
 *     +0x116  energy; damage is subtracted here (0x8004C9E8), 0 = KO
 *     +0x118  energy shown by the bar, drains towards +0x116 (0x8004E754)
 *     +0x130  vitality: full energy is vitality * 10 (0x8004CA80, 0x80043610)
 *     +0x134  lives (writing 5 shows "x5")
 *     +0x15B  set on records driven by a player (1 for P1 in story mode);
 *             hits on records without it feed the damage score (0x8004C9E4)
 * A record is live while its energy is above zero, its vitality is set and
 * it is player-driven, so CPU fighters in a record slot stay beatable.
 *
 * Each feature re-applies its value at every guest VBlank, the way a cheat
 * cartridge does, so the game's own initialisation cannot undo it. Unlock
 * flags live in the save block: saving to a memory card keeps them.
 * Plugins never run in netplay (the framework clears the mod plan there).
 */
#include "mod_plugins.h"

#include <stdint.h>

#define ADDR_CONTINUES      0x800B41DAu
#define ADDR_CHAR_MASK      0x800B45F0u
#define SECRET_CHAR_BITS    ((1u << 2) | (1u << 5)) /* Gorilla, Kobuchi */

static const uint32_t k_mode_flags[] = {
    0x800B46A0u, /* Shadow Fighter */
    0x800B46ACu, /* Team Battle */
    0x800B46B8u, /* Survival */
    0x800B46C4u, /* Street Gang Battle */
};

#define ADDR_TIMER          0x800A4682u
#define TIMER_MAX_TICKS     (99u * 180u + 179u)   /* shows "99" */
#define ADDR_P1_RECORD      0x800BB3C8u
#define PLAYER_STRIDE       0x1A0u
#define REC_ENERGY          0x116u
#define REC_ENERGY_SHOWN    0x118u
#define REC_VITALITY        0x130u
#define REC_LIVES           0x134u
#define REC_PLAYER          0x15Bu
#define LIVES_FLOOR         3u

/* Full energy of a live player record, or 0 when the slot is not in play. */
static int16_t full_energy(uint32_t rec)
{
    int16_t vitality = (int16_t)psx_mod_read_half(rec + REC_VITALITY);
    int16_t energy = (int16_t)psx_mod_read_half(rec + REC_ENERGY);
    if (vitality <= 0 || vitality > 3000 || energy <= 0 ||
        psx_mod_read_byte(rec + REC_PLAYER) == 0)
        return 0;
    return (int16_t)(vitality * 10);
}

static void infinite_time(void)
{
    if (psx_mod_read_half(ADDR_TIMER) < TIMER_MAX_TICKS)
        psx_mod_write_half(ADDR_TIMER, (uint16_t)TIMER_MAX_TICKS);
}

static void infinite_lives(void)
{
    for (uint32_t p = 0; p < 4; p++) {
        uint32_t rec = ADDR_P1_RECORD + p * PLAYER_STRIDE;
        if (!full_energy(rec))
            continue;
        if (psx_mod_read_half(rec + REC_LIVES) < LIVES_FLOOR)
            psx_mod_write_half(rec + REC_LIVES, (uint16_t)LIVES_FLOOR);
    }
}

static void infinite_energy(void)
{
    for (uint32_t p = 0; p < 4; p++) {
        uint32_t rec = ADDR_P1_RECORD + p * PLAYER_STRIDE;
        int16_t full = full_energy(rec);
        if (!full)
            continue;
        if ((int16_t)psx_mod_read_half(rec + REC_ENERGY) < full)
            psx_mod_write_half(rec + REC_ENERGY, (uint16_t)full);
        if ((int16_t)psx_mod_read_half(rec + REC_ENERGY_SHOWN) < full)
            psx_mod_write_half(rec + REC_ENERGY_SHOWN, (uint16_t)full);
    }
}

static void secret_characters(void)
{
    uint16_t mask = psx_mod_read_half(ADDR_CHAR_MASK);
    if ((mask & SECRET_CHAR_BITS) != SECRET_CHAR_BITS)
        psx_mod_write_half(ADDR_CHAR_MASK, (uint16_t)(mask | SECRET_CHAR_BITS));
}

static void all_modes(void)
{
    for (unsigned i = 0; i < sizeof k_mode_flags / sizeof k_mode_flags[0]; i++)
        if (psx_mod_read_half(k_mode_flags[i]) == 0)
            psx_mod_write_half(k_mode_flags[i], 1);
}

static void infinite_continues(void)
{
    if (psx_mod_read_half(ADDR_CONTINUES) != 3)
        psx_mod_write_half(ADDR_CONTINUES, 3);
}

PSX_MOD_CONSTRUCTOR(gekido_register_cheats)
{
    psx_mod_register_vblank_plugin("gekido.cheats.secret-characters", secret_characters);
    psx_mod_register_vblank_plugin("gekido.cheats.all-modes", all_modes);
    psx_mod_register_vblank_plugin("gekido.cheats.infinite-continues", infinite_continues);
    psx_mod_register_vblank_plugin("gekido.cheats.infinite-lives", infinite_lives);
    psx_mod_register_vblank_plugin("gekido.cheats.infinite-time", infinite_time);
    psx_mod_register_vblank_plugin("gekido.cheats.infinite-energy", infinite_energy);
}

/*
 * Gekido netplay host policy (SLES-01241).
 *
 * psxrecomp refuses frontend netplay unless the title declares which host
 * simulation contexts it qualifies ("host simulation catalog"). Gekido runs
 * the vanilla simulation, so it registers one portable x64 profile for the
 * backend this executable was compiled with. Admission still binds both
 * peers to the identical executable artifact, disc image, BIOS and session
 * content; this catalog grants no cross-build play.
 */
#include "mod_plugins.h"
#include "netplay_host_catalog.h"

#include <string.h>

#define GEKIDO_HOST_PROFILE  "gekido.vanilla.x64"
#define GEKIDO_HOST_REVISION 1u

static int gekido_host_profiles(const PSXModNetplayHostStartup *c,
                                PSXHostProfileCatalog *out)
{
    static PSXHostProfileRule rule;
    if (!out) return 0;
    out->rules = NULL;
    out->count = 0;
    if (!c || c->cpu.architecture != PSX_HOST_ARCH_X64 || c->fp_contract != 2 ||
        !c->interpreted_overlays_sealed || !c->builtin_linked_bios ||
        !c->compiled_backends ||
        (c->available_backends & c->compiled_backends) != c->compiled_backends)
        return 0;
    memset(&rule, 0, sizeof rule);
    strcpy(rule.profile, GEKIDO_HOST_PROFILE);
    rule.revision = GEKIDO_HOST_REVISION;
    rule.priority = 1;
    rule.flags = PSX_HOST_PROFILE_PORTABLE | PSX_HOST_PROFILE_DIRECT_LOOPBACK;
    /* Title-defined qualification id: "GEKIDO-SLES01241-VANILLA-X64-R1". */
    memcpy(rule.qualification, "GEKIDO-SLES01241-VANILLA-X64-R1", 32);
    rule.implementation_count = 1;
    rule.implementations[0].backend = c->compiled_backends;
    rule.implementations[0].architectures = 1u << PSX_HOST_ARCH_X64;
    rule.implementations[0].required_features = 0;
    out->rules = &rule;
    out->count = 1;
    return 1;
}

PSX_MOD_CONSTRUCTOR(gekido_register_netplay)
{
    (void)psx_mod_register_vanilla_host_profiles(gekido_host_profiles);
}

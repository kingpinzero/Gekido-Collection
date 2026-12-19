# Gekido Advance Recompiled

Static recompilation of *Gekido Advance: Kintaro's Revenge* (Game Boy Advance,
Europe, AGEP) to native PC, built on [gbarecomp](https://github.com/mstan/gbarecomp)
with the shared recomp-ui launcher. Part of the Gekido Collection.

Inputs (not tracked): the original ROM (see `baserom.md`) and an open-source
replacement GBA BIOS (`gba_bios.bin`, SHA-1 `598c0b2c6c5d15bbba218773574c9e7856d141f3`),
placed as `bios/gba_bios.bin` next to the executable. The BIOS is only needed at
run time; the build itself uses the HLE profile without a BIOS image.

Install it with the collection setup (see the README at the top of the repository);
`patches/gbarecomp-gekido.patch` holds our changes to the pinned gbarecomp
(BIOS check, console frame).

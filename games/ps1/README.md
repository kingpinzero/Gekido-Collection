# Gekido: Urban Fighters - PSXRecomp project

Static recompilation of *Gekido: Urban Fighters* (PlayStation, PAL, SLES-01241)
on [PSXRecomp](https://github.com/mstan/psxrecomp). Part of the Gekido Collection:
install it with the collection setup (see the README at the top of the repository).

- `game.toml`: title configuration, build-time patches (frame lock), video options.
- `mods/preloaded/packages/`: the Gekido mods (boot options, cheats, TV frame).
- `src/`: the trusted plugins behind those mods and the netplay host profile.
- `patches/psxrecomp-gekido.patch`: our changes to the pinned PSXRecomp.

`generated/` (the game translated to C) is not tracked: the setup makes it from
your disc with `psxrecomp_cli.py generate --disc`. By hand:

```bash
git -C psxrecomp apply ../patches/psxrecomp-gekido.patch
./psxrecomp/tools/ci/build_emitters.sh
python3 psxrecomp/psxrecomp_cli.py generate --config game.toml --project-root . --disc <your>.cue
python3 psxrecomp/psxrecomp_cli.py rebuild --config game.toml --project-root . --build-dir build-release --no-pgo \
    --cmake-extra=-DPSX_RELEASE_CHANNEL=public
```

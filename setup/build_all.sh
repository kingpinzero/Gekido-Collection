#!/usr/bin/env bash
# build_all.sh - Gekido Collection: lavoro vero del setup.
# Lanciato dal setup (Windows: MSYS2 portatile in _build/msys64, shell MINGW64).
# Variabili dal setup:
#   GKC_DEST         cartella d'installazione (barre /)
#   GKC_PS1_CUE      .cue del disco PS1 verificato (vuoto = salta il PS1)
#   GKC_GBA_ROM      ROM GBA verificata          (vuoto = salta il GBA)
#   GKC_GBA_BIOS     BIOS GBA verificato
#   GKC_COVERS       1 = scarica le copertine
#   GKC_COVERS_DIR   cartella con le immagini dell'utente (facoltativa)
#   GKC_CLEAN        1 = elimina i file intermedi alla fine
# Protocollo verso il setup: "@@STEP k n testo_it|text_en", "@@FAIL motivo_it|reason_en".
set -uo pipefail

DEST="${GKC_DEST:?}"
BUILD="$DEST/_build"
SRC="$BUILD/src"
COLL="$DEST/Collection"
N=7
mkdir -p "$BUILD/logs" "$SRC" "$COLL/games" "$DEST/dumps" "$DEST/artwork"
LOG="$BUILD/logs/install-$(date +%Y%m%d-%H%M%S).log"
exec > >(tee -a "$LOG") 2>&1

# Sorgenti: la repository della collection (GitHub, oppure un .bundle accanto
# allo script per le prove), alla versione di questo setup; i motori sono suoi
# sottomoduli, fissati alla versione provata.
REPO="${GKC_REPO:-https://github.com/kingpinzero/Gekido-Collection.git}"
REF="${GKC_REF:-v1.0.1}"   # this setup = this tag of the repository

case "$(uname -s)" in MINGW*|MSYS*) WIN=1 ;; *) WIN=0 ;; esac
[ "$WIN" = 1 ] && export PATH="/mingw64/bin:$PATH"
JOBS="$(nproc 2>/dev/null || echo 2)"; [ "$JOBS" -gt 8 ] && JOBS=8

CUR=""
step() { CUR="$2"; echo "@@STEP $1 $N $2"; echo "==== $1/$N ${2%%|*} ===="; }
fail() { echo "@@FAIL ${1}"; echo "ERRORE: ${1%%|*}"; exit 1; }
run()  { "$@" || fail "Si e' fermato a: ${CUR%%|*} (vedi Dettagli e _build/logs)|Stopped at: ${CUR##*|} (see Details and _build/logs)"; }

# ---------------------------------------------------------------------------
step 1 "Strumenti di compilazione (MSYS2)|Build tools (MSYS2)"
PKGS="git patch curl mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-ccache mingw-w64-x86_64-python mingw-w64-x86_64-pkgconf mingw-w64-x86_64-SDL2 mingw-w64-x86_64-sdl3"
if [ "$WIN" = 1 ]; then
    if [ ! -f "$BUILD/.tools-ok" ] || [ "$(cat "$BUILD/.tools-ok")" != "$PKGS" ]; then
        # Il primo -Syu puo' aggiornare il nucleo di MSYS2 e chiudersi: va ripetuto.
        echo "@@RANGE 0.55 0.65"
        pacman -Syu --noconfirm || true
        pacman -Syu --noconfirm || true
        echo "@@RANGE 0.65 1"
        run pacman -S --needed --noconfirm $PKGS
        echo "$PKGS" > "$BUILD/.tools-ok"
    else
        echo "strumenti gia' presenti"
    fi
else
    echo "Linux: uso gli strumenti del sistema"
fi

# ---------------------------------------------------------------------------
# windres (binutils) finds its preprocessor next to its own exe and runs it
# through cmd.exe without quotes: with a space in the path ("Gekido Collection")
# every .rc fails. Naming the preprocessor explicitly avoids the lookup. RCFLAGS
# seeds CMAKE_RC_FLAGS on a first configure; caches made before the fix get it too.
if [ "$WIN" = 1 ]; then
    export RCFLAGS="--preprocessor=gcc --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED"
    for c in "$BUILD"/src/*/build*/CMakeCache.txt "$BUILD"/src/*/*/build*/CMakeCache.txt; do
        [ -f "$c" ] || continue
        grep -q '^CMAKE_RC_FLAGS:STRING=.*--preprocessor' "$c" && continue
        sed -i "s|^CMAKE_RC_FLAGS:STRING=.*|CMAKE_RC_FLAGS:STRING=$RCFLAGS|" "$c"
        grep -q '^CMAKE_RC_FLAGS:STRING=' "$c" || rm -f "$c"
    done
fi

step 2 "Copio i tuoi file in dumps|Copying your files to dumps"
PS1_CUE=""
if [ -n "${GKC_PS1_CUE:-}" ]; then
    mkdir -p "$DEST/dumps/ps1"
    cue_dir="$(dirname "$GKC_PS1_CUE")"
    if [ "$(cd "$cue_dir" && pwd)" != "$(cd "$DEST/dumps/ps1" && pwd)" ]; then
        run cp -f "$GKC_PS1_CUE" "$DEST/dumps/ps1/"
        # i .bin indicati dal .cue, e il .sbi con lo stesso nome se c'e'
        grep -o 'FILE "[^"]*"' "$GKC_PS1_CUE" | sed 's/^FILE "//;s/"$//' | while IFS= read -r f; do
            cp -f "$cue_dir/$f" "$DEST/dumps/ps1/" || exit 1
        done || fail "Non riesco a copiare i .bin del disco|Cannot copy the disc's .bin files"
        sbi="${GKC_PS1_CUE%.*}.sbi"; [ -f "$sbi" ] && cp -f "$sbi" "$DEST/dumps/ps1/"
    fi
    PS1_CUE="$DEST/dumps/ps1/$(basename "$GKC_PS1_CUE")"
fi
GBA_ROM=""; GBA_BIOS=""
if [ -n "${GKC_GBA_ROM:-}" ] && [ -n "${GKC_GBA_BIOS:-}" ]; then
    mkdir -p "$DEST/dumps/gba"
    GBA_ROM="$DEST/dumps/gba/gekido_advance_eur.gba"; GBA_BIOS="$DEST/dumps/gba/gba_bios.bin"
    [ "$GKC_GBA_ROM" -ef "$GBA_ROM" ] || run cp -f "$GKC_GBA_ROM" "$GBA_ROM"
    [ "$GKC_GBA_BIOS" -ef "$GBA_BIOS" ] || run cp -f "$GKC_GBA_BIOS" "$GBA_BIOS"
fi
[ -n "$PS1_CUE$GBA_ROM" ] || fail "Nessun gioco da installare|No game to install"

# ---------------------------------------------------------------------------
step 3 "Scarico i sorgenti dei progetti|Downloading the project sources"
COL_SRC="$SRC/Gekido-Collection"
bundle="$BUILD/Gekido-Collection.bundle"
if [ ! -d "$COL_SRC/.git" ]; then
    if [ -f "$bundle" ]; then run git clone --no-checkout "$bundle" "$COL_SRC"
    else run git clone --no-checkout "$REPO" "$COL_SRC"; fi
fi
if [ -f "$bundle" ]; then run git -C "$COL_SRC" fetch "$bundle" "$REF"
else run git -C "$COL_SRC" fetch origin "$REF"; fi
run git -C "$COL_SRC" checkout -f FETCH_HEAD
run git -C "$COL_SRC" submodule sync --recursive
run git -C "$COL_SRC" submodule update --init --recursive --force
PS1_SRC="$COL_SRC/games/ps1"; GBA_SRC="$COL_SRC/games/gba"
# A renamed or moved installation: CMake refuses a cache made in another
# folder, so those build folders are made again (sources and tools stay).
find "$SRC" -maxdepth 7 -name CMakeCache.txt 2>/dev/null | while IFS= read -r c; do
    [ -f "$c" ] || continue
    d="$(dirname "$c")"; want="$d"; [ "$WIN" = 1 ] && want="$(cygpath -m "$d")"
    have="$(sed -n 's/^CMAKE_CACHEFILE_DIR:INTERNAL=//p' "$c" | tr -d '\r')"
    if [ -n "$have" ] && [ "${have,,}" != "${want,,}" ]; then echo "cartella spostata, rifaccio: $d"; rm -rf "$d"; fi
done
# the two separate repositories of the first test setups are no longer used
rm -rf "$SRC/GekidoRecomp" "$SRC/GekidoAdvanceRecomp"

# ---------------------------------------------------------------------------
step 4 "Ricompilo Gekido: Urban Fighters (PS1)|Recompiling Gekido: Urban Fighters (PS1)"
if [ -n "$PS1_CUE" ]; then
    cd "$PS1_SRC"
    run git -C psxrecomp checkout -- .
    run git -C psxrecomp apply ../patches/psxrecomp-gekido.patch
    echo "@@RANGE 0 0.15"
    run ./psxrecomp/tools/ci/build_emitters.sh
    echo "@@RANGE 0.15 0.25"
    # il codice del gioco nasce qui, dal TUO disco
    run python3 psxrecomp/psxrecomp_cli.py generate --config game.toml --project-root . --disc "$PS1_CUE"
    echo "@@RANGE 0.25 0.92"
    run python3 psxrecomp/psxrecomp_cli.py rebuild --config game.toml --project-root . \
        --build-dir build-release --no-pgo \
        --cmake-extra=-DPSX_RELEASE_CHANNEL=public --cmake-extra=-DGEKIDO_DEV=OFF \
        $(for x in ${GKC_PS1_CMAKE_EXTRA:-}; do printf -- '--cmake-extra=%s ' "$x"; done)
    echo "@@RANGE 0.92 1"
    art=linux-x64; [ "$WIN" = 1 ] && art=windows-x64
    rm -rf dist
    run bash psxrecomp/tools/package_game_release.sh --build-dir build-release --artifact "$art" \
        --zip-prefix gekido --exe-name Gekido_Recompiled --display-name "Gekido" \
        --recompiler-build build-recompiler --no-overlay-toolchain --runtime-dir overlay_toolchain \
        --ship-without-overlay-cache-because "built locally by the Gekido Collection setup" --stage-only
    mkdir -p "$COLL/games/ps1"
    run cp -a "dist/stage-game-$art/." "$COLL/games/ps1/"
    # TV frame of the gekido.presentation mod (on by default, off in its Mods menu)
    mkdir -p "$COLL/games/ps1/assets"; [ -f assets/bezel_tv.png ] && cp -f assets/bezel_tv.png "$COLL/games/ps1/assets/"
    # disco gia' scelto: il launcher salta la finestra di primo avvio
    cue_cfg="$PS1_CUE"; [ "$WIN" = 1 ] && cue_cfg="$(cygpath -m "$PS1_CUE")"
    st="$COLL/games/ps1/settings.toml"
    if [ ! -f "$st" ]; then
        printf 'settings_format = 2\n\n[disc]\npath = "%s"\n' "$cue_cfg" > "$st"
    elif ! grep -q '^\[disc\]' "$st"; then
        printf '\n[disc]\npath = "%s"\n' "$cue_cfg" >> "$st"
    fi
    cd "$DEST"
else
    echo "PS1 non selezionato"
fi

# ---------------------------------------------------------------------------
step 5 "Compilo Gekido Advance (GBA)|Building Gekido Advance (GBA)"
if [ -n "$GBA_ROM" ]; then
    cd "$GBA_SRC"
    run git -C gbarecomp checkout -- .
    run git -C gbarecomp apply ../patches/gbarecomp-gekido.patch
    extra=()
    if [ "$WIN" = 1 ]; then
        M="$(cygpath -m /mingw64)"
        extra=(-DCMAKE_C_COMPILER="$M/bin/cc.exe" -DCMAKE_CXX_COMPILER="$M/bin/c++.exe"
               -DCMAKE_MAKE_PROGRAM="$M/bin/ninja.exe"
               -DSDL2_INCLUDE_DIR="$M/include/SDL2" -DSDL2_LIBRARY="$M/lib/libSDL2.dll.a"
               -DPython3_EXECUTABLE="$(cygpath -m "$(command -v python3)")")
        rom_cfg="$(cygpath -m "$GBA_ROM")"
    else
        rom_cfg="$GBA_ROM"
    fi
    echo "@@RANGE 0 0.1"
    run cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DGBARECOMP_BUILD_ORACLE=OFF -DGBARECOMP_BUILD_PROFILE=quick \
        -DGBARECOMP_EXECUTION_PROFILE=hle -DGBARECOMP_BIOS_IMPLEMENTATION=HLE \
        -DGBARECOMP_DMA_RAM_IMPLEMENTATION=HLE -DGBARECOMP_SCANLINE_IMPLEMENTATION=HLE \
        -DGBARECOMP_HD_SAMPLER_IMPLEMENTATION=HLE -DGBARECOMP_MEMORY_IMPLEMENTATION=HLE \
        -DGBARECOMP_PRESENTATION_IMPLEMENTATION=HLE \
        -DGBARECOMP_ROM="$rom_cfg" -DGBA_GAME_VARIANT=eur -DGBARECOMP_BUILD_JOBS="$JOBS" \
        -DRECOMP_UI_ENABLE_MODS=ON "${extra[@]}"
    echo "@@RANGE 0.1 1"
    run cmake --build build --target GekidoAdvanceRecomp --parallel "$JOBS"
    G="$COLL/games/gba"; mkdir -p "$G/bios" "$G/roms"
    for f in build/GekidoAdvanceRecomp build/GekidoAdvanceRecomp.exe build/*.dll build/game.toml; do
        [ -f "$f" ] && run cp -f "$f" "$G/"
    done
    for d in assets mods overlay_toolchain; do
        [ -d "build/$d" ] && { mkdir -p "$G/$d"; run cp -a "build/$d/." "$G/$d/"; }
    done
    # header mark of the launcher: our icon instead of the shared recomp-ui dots
    [ -f assets/brand_game.tga ] && { mkdir -p "$G/assets/img"; cp -f assets/brand_game.tga "$G/assets/img/brand_game.tga"; }
    # console frame around the screen (GEKIDO_NO_BEZEL=1 turns it off)
    for f in assets/bezel_gba.png assets/bezel_gba.txt; do [ -f "$f" ] && cp -f "$f" "$G/assets/"; done
    if [ "$WIN" = 1 ]; then
        # sdl2-compat: SDL2.dll carica SDL3.dll, che a sua volta vuole altre DLL di MSYS2
        copy_deps() { local f="$1" dll
            for dll in $(objdump -p "$f" | sed -n 's/^\s*DLL Name: //p' | tr -d '\r'); do
                if [ -f "/mingw64/bin/$dll" ] && [ ! -f "$G/$dll" ]; then cp -f "/mingw64/bin/$dll" "$G/"; copy_deps "/mingw64/bin/$dll"; fi
            done; }
        cp -f /mingw64/bin/SDL3.dll "$G/" 2>/dev/null || true
        for f in "$G"/GekidoAdvanceRecomp.exe "$G"/SDL2.dll "$G"/SDL3.dll; do [ -f "$f" ] && copy_deps "$f"; done
    fi
    run cp -f "$GBA_BIOS" "$G/bios/gba_bios.bin"
    run cp -f "$GBA_ROM" "$G/roms/gekido_advance_eur.gba"
    cd "$DEST"
else
    echo "GBA non selezionato"
fi

# ---------------------------------------------------------------------------
step 6 "Copertine|Covers"
A_PS1="$DEST/artwork/SLES-01241"; A_GBA="$DEST/artwork/AGEP"
mkdir -p "$A_PS1" "$A_GBA"
# On Windows the MinGW curl looks for its CA bundle through a Windows path and
# fails when the install folder has a space; the MSYS curl (/usr/bin) does not.
CURL=curl; [ "$WIN" = 1 ] && [ -x /usr/bin/curl ] && CURL=/usr/bin/curl
get() { # url file
    [ -s "$2" ] && return 0
    "$CURL" -L --fail --silent --show-error --retry 2 -o "$2.part" "$1" && mv -f "$2.part" "$2" || { rm -f "$2.part"; echo "copertina non scaricata: $1"; }
}
if [ "${GKC_COVERS:-0}" = 1 ]; then
    get "https://raw.githubusercontent.com/libretro-thumbnails/Sony_-_PlayStation/master/Named_Boxarts/Gekido%20-%20Urban%20Fighters%20(Europe)%20(En,Fr,De,Es,It).png" "$A_PS1/front_libretro.png"
    # (the xlenore 3D case was the American one: not in a PAL collection)
    rm -f "$A_PS1/disc_case_3d.png"
    get "https://raw.githubusercontent.com/libretro-thumbnails/Sony_-_PlayStation/master/Named_Titles/Gekido%20-%20Urban%20Fighters%20(Europe)%20(En,Fr,De,Es,It).png" "$A_PS1/title_libretro.png"
    get "https://raw.githubusercontent.com/libretro-thumbnails/Sony_-_PlayStation/master/Named_Snaps/Gekido%20-%20Urban%20Fighters%20(Europe)%20(En,Fr,De,Es,It).png" "$A_PS1/snap_libretro.png"
    get "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy_Advance/master/Named_Boxarts/Gekido%20Advance%20-%20Kintaro's%20Revenge%20(Europe)%20(En,Fr,De,Es,It).png" "$A_GBA/front_libretro.png"
    get "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy_Advance/master/Named_Titles/Gekido%20Advance%20-%20Kintaro's%20Revenge%20(Europe)%20(En,Fr,De,Es,It).png" "$A_GBA/title_libretro.png"
    get "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy_Advance/master/Named_Snaps/Gekido%20Advance%20-%20Kintaro's%20Revenge%20(Europe)%20(En,Fr,De,Es,It).png" "$A_GBA/snap_libretro.png"
fi
if [ -n "${GKC_COVERS_DIR:-}" ] && [ -d "$GKC_COVERS_DIR" ]; then
    # sottocartelle ps1/ e gba/, oppure nomi con "gba"/"advance" per il GBA
    find "$GKC_COVERS_DIR" -maxdepth 2 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' \) | while IFS= read -r f; do
        low="$(echo "$f" | tr 'A-Z' 'a-z')"
        case "$low" in *gba*|*advance*) cp -f "$f" "$A_GBA/" ;; *) cp -f "$f" "$A_PS1/" ;; esac
    done
fi
# i launcher dei giochi leggono <exe>/artwork: collegamento alla cartella unica
link_art() { # cartella_gioco: games/<x>/artwork -> DEST/artwork (junction on Windows)
    [ -d "$1" ] || return 0
    local a="$1/artwork"
    [ -L "$a" ] && return 0
    if [ -d "$a" ]; then  # a plain folder (older setup): keep its pictures, then link
        cp -rn "$a/." "$DEST/artwork/" 2>/dev/null || true
        rm -rf "$a"
    fi
    if [ "$WIN" = 1 ]; then
        # cmd's mklink cannot be quoted reliably from MSYS when paths have spaces
        local p t; p="$(cygpath -w "$a")"; t="$(cygpath -w "$DEST/artwork")"
        p="${p//\'/\'\'}"; t="${t//\'/\'\'}"
        powershell.exe -NoProfile -NonInteractive -Command "New-Item -ItemType Junction -Path '$p' -Target '$t' | Out-Null" \
            || { echo "collegamento artwork non riuscito, copio: $a"; cp -r "$DEST/artwork" "$a"; }
    else
        ln -s ../../../artwork "$a"   # relative: survives a renamed installation
    fi
}
link_art "$COLL/games/ps1"; link_art "$COLL/games/gba"

# ---------------------------------------------------------------------------
step 7 "Ultimi ritocchi|Finishing"
if [ "${GKC_CLEAN:-0}" = 1 ]; then
    echo "elimino i file intermedi"
    rm -rf "$PS1_SRC/build-release" "$PS1_SRC/build-recompiler" "$PS1_SRC/dist" "$GBA_SRC/build"
fi
date > "$BUILD/installed.ok"
echo "@@STEP $N $N Fatto|Done"
echo "Installazione completata: $COLL"
exit 0

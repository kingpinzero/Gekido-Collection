#include "game_entry.h"

#include <SDL.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace {

// Cover art: the player's own image in <exe dir>/artwork/AGEP/ (the cartridge
// code), preferring a file named *front*. Same folder layout the PS1 game
// uses (artwork/<serial>/). Nothing there keeps the launcher's default art.
std::string g_cover;

std::string utf8(const std::filesystem::path& p) {
    const auto u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

std::string find_cover() {
    namespace fs = std::filesystem;
    std::string base;
    if (char* b = SDL_GetBasePath()) { base = b; SDL_free(b); }
    const fs::path dir = fs::u8path(base) / "artwork" / "AGEP";
    std::error_code ec;
    std::string best;
    int best_rank = 9;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::string name = utf8(it->path().filename());
        std::string low = name;
        for (char& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const std::string ext = utf8(it->path().extension());
        std::string lext = ext;
        for (char& c : lext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (lext != ".png" && lext != ".jpg" && lext != ".jpeg" && lext != ".tga") continue;
        const int rank = low.find("front") != std::string::npos ? 0 : 1;
        if (rank < best_rank || (rank == best_rank && name < best)) { best = name; best_rank = rank; }
    }
    return best.empty() ? std::string() : "artwork/AGEP/" + best;
}

void configure(gbarecomp::RunOptions& opts, bool) {
    opts.launcher_game_version = GBARECOMP_GAME_VERSION;
    opts.builtin_game_name = "Gekido Advance: Kintaro's Revenge (Europe)";
    opts.builtin_rom_sha1 = "ba690c0857ac235a3e3a8342e2aec41c6e48ed94";
    opts.mod_game_id = "gekido-advance-eur";
    opts.launcher_region = "Europe";
    opts.launcher_game_config = "game.toml";
    opts.launcher_expose_widescreen = false;
    opts.launcher_expose_adaptive_view = false;
    g_cover = find_cover();
    if (!g_cover.empty()) opts.launcher_boxart = g_cover.c_str();
}

int prepare_arguments(std::vector<std::string>&, gbarecomp::RunOptions&, bool) {
    return -1;
}

}  // namespace

namespace gbarecomp {
GameEntry game_entry() { return {configure, prepare_arguments}; }
}

/* launcher.c - Gekido Collection launcher.
 * One window for both games, in the 激怒 style of the setup. GIOCA starts a
 * game straight away (--no-launcher), Impostazioni opens the game's own
 * launcher (--launcher), Ospita / Unisciti open the PS1 netplay screen.
 * The launcher lives in Collection/, the games in Collection/games/<x>/.
 * It holds no game content: covers come from Collection/games/<x>/artwork. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third/stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "../third/stb_image.h"
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#define SEP "\\"
#define EXE ".exe"
#else
#include <unistd.h>
#include <dirent.h>
#include <sys/wait.h>
#define SEP "/"
#define EXE ""
#endif

extern const unsigned char art_logo[], art_icon[], font_title[], font_body[], font_semi[];
extern const unsigned int art_logo_size, art_icon_size;

static SDL_Window *win; static SDL_Renderer *ren;
static const int W = 1280, H = 720;
#define VERSION "1.0.2"

/* ---------------------------------------------------------------- lingua */
static int ui_lang; /* 0 italiano, 1 english */
static const char *T[][2] = {
    { "GIOCA", "PLAY" },
    { "Impostazioni", "Settings" },
    { "Ospita partita", "Host a match" },
    { "Unisciti", "Join" },
    { "Solo giocatore", "Single player" },
    { "Galleria", "Gallery" },
    { "Jukebox", "Jukebox" },
    { "Storia", "History" },
    { "Aggiorna / ripara", "Update / repair" },
    { "Esci", "Quit" },
    { "Italiano", "English" },
    { "Disco pronto", "Disc ready" },
    { "ROM e BIOS pronti", "ROM and BIOS ready" },
    { "Disco non trovato: sceglilo in Impostazioni", "Disc not found: pick it in Settings" },
    { "ROM o BIOS mancanti: rilancia il setup", "ROM or BIOS missing: run the setup again" },
    { "Non installato", "Not installed" },
    { "Aggiungilo con Aggiorna / ripara.", "Add it with Update / repair." },
    { "Gioco in corso...", "Game running..." },
    { "Chiudi il gioco per tornare qui.", "Close the game to come back here." },
    { "Gioco online (sperimentale)", "Online play (experimental)" },
    { "Continua", "Continue" },
    { "Annulla", "Cancel" },
    { "Frecce: scegli   Invio / A: conferma   Y: impostazioni   Esc / B: esci", "Arrows: choose   Enter / A: confirm   Y: settings   Esc / B: quit" },
    { "Uscire dalla Gekido Collection?", "Quit the Gekido Collection?" },
    { "Si'", "Yes" },
    { "No", "No" },
    { "Presto: arriva con gli extra del setup.", "Soon: comes with the setup's extras." },
    { "Non trovo il setup: avvialo dalla cartella in cui l'hai scaricato.", "Setup not found: start it from the folder you downloaded it to." },
    { "Non riesco ad avviare il gioco.", "Cannot start the game." },
};
static const char *tr(const char *s)
{
    for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(T[i][0], s)) return T[i][ui_lang];
    const char *bar = strchr(s, '|');
    if (bar) { static char b[6][900]; static int k; k = (k + 1) % 6;
        if (ui_lang) snprintf(b[k], sizeof b[k], "%s", bar + 1); else snprintf(b[k], sizeof b[k], "%.*s", (int)(bar - s), s);
        return b[k]; }
    return s;
}
static int lang_default(void)
{
#ifdef _WIN32
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ITALIAN ? 0 : 1;
#else
    const char *l = getenv("LANG"); return l && !strncmp(l, "it", 2) ? 0 : 1;
#endif
}

#include "../common/ui.h"
static void stop_music(void);

/* ---------------------------------------------------------------- file */
static FILE *ufopen(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t wp[1400], wm[8]; MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 1400); MultiByteToWideChar(CP_UTF8, 0, mode, -1, wm, 8);
    return _wfopen(wp, wm);
#else
    return fopen(path, mode);
#endif
}
static int file_exists(const char *p) { FILE *f = ufopen(p, "rb"); if (f) fclose(f); return f != NULL; }
static char *slurp(const char *p, size_t *n)
{
    FILE *f = ufopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz < 0 || sz > 64 << 20) { fclose(f); return NULL; }
    char *b = malloc((size_t)sz + 1); if (!b) { fclose(f); return NULL; }
    size_t r = fread(b, 1, (size_t)sz, f); fclose(f); b[r] = 0; if (n) *n = r; return b;
}
static int ends_with(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a >= b && !SDL_strcasecmp(s + a - b, e); }
static int contains_ci(const char *s, const char *k)
{
    size_t n = strlen(k); for (; *s; s++) if (!SDL_strncasecmp(s, k, n)) return 1; return 0;
}
/* names of the files in a folder (UTF-8), up to max */
static int list_dir(const char *dir, char names[][260], int max)
{
    int n = 0;
#ifdef _WIN32
    wchar_t w[1400]; char pat[1400]; snprintf(pat, sizeof pat, "%s" SEP "*", dir); MultiByteToWideChar(CP_UTF8, 0, pat, -1, w, 1400);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(w, &fd); if (h == INVALID_HANDLE_VALUE) return 0;
    do { if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue; WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, names[n], 260, NULL, NULL); n++; } while (n < max && FindNextFileW(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(dir); if (!d) return 0; struct dirent *e;
    while (n < max && (e = readdir(d))) { if (e->d_name[0] == '.') continue; snprintf(names[n], 260, "%s", e->d_name); n++; }
    closedir(d);
#endif
    return n;
}

/* ---------------------------------------------------------------- impostazioni della collection */
static char base[1200], ini_path[1300];
static long long last_played[2];
static int fullscreen;
static char ini_root[1200];   /* where the collection was the last time it started */
static char install_root[1200];
static void save_ini(void)
{
    FILE *f = ufopen(ini_path, "w"); if (!f) return;
    fprintf(f, "lang=%s\nfullscreen=%d\nlast_ps1=%lld\nlast_gba=%lld\nroot=%s\n", ui_lang ? "en" : "it", fullscreen, last_played[0], last_played[1], ini_root);
    fclose(f);
}
static void load_ini(void)
{
    ui_lang = lang_default();
    char *b = slurp(ini_path, NULL); if (!b) return;
    for (char *l = strtok(b, "\r\n"); l; l = strtok(NULL, "\r\n")) {
        if (!strncmp(l, "lang=", 5)) ui_lang = strcmp(l + 5, "en") == 0;
        else if (!strncmp(l, "fullscreen=", 11)) fullscreen = atoi(l + 11);
        else if (!strncmp(l, "last_ps1=", 9)) last_played[0] = atoll(l + 9);
        else if (!strncmp(l, "last_gba=", 9)) last_played[1] = atoll(l + 9);
        else if (!strncmp(l, "root=", 5)) snprintf(ini_root, sizeof ini_root, "%s", l + 5);
    }
    free(b);
}

/* ---------------------------------------------------------------- giochi */
typedef struct {
    const char *dir, *exe, *art, *name, *sub, *platform, *players;
    int online;
    char dir_full[1300], exe_full[1400];
    int installed, ready, mods, frame, has_frame;
    const char *ready_msg;
    SDL_Texture *cover; int cw, ch;
} game_t;
static game_t games[2] = {
    { "games" SEP "ps1", "Gekido_Recompiled" EXE, "SLES-01241", "Gekido", "Urban Fighters", "PLAYSTATION", "1-4 giocatori|1-4 players", 1 },
    { "games" SEP "gba", "GekidoAdvanceRecomp" EXE, "AGEP", "Gekido Advance", "Kintaro's Revenge", "GAME BOY ADVANCE", "1 giocatore|1 player", 0 },
};

static SDL_Texture *load_texture(const char *path, int *w, int *h)
{
    size_t n; char *data = slurp(path, &n); if (!data) return NULL;
    int c; unsigned char *px = stbi_load_from_memory((unsigned char *)data, (int)n, w, h, &c, 4); free(data);
    if (!px) return NULL;
    SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, *w, *h);
    if (t) { SDL_UpdateTexture(t, NULL, px, *w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeBest); }
    stbi_image_free(px); return t;
}
/* the cover: a picture whose name has "front", else the first picture */
static void load_cover(game_t *g)
{
    char dir[1500]; snprintf(dir, sizeof dir, "%s" SEP "artwork" SEP "%s", g->dir_full, g->art);
    static char names[64][260]; int n = list_dir(dir, names, 64), best = -1;
    for (int pass = 0; pass < 2 && best < 0; pass++)
        for (int i = 0; i < n; i++) {
            if (!(ends_with(names[i], ".png") || ends_with(names[i], ".jpg") || ends_with(names[i], ".jpeg"))) continue;
            if (pass == 0 && !contains_ci(names[i], "front")) continue;
            if (best < 0 || strcmp(names[i], names[best]) < 0) best = i;
        }
    if (g->cover) { SDL_DestroyTexture(g->cover); g->cover = NULL; }
    if (best >= 0) { char p[1800]; snprintf(p, sizeof p, "%s" SEP "%s", dir, names[best]); g->cover = load_texture(p, &g->cw, &g->ch); }
}
/* mods turned on: features with enabled = true in mods/state.toml */
static int count_mods(const game_t *g)
{
    char p[1500]; snprintf(p, sizeof p, "%s" SEP "mods" SEP "state.toml", g->dir_full);
    char *b = slurp(p, NULL); if (!b) return 0;
    int n = 0; for (char *s = b; (s = strstr(s, "enabled")); s += 7) { char *v = s + 7; while (*v == ' ' || *v == '=') v++; if (!strncmp(v, "true", 4)) n++; }
    free(b); return n;
}
/* ---- the frame switch ----
 * PS1: feature tv-frame of the gekido.presentation mod in mods/state.toml
 * (no entry = its default, on). GBA: assets/bezel_gba.off turns it off. */
static int write_file(const char *p, const char *data)
{
    FILE *f = ufopen(p, "wb"); if (!f) return 0;
    size_t n = strlen(data); int ok = fwrite(data, 1, n, f) == n; if (fclose(f)) ok = 0; return ok;
}
static char *find_tv_feature(char *b)   /* the [[feature]] block of gekido.presentation / tv-frame */
{
    for (char *f = strstr(b, "[[feature]]"); f; f = strstr(f + 11, "[[feature]]")) {
        char *end = strstr(f + 11, "[["); size_t len = end ? (size_t)(end - f) : strlen(f);
        char blk[600]; snprintf(blk, sizeof blk, "%.*s", (int)(len < 599 ? len : 599), f);
        if (strstr(blk, "\"gekido.presentation\"") && strstr(blk, "\"tv-frame\"")) return f;
    }
    return NULL;
}
static int read_frame(game_t *g)
{
    char p[1500];
    if (g->online) {   /* the PS1 */
        snprintf(p, sizeof p, "%s" SEP "assets" SEP "bezel_tv.png", g->dir_full); g->has_frame = file_exists(p);
        snprintf(p, sizeof p, "%s" SEP "mods" SEP "state.toml", g->dir_full);
        char *b = slurp(p, NULL); if (!b) return 1;
        char *f = find_tv_feature(b); int on = 1;
        if (f) { char *e = strstr(f, "enabled"), *end = strstr(f + 11, "[["); if (e && (!end || e < end)) { e += 7; while (*e == ' ' || *e == '=') e++; on = !strncmp(e, "true", 4); } }
        free(b); return on;
    }
    snprintf(p, sizeof p, "%s" SEP "assets" SEP "bezel_gba.txt", g->dir_full); g->has_frame = file_exists(p);
    snprintf(p, sizeof p, "%s" SEP "assets" SEP "bezel_gba.off", g->dir_full);
    return !file_exists(p);
}
static void set_frame(game_t *g, int on)
{
    char p[1500];
    if (!g->online) {
        snprintf(p, sizeof p, "%s" SEP "assets" SEP "bezel_gba.off", g->dir_full);
        if (on) remove(p); else write_file(p, "Gekido Collection: console frame off\n");
        g->frame = read_frame(g); return;
    }
    snprintf(p, sizeof p, "%s" SEP "mods" SEP "state.toml", g->dir_full);
    char *b = slurp(p, NULL); if (!b) { b = malloc(32); snprintf(b, 32, "format_version = 2\n"); }
    size_t n = strlen(b) + 400; char *o = malloc(n);
    char *f = find_tv_feature(b);
    if (f) {   /* rewrite its enabled line */
        char *e = strstr(f, "enabled"); char *end = strstr(f + 11, "[[");
        if (e && (!end || e < end)) { char *eol = strchr(e, '\n'); if (!eol) eol = e + strlen(e);
            snprintf(o, n, "%.*senabled = %s%s", (int)(e - b), b, on ? "true" : "false", eol); }
        else snprintf(o, n, "%s", b);
    } else {
        int has_pkg = strstr(b, "id = \"gekido.presentation\"") != NULL;
        snprintf(o, n, "%s%s%s\n[[feature]]\npackage_id = \"gekido.presentation\"\nid = \"tv-frame\"\nenabled = %s\n", b,
                 b[0] && b[strlen(b) - 1] != '\n' ? "\n" : "", has_pkg ? "" : "\n[[package]]\nid = \"gekido.presentation\"\n", on ? "true" : "false");
    }
    write_file(p, o); free(o); free(b);
    g->frame = read_frame(g);
}

/* ---- a renamed or moved installation ----
 * The games keep absolute paths (PS1 settings.toml [disc] path, GBA rom.cfg)
 * and Windows junctions hold absolute targets. The launcher knows where the
 * collection is now: it puts the new folder in place of the old one and makes
 * the artwork links again. */
static void fwd(char *p) { for (; *p; p++) if (*p == '\\') *p = '/'; }
static int same_path(const char *a, const char *b)
{
    char x[1200], y[1200]; snprintf(x, sizeof x, "%s", a); snprintf(y, sizeof y, "%s", b); fwd(x); fwd(y);
    size_t lx = strlen(x), ly = strlen(y); while (lx && x[lx - 1] == '/') x[--lx] = 0; while (ly && y[ly - 1] == '/') y[--ly] = 0;
#ifdef _WIN32
    return !SDL_strcasecmp(x, y);
#else
    return !strcmp(x, y);
#endif
}
static char *replace_all(const char *src, const char *from, const char *to, int *n)
{
    size_t lf = strlen(from), lt = strlen(to); if (!lf) return NULL;
    size_t cap = strlen(src) + 1; for (const char *q = src; (q = SDL_strcasestr(q, from)); q += lf) cap += lt;
    char *o = malloc(cap), *w = o; const char *r = src;
    for (const char *q; (q = SDL_strcasestr(r, from)); r = q + lf) { memcpy(w, r, (size_t)(q - r)); w += q - r; memcpy(w, to, lt); w += lt; (*n)++; }
    strcpy(w, r); return o;
}
static void rewrite_paths(const char *file, const char *old_root, const char *new_root)
{
    char *b = slurp(file, NULL); if (!b) return;
    char of[1200], nf[1200], ob[1200], nb[1200];
    snprintf(of, sizeof of, "%s", old_root); fwd(of); snprintf(nf, sizeof nf, "%s", new_root); fwd(nf);
    snprintf(ob, sizeof ob, "%s", of); snprintf(nb, sizeof nb, "%s", nf);
    for (char *c = ob; *c; c++) if (*c == '/') *c = '\\';
    for (char *c = nb; *c; c++) if (*c == '/') *c = '\\';
    int n = 0; char *t1 = replace_all(b, of, nf, &n); char *t2 = t1 ? replace_all(t1, ob, nb, &n) : NULL;
    if (n && t2) { FILE *f = ufopen(file, "wb"); if (f) { fwrite(t2, 1, strlen(t2), f); fclose(f); } }
    free(t1); free(t2); free(b);
}
static int derive_old_root(char *out, size_t n)   /* first start after an update: from the games' own files */
{
    static const char *probe[2][2] = { { "games" SEP "ps1" SEP "settings.toml", "/dumps/ps1/" }, { "games" SEP "gba" SEP "rom.cfg", "/Collection/games/gba/" } };
    for (int i = 0; i < 2; i++) {
        char p[1400]; snprintf(p, sizeof p, "%s%s", base, probe[i][0]);
        char *b = slurp(p, NULL); if (!b) continue;
        fwd(b); char *k = SDL_strcasestr(b, probe[i][1]);
        if (k) { char *st = k; while (st > b && st[-1] != '"' && st[-1] != '\n' && st[-1] != '=') st--; while (*st == ' ') st++;
                 snprintf(out, n, "%.*s", (int)(k - st), st); free(b); return out[0] != 0; }
        free(b);
    }
    return 0;
}
static int dir_readable(const char *d)
{
#ifdef _WIN32
    wchar_t w[1400]; char pat[1400]; snprintf(pat, sizeof pat, "%s" SEP "*", d); MultiByteToWideChar(CP_UTF8, 0, pat, -1, w, 1400);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(w, &fd); if (h == INVALID_HANDLE_VALUE) return 0; FindClose(h); return 1;
#else
    struct stat st; return stat(d, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}
static void relink_artwork(const char *game_dir)
{
    char link[1400], target[1400]; snprintf(link, sizeof link, "%s%s" SEP "artwork", base, game_dir); snprintf(target, sizeof target, "%s" SEP "artwork", install_root);
    if (dir_readable(link) || !dir_readable(target)) return;
#ifdef _WIN32
    wchar_t wl[1400]; MultiByteToWideChar(CP_UTF8, 0, link, -1, wl, 1400);
    RemoveDirectoryW(wl);   /* a junction: removes the link only */
    char cmd[3000]; snprintf(cmd, sizeof cmd, "cmd.exe /c mklink /J \"%s\" \"%s\"", link, target);
    wchar_t wc[3000]; MultiByteToWideChar(CP_UTF8, 0, cmd, -1, wc, 3000);
    STARTUPINFOW si; PROCESS_INFORMATION pi; memset(&si, 0, sizeof si); si.cb = sizeof si;
    if (CreateProcessW(NULL, wc, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) { WaitForSingleObject(pi.hProcess, 5000); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
#else
    unlink(link); if (symlink("../../../artwork", link)) {}
#endif
}
static void repair_install(void)
{
    char old[1200] = "";
    if (ini_root[0]) snprintf(old, sizeof old, "%s", ini_root); else derive_old_root(old, sizeof old);
    if (old[0] && !same_path(old, install_root)) {
        static const char *files[] = { "games" SEP "ps1" SEP "settings.toml", "games" SEP "ps1" SEP "disc.cfg", "games" SEP "ps1" SEP "bios.cfg",
                                       "games" SEP "gba" SEP "rom.cfg", "games" SEP "gba" SEP "bios.cfg", "games" SEP "gba" SEP "config.ini" };
        for (size_t i = 0; i < sizeof files / sizeof *files; i++) { char p[1400]; snprintf(p, sizeof p, "%s%s", base, files[i]); rewrite_paths(p, old, install_root); }
    }
    relink_artwork("games" SEP "ps1"); relink_artwork("games" SEP "gba");
    if (!same_path(ini_root, install_root)) { snprintf(ini_root, sizeof ini_root, "%s", install_root); save_ini(); }
}

static void refresh_game(game_t *g)
{
    snprintf(g->dir_full, sizeof g->dir_full, "%s%s", base, g->dir);
    snprintf(g->exe_full, sizeof g->exe_full, "%s" SEP "%s", g->dir_full, g->exe);
    g->installed = file_exists(g->exe_full);
    g->mods = g->installed ? count_mods(g) : 0;
    g->ready = 0; g->ready_msg = "";
    if (g == &games[0]) {   /* settings.toml [disc] path = "..." */
        char p[1500]; snprintf(p, sizeof p, "%s" SEP "settings.toml", g->dir_full);
        char *b = slurp(p, NULL), disc[1200] = "";
        if (b) { char *d = strstr(b, "[disc]"); char *q = d ? strstr(d, "path") : NULL; q = q ? strchr(q, '"') : NULL;
                 if (q) { char *e = strchr(q + 1, '"'); if (e) snprintf(disc, sizeof disc, "%.*s", (int)(e - q - 1), q + 1); } free(b); }
        g->ready = disc[0] && file_exists(disc);
        g->ready_msg = g->ready ? "Disco pronto" : "Disco non trovato: sceglilo in Impostazioni";
    } else {
        char r[1500], bi[1500];
        snprintf(r, sizeof r, "%s" SEP "roms" SEP "gekido_advance_eur.gba", g->dir_full);
        snprintf(bi, sizeof bi, "%s" SEP "bios" SEP "gba_bios.bin", g->dir_full);
        g->ready = file_exists(r) && file_exists(bi);
        g->ready_msg = g->ready ? "ROM e BIOS pronti" : "ROM o BIOS mancanti: rilancia il setup";
    }
    if (g->installed) { load_cover(g); g->frame = read_frame(g); }
}
static void last_text(long long t, char *o, size_t n)
{
    if (!t) { snprintf(o, n, "Ultima partita: mai|Last played: never"); return; }
    time_t now = time(NULL); struct tm a = *localtime(&now), b = *localtime((time_t *)&t);
    a.tm_hour = a.tm_min = a.tm_sec = 0; b.tm_hour = b.tm_min = b.tm_sec = 0;
    long days = (long)((mktime(&a) - mktime(&b)) / 86400);
    if (days <= 0) snprintf(o, n, "Ultima partita: oggi|Last played: today");
    else if (days == 1) snprintf(o, n, "Ultima partita: ieri|Last played: yesterday");
    else snprintf(o, n, "Ultima partita: %ld giorni fa|Last played: %ld days ago", days, days);
}

/* ---------------------------------------------------------------- avvio dei processi */
static volatile int running;          /* a game (or the setup) is open */
static char run_error[300];
typedef struct { char exe[1400], dir[1300], args[300], env_k[64], env_v[300]; } job_t;
static job_t job;
static int run_thread(void *u)
{
    (void)u; int ok = 0;
#ifdef _WIN32
    wchar_t wcmd[2000], wdir[1300]; char cmd[2000];
    snprintf(cmd, sizeof cmd, "\"%s\" %s", job.exe, job.args);
    MultiByteToWideChar(CP_UTF8, 0, cmd, -1, wcmd, 2000); MultiByteToWideChar(CP_UTF8, 0, job.dir, -1, wdir, 1300);
    if (job.env_k[0]) SetEnvironmentVariableA(job.env_k, job.env_v);
    STARTUPINFOW si; PROCESS_INFORMATION pi; memset(&si, 0, sizeof si); si.cb = sizeof si;
    if (CreateProcessW(NULL, wcmd, NULL, NULL, FALSE, 0, NULL, wdir, &si, &pi)) {
        ok = 1; WaitForSingleObject(pi.hProcess, INFINITE); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
    if (job.env_k[0]) SetEnvironmentVariableA(job.env_k, NULL);
#else
    pid_t pid = fork();
    if (pid == 0) {
        if (chdir(job.dir)) _exit(127);
        if (job.env_k[0]) setenv(job.env_k, job.env_v, 1);
        char *argv[8]; int a = 0; argv[a++] = job.exe; char args[300]; snprintf(args, sizeof args, "%s", job.args);
        for (char *t = strtok(args, " "); t && a < 7; t = strtok(NULL, " ")) argv[a++] = t;
        argv[a] = NULL; execv(job.exe, argv); _exit(127);
    }
    if (pid > 0) { int st; waitpid(pid, &st, 0); ok = !(WIFEXITED(st) && WEXITSTATUS(st) == 127); }
#endif
    if (!ok) snprintf(run_error, sizeof run_error, "%s", "Non riesco ad avviare il gioco.");
    running = 0;
    return 0;
}
static void start_job(const char *exe, const char *dir, const char *args, const char *ek, const char *ev)
{
    if (running) return;
    snprintf(job.exe, sizeof job.exe, "%s", exe); snprintf(job.dir, sizeof job.dir, "%s", dir); snprintf(job.args, sizeof job.args, "%s", args);
    snprintf(job.env_k, sizeof job.env_k, "%s", ek ? ek : ""); snprintf(job.env_v, sizeof job.env_v, "%s", ev ? ev : "");
    run_error[0] = 0; running = 1;
    SDL_DetachThread(SDL_CreateThread(run_thread, "game", NULL));
}
enum { A_PLAY, A_SETTINGS, A_HOST, A_JOIN };
static void game_action(int gi, int a)
{
    game_t *g = &games[gi];
    if (!g->installed) return;
    stop_music();
    if (a == A_PLAY) { last_played[gi] = (long long)time(NULL); save_ini(); start_job(g->exe_full, g->dir_full, "--no-launcher", NULL, NULL); }
    else if (a == A_SETTINGS) start_job(g->exe_full, g->dir_full, "--launcher", NULL, NULL);
    else { last_played[gi] = (long long)time(NULL); save_ini();
           /* the PS1 launcher opens on its netplay screen (LAN or online, then host or join) */
           start_job(g->exe_full, g->dir_full, "--launcher", "LNG_SCRIPT", "view:netplay_mode;wait:2000000000");   /* a script that ends closes the launcher: it waits instead */ }
}
/* the setup copied itself to <install>/Setup; it reopens on this installation */
static int setup_path(char *exe, size_t n, char *dir, size_t dn)
{
    char parent[1200]; snprintf(parent, sizeof parent, "%s", base);
    size_t l = strlen(parent); if (l && (parent[l - 1] == '/' || parent[l - 1] == '\\')) parent[--l] = 0;
    char *c = strrchr(parent, SEP[0]); if (!c) return 0; *c = 0;
    snprintf(dir, dn, "%s" SEP "Setup", parent);
    snprintf(exe, n, "%s" SEP "GekidoCollection-Setup" EXE, dir);
    return file_exists(exe);
}
static void open_setup(void)
{
    char exe[1400], dir[1300];
    if (!setup_path(exe, sizeof exe, dir, sizeof dir)) { snprintf(run_error, sizeof run_error, "%s", "Non trovo il setup: avvialo dalla cartella in cui l'hai scaricato."); return; }
    start_job(exe, dir, "", "GKC_SETUP_DEST", install_root);
}


/* ---------------------------------------------------------------- focus (tastiera e pad) */
typedef struct { int x, y, w, h, id; } item_t;
static item_t items[40]; static int nitems, focus_id = 100, nav_dx, nav_dy, nav_ok, mouse_moved;
static int was_focus_seen;
static int focus_item(int x, int y, int w, int h, int id, int enabled)
{
    if (!enabled) return 0;
    if (nitems < 40) items[nitems++] = (item_t){ x, y, w, h, id };
    if (mouse_moved && hit(x, y, w, h)) focus_id = id;
    if (focus_id == id) { was_focus_seen = 1; frame(x - 4, y - 4, w + 8, h + 8, RED, 2); }
    if (focus_id == id && nav_ok) { nav_ok = 0; return 1; }   /* one confirm, one action */
    return 0;
}
static void navigate(void)
{
    if (!nav_dx && !nav_dy) return;
    item_t *cur = NULL; for (int i = 0; i < nitems; i++) if (items[i].id == focus_id) cur = &items[i];
    if (!cur) { if (nitems) focus_id = items[0].id; return; }
    float cx = cur->x + cur->w / 2.0f, cy = cur->y + cur->h / 2.0f, best = 1e9f; int bid = -1;
    for (int i = 0; i < nitems; i++) {
        item_t *it = &items[i]; if (it == cur) continue;
        float dx = it->x + it->w / 2.0f - cx, dy = it->y + it->h / 2.0f - cy;
        float along = nav_dx ? dx * nav_dx : dy * nav_dy, across = nav_dx ? fabsf(dy) : fabsf(dx);
        if (along <= 1) continue;
        float score = along + across * 2.5f;
        if (score < best) { best = score; bid = it->id; }
    }
    if (bid >= 0) focus_id = bid;
}

#include "extras.c"
static int extra_ready(int i)
{
    if (i == 0) return gallery_ready();
    if (i == 1) return jukebox_ready();
    char p[1400]; snprintf(p, sizeof p, "%sextras" SEP "history" SEP "it.txt", base); return file_exists(p);
}
/* ---------------------------------------------------------------- disegno */
enum { M_NONE, M_ONLINE, M_QUIT, M_INFO };
static int modal, modal_action, modal_game;
static char info_msg[300];

static SDL_Texture *icon_tex;
static void draw_cover(game_t *g, int x, int y, int w, int h)
{
    fill(x, y, w, h, (SDL_Color){ 8, 8, 10, 255 });
    if (!g->cover) {   /* no picture of the player's: our mark, the platform and a hint */
        frame(x, y, w, h, (SDL_Color){ 50, 50, 58, 255 }, 1);
        if (icon_tex) { SDL_SetTextureAlphaMod(icon_tex, 150); SDL_Rect r = { x + (w - 110) / 2, y + 44, 110, 110 }; SDL_RenderCopy(ren, icon_tex, NULL, &r); SDL_SetTextureAlphaMod(icon_tex, 255); }
        font_t *pf = font(font_title, 22), *hf = font(font_body, 14);
        text(pf, x + (w - (int)text_w(pf, g->platform)) / 2, y + 168, g->platform, SILVER);
        text_wrap(hf, x + 18, y + 202, w - 36, "Aggiungi le tue immagini con il setup.|Add your own pictures with the setup.", GREY, 18);
        return;
    }
    float s = fminf((float)w / g->cw, (float)h / g->ch); int dw = (int)(g->cw * s), dh = (int)(g->ch * s);
    SDL_Rect r = { x + (w - dw) / 2, y + (h - dh) / 2, dw, dh }; SDL_RenderCopy(ren, g->cover, NULL, &r);
}
static int small_button(int x, int y, int w, int h, const char *label, int id, int enabled)
{
    int act = focus_item(x, y, w, h, id, enabled);
    ui_hot = focus_id == id;
    return button(x, y, w, h, label, enabled, 0) || act;
}
static void draw_card(int gi, int x, int y)
{
    game_t *g = &games[gi]; const int cw = 540, ch = 432;
    int sel = focus_id / 10 == gi;
    fill(x, y, cw, ch, (SDL_Color){ 12, 12, 15, 235 });
    frame(x, y, cw, ch, sel ? RED : (SDL_Color){ 60, 60, 68, 255 }, sel ? 2 : 1);
    draw_cover(g, x + 20, y + 20, 250, 250);
    font_t *small = font(font_body, 15), *ttl = font(font_title, 38), *semi = font(font_semi, 19), *body = font(font_body, 17);
    int tx = x + 292, tw = cw - 292 - 20;
    char pl[200]; snprintf(pl, sizeof pl, "%s - %s", g->platform, tr(g->players));
    text_fit(small, tx, y + 24, tw, pl, GREY);
    text_fit(ttl, tx, y + 44, tw, g->name, WHITE);
    text_fit(semi, tx, y + 88, tw, g->sub, SILVER);
    if (g->installed) {
        text_wrap(body, tx, y + 130, tw, g->ready_msg, g->ready ? OKC : ERRC, 22);
        char lt[200]; last_text(last_played[gi], lt, sizeof lt); text_fit(body, tx, y + 182, tw, lt, SILVER);
        char md[100]; snprintf(md, sizeof md, "Mod attive: %d|Active mods: %d", g->mods, g->mods); text_fit(body, tx, y + 206, tw, md, SILVER);
        if (g->has_frame) {   /* the frame switch */
            const char *lab = g->online ? "Cornice TV|TV frame" : "Cornice console|Console frame";
            int v = g->frame, cwid = 32 + (int)text_w(font(font_body, 17), lab);
            int act = focus_item(tx - 2, y + 236, cwid + 4, 26, gi * 10 + 5, !running);
            int before = v; checkbox(tx, y + 238, lab, &v, !running);
            if (act) v = !before;
            if (v != g->frame) set_frame(g, v);
        }
    } else {
        text(font(font_title, 26), tx, y + 130, "Non installato", ERRC);
        text_wrap(body, tx, y + 166, tw, "Aggiungilo con Aggiorna / ripara.", SILVER, 22);
    }
    int by = y + ch - 136, en = g->installed && !running;
    int play_act = focus_item(x + 20, by, cw - 40, 56, gi * 10 + 0, en);
    ui_hot = focus_id == gi * 10;   /* the focused GIOCA glows */
    if (button(x + 20, by, cw - 40, 56, "GIOCA", en, 1) || play_act) game_action(gi, A_PLAY);
    int ry = by + 70, rh = 44;
    if (g->online) {
        int bw = (cw - 40 - 20) / 3;
        if (small_button(x + 20, ry, bw, rh, "Impostazioni", gi * 10 + 1, en)) game_action(gi, A_SETTINGS);
        if (small_button(x + 30 + bw, ry, bw, rh, "Ospita partita", gi * 10 + 2, en)) { modal = M_ONLINE; modal_action = A_HOST; modal_game = gi; focus_id = 900; }
        if (small_button(x + 40 + 2 * bw, ry, bw, rh, "Unisciti", gi * 10 + 3, en)) { modal = M_ONLINE; modal_action = A_JOIN; modal_game = gi; focus_id = 900; }
    } else {
        int bw = (cw - 40 - 10) / 2;
        if (small_button(x + 20, ry, bw, rh, "Impostazioni", gi * 10 + 1, en)) game_action(gi, A_SETTINGS);
        button(x + 30 + bw, ry, bw, rh, "Solo giocatore", 0, 0);
    }
}
static int modal_box(const char *title, const char *body_txt, const char *ok, const char *cancel)
{
    fill(0, 0, W, H, (SDL_Color){ 0, 0, 0, 170 });
    int bw = 700, bh = 330, x = (W - bw) / 2, y = (H - bh) / 2;
    fill(x, y, bw, bh, (SDL_Color){ 14, 14, 18, 250 }); frame(x, y, bw, bh, RED, 2);
    text(font(font_title, 32), x + 30, y + 22, title, WHITE);
    fill(x + 30, y + 64, 80, 3, RED);
    text_wrap(font(font_body, 17), x + 30, y + 86, bw - 60, body_txt, SILVER, 23);
    int r = 0, bwid = 180;
    if (cancel) {
        if (focus_item(x + bw - 30 - bwid * 2 - 14, y + bh - 70, bwid, 46, 901, 1) | button(x + bw - 30 - bwid * 2 - 14, y + bh - 70, bwid, 46, cancel, 1, 0)) r = -1;
    }
    if (focus_item(x + bw - 30 - bwid, y + bh - 70, bwid, 46, 900, 1) | button(x + bw - 30 - bwid, y + bh - 70, bwid, 46, ok, 1, 0)) r = 1;
    return r;
}
static int draw(void)
{
    int quit = 0; nitems = 0; was_focus_seen = 0;
    /* the extras read the arrows themselves; Esc / B goes back */
    if (view != V_MAIN && !modal) { draw_extra(); if (view == V_MAIN) focus_id = 200; return 0; }
    SDL_RenderCopy(ren, bg, NULL, NULL);
    frame(10, 10, W - 20, H - 20, RED_D, 2);
    if (logo_tex) { int lh = 150, lw = logo_w * lh / logo_h; SDL_Rect r = { (W - lw) / 2, 16, lw, lh }; SDL_RenderCopy(ren, logo_tex, NULL, &r); }
    int m = modal != M_NONE;
    if (!m) { if (focus_item(W - 170, 28, 120, 34, 300, !running) | button(W - 170, 28, 120, 34, "Italiano", !running, 0)) { ui_lang = !ui_lang; save_ini(); } }
    else button(W - 170, 28, 120, 34, "Italiano", 0, 0);

    int saved_ok = nav_ok; if (m) nav_ok = 0;   /* the cards do not react under a dialog */
    int sm = mouse_moved; if (m) mouse_moved = 0; int sc = clicked; if (m) clicked = 0;
    draw_card(0, 70, 178); draw_card(1, 670, 178);

    /* bottom bar */
    fill(40, 640, W - 80, 1, (SDL_Color){ 80, 24, 28, 255 });
    font_t *semi = font(font_semi, 18); int x = 40, by = 656;
    const char *ex[3] = { "Galleria", "Jukebox", "Storia" }; static const int exv[3] = { V_GALLERY, V_JUKEBOX, V_HISTORY };
    for (int i = 0; i < 3; i++) {
        int w = (int)text_w(semi, ex[i]) + 44, en = extra_ready(i) && !running;
        if (small_button(x, by, w, 38, ex[i], 200 + i, en)) { view = exv[i]; focus_id = 799; pic_full = 0; }
        x += w + 12;
    }
    { int w = (int)text_w(semi, "Aggiorna / ripara") + 44; if (small_button(x, by, w, 38, "Aggiorna / ripara", 203, !running)) open_setup(); x += w + 12; }
    { int w = (int)text_w(semi, "Esci") + 44; if (small_button(x, by, w, 38, "Esci", 204, !running)) quit = 1; }
    font_t *small = font(font_body, 14);
    text_fit(small, W - 40 - 470, by + 10, 470, "Frecce: scegli   Invio / A: conferma   Y: impostazioni   Esc / B: esci", GREY);
    text(small, W - 70, H - 30, "v" VERSION, (SDL_Color){ 80, 80, 88, 255 });
    if (m) nav_ok = saved_ok; mouse_moved = sm; clicked = sc;

    if (run_error[0] && !m) { modal = M_INFO; snprintf(info_msg, sizeof info_msg, "%s", run_error); run_error[0] = 0; focus_id = 900; }
    if (modal == M_ONLINE) {
        int r = modal_box("Gioco online (sperimentale)",
            "Il netplay di Gekido e' sperimentale. Ognuno gioca con la propria copia originale del gioco, installata con la stessa versione della Gekido Collection. "
            "Contano molto la connessione e la distanza tra i giocatori. Si apre la schermata netplay del gioco: scegli Online o LAN, poi crea la stanza (Ospita) o sceglila dall'elenco (Unisciti).|"
            "Gekido netplay is experimental. Everyone plays with their own original copy of the game, installed with the same version of the Gekido Collection. "
            "Connection quality and distance between players matter a lot. The game's netplay screen opens: pick Online or LAN, then create a room (Host) or pick one from the list (Join).",
            "Continua", "Annulla");
        if (r == 1) { modal = M_NONE; focus_id = modal_game * 10; game_action(modal_game, modal_action); }
        else if (r == -1) { modal = M_NONE; focus_id = modal_game * 10 + (modal_action == A_HOST ? 2 : 3); }
    } else if (modal == M_QUIT) {
        int r = modal_box("Uscire dalla Gekido Collection?", "", "Si'", "No");
        if (r == 1) quit = 1; else if (r == -1) { modal = M_NONE; focus_id = 0; }
    } else if (modal == M_INFO) {
        if (modal_box("Gekido Collection", info_msg, "Chiudi|Close", NULL) == 1) { modal = M_NONE; focus_id = 0; }
    }
    if (running && !m) {
        fill(0, 0, W, H, (SDL_Color){ 0, 0, 0, 150 });
        font_t *t = font(font_title, 36); text(t, (W - text_w(t, "Gioco in corso...")) / 2, H / 2 - 40, "Gioco in corso...", WHITE);
        font_t *b = font(font_body, 18); text(b, (W - text_w(b, "Chiudi il gioco per tornare qui.")) / 2, H / 2 + 6, "Chiudi il gioco per tornare qui.", SILVER);
    }
    navigate();
    if (!was_focus_seen && nitems) focus_id = items[0].id;
    return quit;
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_AUDIO) < 0) return 1;
    { char *bp = SDL_GetBasePath(); snprintf(base, sizeof base, "%s", bp ? bp : "." SEP); if (bp) SDL_free(bp); }
    if (getenv("GKC_COLLECTION")) snprintf(base, sizeof base, "%s" SEP, getenv("GKC_COLLECTION"));
    snprintf(ini_path, sizeof ini_path, "%scollection.ini", base);
    { snprintf(install_root, sizeof install_root, "%s", base); size_t l = strlen(install_root);
      if (l && (install_root[l - 1] == '/' || install_root[l - 1] == '\\')) install_root[--l] = 0;
      char *c = strrchr(install_root, SEP[0]); if (c) *c = 0; }
    load_ini();
    win = SDL_CreateWindow("Gekido Collection", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_RenderSetLogicalSize(ren, W, H);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    make_background(W, H);
    { int w, h, n; unsigned char *px = stbi_load_from_memory(art_logo, (int)art_logo_size, &w, &h, &n, 4);
      if (px) { logo_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h); SDL_UpdateTexture(logo_tex, NULL, px, w * 4);
                SDL_SetTextureBlendMode(logo_tex, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(logo_tex, SDL_ScaleModeBest); logo_w = w; logo_h = h; stbi_image_free(px); }
      px = stbi_load_from_memory(art_icon, (int)art_icon_size, &w, &h, &n, 4);
      if (px) { SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(px, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32); if (sf) { SDL_SetWindowIcon(win, sf); SDL_FreeSurface(sf); }
                icon_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
                if (icon_tex) { SDL_UpdateTexture(icon_tex, NULL, px, w * 4); SDL_SetTextureBlendMode(icon_tex, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(icon_tex, SDL_ScaleModeBest); }
                stbi_image_free(px); } }
    repair_install();
    for (int i = 0; i < 2; i++) refresh_game(&games[i]);
    focus_id = games[0].installed ? 0 : games[1].installed ? 10 : 203;
    if (getenv("GKC_LAUNCHER_VIEW")) {   /* tests: open on an extra */
        const char *v = getenv("GKC_LAUNCHER_VIEW");
        view = !strcmp(v, "gallery") ? V_GALLERY : !strcmp(v, "jukebox") ? V_JUKEBOX : !strcmp(v, "history") ? V_HISTORY : V_MAIN;
        if (getenv("GKC_LAUNCHER_PAGE")) { load_history(); page_sel = atoi(getenv("GKC_LAUNCHER_PAGE")); }
        if (getenv("GKC_LAUNCHER_PLAY")) { scan_tracks(); track_sel = atoi(getenv("GKC_LAUNCHER_PLAY")); play_track(track_sel); }
        if (getenv("GKC_LAUNCHER_FULL")) pic_full = 1;
    }

    int run = 1, was_running = 0, frames = 0; Uint32 last_axis = 0;
    while (run) {
        SDL_Event e; clicked = 0; nav_dx = nav_dy = 0; nav_ok = 0; mouse_moved = 0; int want_quit = 0, back = 0, settings = 0;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) want_quit = 1;
            else if (e.type == SDL_MOUSEWHEEL) wheel_y += e.wheel.y;
            else if (e.type == SDL_MOUSEMOTION) { mx = e.motion.x; my = e.motion.y; mouse_moved = 1; }
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) { mx = e.button.x; my = e.button.y; clicked = 1; }
            else if (e.type == SDL_CONTROLLERDEVICEADDED) SDL_GameControllerOpen(e.cdevice.which);
            else if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_LEFT) nav_dx = -1; else if (k == SDLK_RIGHT) nav_dx = 1; else if (k == SDLK_UP) nav_dy = -1; else if (k == SDLK_DOWN) nav_dy = 1;
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) nav_ok = 1;
                else if (k == SDLK_ESCAPE) back = 1;
                else if (k == SDLK_F11 || (k == SDLK_RETURN && (e.key.keysym.mod & KMOD_ALT))) { fullscreen = !fullscreen; SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); save_ini(); }
            } else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: nav_dx = -1; break; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: nav_dx = 1; break;
                case SDL_CONTROLLER_BUTTON_DPAD_UP: nav_dy = -1; break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: nav_dy = 1; break;
                case SDL_CONTROLLER_BUTTON_A: nav_ok = 1; break; case SDL_CONTROLLER_BUTTON_B: back = 1; break;
                case SDL_CONTROLLER_BUTTON_Y: settings = 1; break;
                case SDL_CONTROLLER_BUTTON_START: if (focus_id < 20 && !modal && !running) game_action(focus_id / 10, A_PLAY); break;
                }
            } else if (e.type == SDL_CONTROLLERAXISMOTION && (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX || e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY)) {
                if (abs(e.caxis.value) > 20000 && SDL_GetTicks() - last_axis > 220) {
                    last_axis = SDL_GetTicks(); int d = e.caxis.value > 0 ? 1 : -1;
                    if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) nav_dx = d; else nav_dy = d;
                }
            } else if (e.type == SDL_DROPFILE) SDL_free(e.drop.file);
        }
        if (running) { nav_dx = nav_dy = 0; nav_ok = 0; back = 0; settings = 0; want_quit = 0; clicked = 0; }
        if (want_quit) run = 0;
        if (back && view != V_MAIN && modal == M_NONE) { if (view == V_GALLERY && pic_full) pic_full = 0; else { focus_id = view == V_GALLERY ? 200 : view == V_JUKEBOX ? 201 : 202; view = V_MAIN; } back = 0; }
        jukebox_tick();
        if (back) { if (modal == M_NONE) { modal = M_QUIT; focus_id = 901; } else if (modal == M_INFO) { modal = M_NONE; focus_id = 0; } else { modal = M_NONE; focus_id = 0; } }
        if (settings && modal == M_NONE && view == V_MAIN && focus_id < 20) game_action(focus_id / 10, A_SETTINGS);
        if (draw()) run = 0;
        /* back from a game: the window returns, the info is read again */
        if (running && !was_running) SDL_MinimizeWindow(win);
        if (!running && was_running) { SDL_RestoreWindow(win); SDL_RaiseWindow(win); for (int i = 0; i < 2; i++) refresh_game(&games[i]); }
        was_running = running;
        frames++;
        const char *shot = getenv("GKC_LAUNCHER_SHOT");
        if (shot && frames == (getenv("GKC_LAUNCHER_SHOT_FRAME") ? atoi(getenv("GKC_LAUNCHER_SHOT_FRAME")) : 30)) {
            int ow, oh; SDL_GetRendererOutputSize(ren, &ow, &oh);
            SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, ow, oh, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
            SDL_SaveBMP(s, shot); SDL_FreeSurface(s); if (!getenv("GKC_LAUNCHER_KEEP")) run = 0;
        }
        SDL_RenderPresent(ren);
        SDL_Delay(running ? 60 : 12);
    }
    SDL_Quit();
    return 0;
}

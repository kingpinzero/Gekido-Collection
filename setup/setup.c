/* setup.c - Gekido Collection Setup.
 * Scegli il disco PS1, la ROM e il BIOS GBA, le copertine, dove installare;
 * poi scarica gli strumenti (MSYS2 portatile dentro _build), ricompila i due
 * giochi dai TUOI file e prepara la cartella Collection. Nessun file dei giochi
 * e' dentro il setup. Schema dai setup di Pray for Death e Fightin' Spirit. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <math.h>
#include <time.h>
#include <wchar.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third/stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "../third/stb_image.h"
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#define SEP "\\"
#define EXE_SUFFIX ".exe"
#else
#include <unistd.h>
#include <sys/statvfs.h>
#include <dirent.h>
#define MKDIR(p) mkdir(p, 0755)
#define SEP "/"
#define EXE_SUFFIX ""
#endif

extern const unsigned char art_logo[], art_icon[], font_title[], font_body[], font_semi[];
extern const unsigned int art_logo_size, art_icon_size;
#include "sha1.h"

static SDL_Window *win; static SDL_Renderer *ren;
static const int W = 980, H = 900;

/* ---------------------------------------------------------------- lingua */
static int ui_lang; /* 0 italiano, 1 english */
static const char *T[][2] = {
    { "I tuoi giochi", "Your games" },
    { "Gekido: Urban Fighters (PS1) - file .cue del disco", "Gekido: Urban Fighters (PS1) - the disc's .cue file" },
    { "trascina qui il .cue (BIN/CUE, versione europea)", "drop the .cue here (BIN/CUE, European version)" },
    { "Gekido Advance (GBA) - la ROM", "Gekido Advance (GBA) - the ROM" },
    { "trascina qui la ROM .gba (versione europea)", "drop the .gba ROM here (European version)" },
    { "BIOS del GBA (open source o originale)", "GBA BIOS (open-source or original)" },
    { "trascina qui gba_bios.bin", "drop gba_bios.bin here" },
    { "Scegli...", "Browse..." },
    { "Cambia...", "Change..." },
    { "crea o scegli la cartella dove installare la collection", "create or pick the folder to install the collection in" },
    { "Copertine (facoltativo)", "Covers (optional)" },
    { "Le tue immagini: foto o scansioni delle tue copie (copertina, retro, disco).", "Your pictures: photos or scans of your copies (cover, back, disc)." },
    { "Le mie immagini...", "My pictures..." },
    { "Dove installare", "Where to install" },
    { "Collegamento sul desktop", "Desktop shortcut" },
    { "Elimina i file intermedi alla fine (libera spazio, la prossima build sara' piu' lenta)", "Delete the intermediate files at the end (frees space, the next build is slower)" },
    { "INSTALLA", "INSTALL" },
    { "AGGIORNA", "UPDATE" },
    { "Gioca", "Play" },
    { "Chiudi", "Close" },
    { "Indietro", "Back" },
    { "Dettagli", "Details" },
    { "Controllo...", "Checking..." },
    { "Disco verificato: Gekido - Urban Fighters (Europa, 7 tracce).", "Disc verified: Gekido - Urban Fighters (Europe, 7 tracks)." },
    { "Serve il file .cue del disco.", "The disc's .cue file is needed." },
    { "Non trovo i file .bin indicati dal .cue.", "The .bin files named in the .cue are missing." },
    { "Questo non e' il disco europeo multilingua di Gekido (SLES-01241).", "This is not the European multi-language Gekido disc (SLES-01241)." },
    { "ROM verificata: Gekido Advance (Europa).", "ROM verified: Gekido Advance (Europe)." },
    { "Questa non e' la ROM europea di Gekido Advance.", "This is not the European Gekido Advance ROM." },
    { "BIOS open source verificato.", "Open-source BIOS verified." },
    { "BIOS originale Nintendo verificato.", "Original Nintendo BIOS verified." },
    { "BIOS non riconosciuto (serve il BIOS open source o quello originale, 16 KB).", "Unrecognised BIOS (the open-source or the original one, 16 KB)." },
    { "Senza BIOS, Gekido Advance non viene installato.", "Without a BIOS, Gekido Advance is not installed." },
    { "La prima installazione scarica gli strumenti (circa 3 GB) e ricompila i giochi: dai 30 ai 60 minuti, a seconda del PC. Puoi installare anche un solo gioco e aggiungere l'altro rilanciando il setup.",
      "The first installation downloads the tools (about 3 GB) and recompiles the games: 30 to 60 minutes, depending on the PC. You can install just one game and add the other by running the setup again." },
    { "Installazione completata. I giochi sono stati ricompilati dai tuoi file: il pacchetto non ne contiene.", "Installation complete. The games were recompiled from your files: the package contains none of them." },
    { "Fase", "Step" },
    { "Scarica", "Download" },
    { "Scarico il BIOS open source di Normmatt...", "Downloading Normmatt's open-source BIOS..." },
    { "Download del BIOS non riuscito: controlla la connessione o sceglilo a mano.", "BIOS download failed: check the connection or pick it by hand." },
    { "Le immagini nella cartella scelta vanno in artwork (nomi con front, back, disc).", "Pictures from the chosen folder go to artwork (names with front, back, disc)." },
};
static const char *tr(const char *s)
{
    for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (!strcmp(T[i][0], s)) return T[i][ui_lang];
    const char *bar = strchr(s, '|');        /* "italiano|english" from the backend */
    if (bar) { static char b[4][700]; static int k; k = (k + 1) & 3;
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

/* ---------------------------------------------------------------- finestre di dialogo */
enum { K_CUE, K_GBA, K_BIOS, K_DIR };
static int pick(char *out, size_t n, int kind, const char *title)
{
    title = tr(title);
#ifdef _WIN32
    wchar_t buf[1200] = L"", wt[200]; MultiByteToWideChar(CP_UTF8, 0, title, -1, wt, 200);
    if (kind == K_DIR) {
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        BROWSEINFOW bi = { 0 }; bi.lpszTitle = wt; bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        PIDLIST_ABSOLUTE id = SHBrowseForFolderW(&bi); int ok = id && SHGetPathFromIDListW(id, buf);
        if (id) CoTaskMemFree(id); CoUninitialize(); if (!ok) return 0;
    } else {
        OPENFILENAMEW o = { 0 }; o.lStructSize = sizeof o; o.lpstrFile = buf; o.nMaxFile = 1200; o.lpstrTitle = wt;
        o.lpstrFilter = kind == K_CUE ? L"Disco (cue)\0*.cue\0*.*\0*.*\0\0" : kind == K_GBA ? L"ROM GBA (gba)\0*.gba\0*.*\0*.*\0\0" : L"BIOS (bin)\0*.bin\0*.*\0*.*\0\0";
        o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&o)) return 0;
    }
    WideCharToMultiByte(CP_UTF8, 0, buf, -1, out, (int)n, NULL, NULL);
    return 1;
#else
    char cmd[700]; snprintf(cmd, sizeof cmd, "zenity --file-selection %s --title=\"%s\" %s 2>/dev/null", kind == K_DIR ? "--directory" : "", title,
        kind == K_CUE ? "--file-filter=\"*.cue *.CUE\"" : kind == K_GBA ? "--file-filter=\"*.gba *.GBA\"" : kind == K_BIOS ? "--file-filter=\"*.bin *.BIN\"" : "");
    FILE *p = popen(cmd, "r"); if (!p) return 0;
    char line[1200] = ""; if (!fgets(line, sizeof line, p)) line[0] = 0; pclose(p);
    line[strcspn(line, "\r\n")] = 0; if (!line[0]) return 0;
    snprintf(out, n, "%s", line); return 1;
#endif
}

/* ---------------------------------------------------------------- file e verifica */
static FILE *ufopen(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t wp[1200], wm[8]; MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 1200); MultiByteToWideChar(CP_UTF8, 0, mode, -1, wm, 8);
    return _wfopen(wp, wm);
#else
    return fopen(path, mode);
#endif
}
static int sha1_file(const char *path, char hex[41], long long *size)
{
    FILE *f = ufopen(path, "rb"); if (!f) return 0;
    SHA1_CTX c; sha1_init(&c); unsigned char buf[1 << 16]; size_t n; long long tot = 0;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) { sha1_update(&c, buf, n); tot += (long long)n; }
    fclose(f); unsigned char d[20]; sha1_final(&c, d);
    for (int i = 0; i < 20; i++) sprintf(hex + i * 2, "%02x", d[i]);
    if (size) *size = tot; return 1;
}
static int ends_with(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a >= b && !SDL_strcasecmp(s + a - b, e); }

#define PS1_TRACK1_SHA1 "05eb25fdeb2f034704c1f324ebca51068a7b965e"
#define GBA_ROM_SHA1    "ba690c0857ac235a3e3a8342e2aec41c6e48ed94"
#define BIOS_OPEN_SHA1  "598c0b2c6c5d15bbba218773574c9e7856d141f3"
#define BIOS_RETAIL_SHA1 "300c20df6731a33952ded8c436f7f186d25d3492"

typedef struct { char path[1200]; int ok, busy; const char *msg; } input_t;
static input_t ps1, gba, bios;
static SDL_mutex *mtx;

static int check_ps1(void *u)
{
    (void)u; char path[1200]; SDL_LockMutex(mtx); snprintf(path, sizeof path, "%s", ps1.path); SDL_UnlockMutex(mtx);
    const char *msg = NULL; int ok = 0;
    if (!ends_with(path, ".cue")) msg = "Serve il file .cue del disco.";
    else {
        FILE *f = ufopen(path, "r"); char l[1400], first[1200] = ""; int tracks = 0;
        if (!f) msg = "Serve il file .cue del disco.";
        else {
            while (fgets(l, sizeof l, f)) {
                if (strstr(l, "TRACK")) tracks++;
                char *q = strstr(l, "FILE \""); if (q && !first[0]) { q += 6; char *e = strchr(q, '"'); if (e) snprintf(first, sizeof first, "%.*s", (int)(e - q), q); }
            }
            fclose(f);
            char dir[1200]; snprintf(dir, sizeof dir, "%s", path);
            char *s1 = strrchr(dir, '/'), *s2 = strrchr(dir, '\\'); char *s = s1 > s2 ? s1 : s2; if (s) s[1] = 0; else dir[0] = 0;
            char bin[2400]; snprintf(bin, sizeof bin, "%s%s", dir, first);
            char hex[41]; long long size = 0;
            if (!first[0] || !sha1_file(bin, hex, &size)) msg = "Non trovo i file .bin indicati dal .cue.";
            else if (tracks != 7 || strcmp(hex, PS1_TRACK1_SHA1)) msg = "Questo non e' il disco europeo multilingua di Gekido (SLES-01241).";
            else { ok = 1; msg = "Disco verificato: Gekido - Urban Fighters (Europa, 7 tracce)."; }
        }
    }
    SDL_LockMutex(mtx); if (!strcmp(path, ps1.path)) { ps1.ok = ok; ps1.msg = msg; ps1.busy = 0; } SDL_UnlockMutex(mtx);
    return 0;
}
static void check_simple(input_t *in, const char *const *sha, const char *const *okmsg, int nsha, const char *bad)
{
    char hex[41]; long long size;
    in->ok = 0; in->msg = bad;
    if (!sha1_file(in->path, hex, &size)) return;
    for (int i = 0; i < nsha; i++) if (!strcmp(hex, sha[i])) { in->ok = 1; in->msg = okmsg[i]; }
}
static void set_ps1(const char *p) { SDL_LockMutex(mtx); snprintf(ps1.path, sizeof ps1.path, "%s", p); ps1.ok = 0; ps1.busy = 1; ps1.msg = "Controllo..."; SDL_UnlockMutex(mtx); SDL_DetachThread(SDL_CreateThread(check_ps1, "ps1", NULL)); }
static void set_gba(const char *p)
{
    snprintf(gba.path, sizeof gba.path, "%s", p);
    static const char *s[] = { GBA_ROM_SHA1 }, *m[] = { "ROM verificata: Gekido Advance (Europa)." };
    check_simple(&gba, s, m, 1, "Questa non e' la ROM europea di Gekido Advance.");
}
static void set_bios(const char *p)
{
    SDL_LockMutex(mtx); snprintf(bios.path, sizeof bios.path, "%s", p); SDL_UnlockMutex(mtx);
    static const char *s[] = { BIOS_OPEN_SHA1, BIOS_RETAIL_SHA1 }, *m[] = { "BIOS open source verificato.", "BIOS originale Nintendo verificato." };
    check_simple(&bios, s, m, 2, "BIOS non riconosciuto (serve il BIOS open source o quello originale, 16 KB).");
}
/* Normmatt's open-source GBA BIOS, as bundled (public domain repo) by gdkGBA:
 * downloaded on request, verified by SHA-1, never shipped with the setup. */
#define BIOS_URL "https://raw.githubusercontent.com/jakibaki/gdkGBA/master/include/bios.h"
static int bios_dl_thread(void *u)
{
    (void)u; char *pref = SDL_GetPrefPath("Gekido", "Collection"); char dir[1200];
    snprintf(dir, sizeof dir, "%s", pref ? pref : "./"); if (pref) SDL_free(pref);
    char hdr[1400], bin[1400], cmd[3200];
    snprintf(hdr, sizeof hdr, "%sbios_download.h", dir); snprintf(bin, sizeof bin, "%sgba_bios_open.bin", dir);
#ifdef _WIN32
    snprintf(cmd, sizeof cmd, "curl.exe -L --fail --silent --retry 2 -o \"%s\" %s", hdr, BIOS_URL);
    STARTUPINFOA si; PROCESS_INFORMATION pi; memset(&si, 0, sizeof si); si.cb = sizeof si; DWORD code = 1;
    if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) { WaitForSingleObject(pi.hProcess, 120000); GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
    int ok = code == 0;
#else
    snprintf(cmd, sizeof cmd, "curl -L --fail --silent --retry 2 -o \"%s\" %s", hdr, BIOS_URL);
    int ok = system(cmd) == 0;
#endif
    if (ok) { /* the header holds the 16 KB image as 0x.. bytes */
        FILE *f = ufopen(hdr, "rb"); unsigned char *img = malloc(16384); int n = 0;
        if (f && img) { int c, prev = 0, hi = -1;
            while ((c = fgetc(f)) != EOF && n < 16384) {
                int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
                if (hi == -2) { if (d >= 0) hi = d; else hi = -1; }
                else if (hi >= 0) { if (d >= 0) { img[n++] = (unsigned char)(hi << 4 | d); } hi = -1; }
                else if (prev == '0' && (c == 'x' || c == 'X')) hi = -2;
                prev = c; } }
        if (f) fclose(f);
        ok = n == 16384;
        if (ok) { FILE *o = ufopen(bin, "wb"); ok = o && fwrite(img, 1, 16384, o) == 16384; if (o) fclose(o); }
        free(img); remove(hdr);
    }
    SDL_LockMutex(mtx); bios.busy = 0; SDL_UnlockMutex(mtx);
    if (ok) set_bios(bin);
    else { SDL_LockMutex(mtx); bios.ok = 0; bios.msg = "Download del BIOS non riuscito: controlla la connessione o sceglilo a mano."; SDL_UnlockMutex(mtx); }
    return 0;
}
static void download_bios(void)
{
    SDL_LockMutex(mtx); bios.busy = 1; bios.ok = 0; bios.msg = "Scarico il BIOS open source di Normmatt..."; SDL_UnlockMutex(mtx);
    SDL_DetachThread(SDL_CreateThread(bios_dl_thread, "bios", NULL));
}
static void drop(const char *p)
{
    if (ends_with(p, ".cue")) set_ps1(p);
    else if (ends_with(p, ".gba")) set_gba(p);
    else if (ends_with(p, ".bin")) { long long sz = 0; char hex[41]; if (sha1_file(p, hex, &sz) && sz == 16384) set_bios(p); }
}

/* ---------------------------------------------------------------- stato */
static char dest[1200], here[1200], covers_dir[1200];
static int shortcut = 1, covers = 0, clean = 0;   /* covers: nothing is downloaded, only the player's pictures */
enum { ST_EDIT, ST_RUN, ST_DONE, ST_FAIL };
static int state = ST_EDIT, show_log;
static float progress; static int step_k, step_n; static char step_text[300], fail_msg[700];
#define LOGN 14
static char loglines[LOGN][300]; static int logc;
static FILE *slog;
/* Time model: every step has an expected duration (seconds). The bar is
 * proportional to time, and the estimate rescales the remaining steps by how
 * fast the finished ones went. Real durations are saved for the next run. */
#define NST 7
static double E[NST + 1] = { 0, 900, 10, 30, 900, 420, 15, 10 };
static double t_install0, t_step0[NST + 1], t_dur[NST + 1];
static float sub_f, rng_lo, rng_hi = 1;
static double now_s(void) { return SDL_GetTicks64() / 1000.0; }
static void set_step(int k)   /* under mtx */
{
    if (k < 1 || k > NST || k == step_k) return;
    double t = now_s();
    if (step_k >= 1 && step_k <= NST) t_dur[step_k] = t - t_step0[step_k];
    t_step0[k] = t; step_k = k; sub_f = 0; rng_lo = 0; rng_hi = 1;
}
static void set_sub(float f)  /* under mtx: f in 0..1 of the current range */
{
    if (f < 0) f = 0; if (f > 1) f = 1;
    float v = rng_lo + (rng_hi - rng_lo) * f; if (v > sub_f) sub_f = v;
}
static float time_progress(void)   /* under mtx */
{
    double all = 0, done = 0;
    for (int i = 1; i <= NST; i++) { all += E[i]; if (i < step_k) done += E[i]; else if (i == step_k) done += E[i] * sub_f; }
    return all > 0 ? (float)(done / all) : 0;
}
static double eta_seconds(void)   /* under mtx; <0 = not known yet */
{
    if (step_k < 1) return -1;
    double a = 0, e = 0, t = now_s();
    for (int i = 1; i < step_k; i++) if (E[i] >= 60 && t_dur[i] > 0) { a += t_dur[i]; e += E[i]; }
    double sp = e > 0 ? a / e : 1; if (sp < 0.3) sp = 0.3; if (sp > 4) sp = 4;
    double in_step = t - t_step0[step_k];
    double rem = E[step_k] * sp * (1 - sub_f);
    if (sub_f > 0.05) rem = (rem + in_step * (1 - sub_f) / sub_f) / 2;
    if (rem < 0) rem = 0;
    for (int i = step_k + 1; i <= NST; i++) rem += E[i] * sp;
    return rem;
}
static void timings_path(char *o, size_t n);
static void load_timings(int tools_ready)
{
    char p[1400]; timings_path(p, sizeof p); FILE *f = ufopen(p, "r");
    if (f) { int k; double v; while (fscanf(f, "%d %lf", &k, &v) == 2) if (k >= 1 && k <= NST && v >= 1) E[k] = v; fclose(f); }
    if (tools_ready && E[1] > 60) E[1] = 60;
    if (!tools_ready && E[1] < 600) E[1] = 900;
}
static void save_timings(void)
{
    char p[1400]; timings_path(p, sizeof p); FILE *f = ufopen(p, "w"); if (!f) return;
    for (int i = 1; i <= NST; i++) if (t_dur[i] > 0) fprintf(f, "%d %.0f\n", i, t_dur[i]);
    fclose(f);
}
static int counter(const char *l, char open, char close, float *f)   /* "[12/345]" or "(3/87)" */
{
    while (*l == ' ') l++;
    if (*l != open) return 0;
    int k, n; char c; if (sscanf(l + 1, "%d/%d%c", &k, &n, &c) == 3 && c == close && n > 0 && k >= 0 && k <= n) { *f = (float)k / n; return 1; }
    return 0;
}

static void log_line(const char *s) { snprintf(loglines[logc % LOGN], sizeof loglines[0], "%s", s); logc++; if (slog) { fprintf(slog, "%s\n", s); fflush(slog); } }

static void make_dirs(const char *p)
{
    char t[1200]; snprintf(t, sizeof t, "%s", p);
    for (char *c = t + 1; *c; c++) if (*c == '\\' || *c == '/') { char k = *c; *c = 0; if (c[-1] != ':') MKDIR(t); *c = k; }
    MKDIR(t);
}
static int file_exists(const char *p) { FILE *f = ufopen(p, "rb"); if (f) fclose(f); return f != NULL; }
static void timings_path(char *o, size_t n) { snprintf(o, n, "%s" SEP "_build" SEP "timings.txt", dest); }
static void start_timing(void)
{
    char m[1400]; snprintf(m, sizeof m, "%s" SEP "_build" SEP ".tools-ok", dest);
#ifdef _WIN32
    load_timings(file_exists(m));
#else
    (void)m; load_timings(1);
#endif
    memset(t_dur, 0, sizeof t_dur); step_k = 0; sub_f = 0; t_install0 = now_s();
}
/* free space (GB) on the drive of the destination, -1 if unknown; checked once a second */
static double free_gb(void)
{
    static Uint64 last; static double v = -1; static char last_dest[1200];
    if (SDL_GetTicks64() - last < 1000 && !strcmp(last_dest, dest)) return v;
    last = SDL_GetTicks64(); snprintf(last_dest, sizeof last_dest, "%s", dest);
    char p[1200]; snprintf(p, sizeof p, "%s", dest); v = -1;
    for (int tries = 0; tries < 40 && p[0]; tries++) {
#ifdef _WIN32
        wchar_t w[1200]; ULARGE_INTEGER fb; MultiByteToWideChar(CP_UTF8, 0, p, -1, w, 1200);
        if (GetDiskFreeSpaceExW(w, &fb, NULL, NULL)) { v = (double)fb.QuadPart / 1073741824.0; break; }
#else
        struct statvfs sv; if (!statvfs(p, &sv)) { v = (double)sv.f_bavail * sv.f_frsize / 1073741824.0; break; }
#endif
        char *c = strrchr(p, '\\'), *c2 = strrchr(p, '/'); if (c2 > c) c = c2;
        if (!c) break; if (c == p || c[-1] == ':') { c[1] = 0; if (tries) break; } else *c = 0;
    }
    return v;
}
static int find_cue(const char *dir, char *out, size_t n)
{
#ifdef _WIN32
    wchar_t w[1400]; char pat[1400]; snprintf(pat, sizeof pat, "%s" SEP "*.cue", dir); MultiByteToWideChar(CP_UTF8, 0, pat, -1, w, 1400);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(w, &fd); if (h == INVALID_HANDLE_VALUE) return 0;
    char nm[600]; WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, nm, sizeof nm, NULL, NULL); FindClose(h);
    snprintf(out, n, "%s" SEP "%s", dir, nm); return 1;
#else
    char cmd[1600]; snprintf(cmd, sizeof cmd, "ls \"%s\"/*.cue 2>/dev/null | head -1", dir);
    FILE *p = popen(cmd, "r"); if (!p) return 0; char l[1400] = ""; if (!fgets(l, sizeof l, p)) l[0] = 0; pclose(p);
    l[strcspn(l, "\r\n")] = 0; if (!l[0]) return 0; snprintf(out, n, "%s", l); return 1;
#endif
}
/* 0 = empty or not there, 1 = a collection installed there, 2 = other files (checked once a second) */
static int folder_state(void)
{
    static Uint64 last; static int v; static char last_dest[1200];
    if (SDL_GetTicks64() - last < 1000 && !strcmp(last_dest, dest)) return v;
    last = SDL_GetTicks64(); snprintf(last_dest, sizeof last_dest, "%s", dest); v = 0;
    char m[1400]; snprintf(m, sizeof m, "%s" SEP "_build" SEP "build_all.sh", dest);
    if (file_exists(m)) return v = 1;
#ifdef _WIN32
    wchar_t w[1400]; char pat[1400]; snprintf(pat, sizeof pat, "%s" SEP "*", dest); MultiByteToWideChar(CP_UTF8, 0, pat, -1, w, 1400);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(w, &fd);
    if (h != INVALID_HANDLE_VALUE) { do { if (wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..")) { v = 2; break; } } while (FindNextFileW(h, &fd)); FindClose(h); }
#else
    DIR *d = opendir(dest); struct dirent *e;
    if (d) { while ((e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) { v = 2; break; } closedir(d); }
#endif
    return v;
}
static int existing_install(void) { char p[1400]; snprintf(p, sizeof p, "%s" SEP "_build" SEP "installed.ok", dest); return file_exists(p); }

/* runs a command, feeding each output line to the progress protocol */
static void handle_line(char *l)
{
    l[strcspn(l, "\r\n")] = 0; if (!l[0]) return;
    SDL_LockMutex(mtx);
    if (slog && l[0] == '@') { fprintf(slog, "%s\n", l); fflush(slog); }
    float cf;
    if (!strncmp(l, "@@STEP ", 7)) { int k = 0, n = 0, off = 0; if (sscanf(l + 7, "%d %d %n", &k, &n, &off) >= 2) { set_step(k); step_n = n; snprintf(step_text, sizeof step_text, "%s", l + 7 + off); } }
    else if (!strncmp(l, "@@PCT ", 6)) { set_sub((float)atof(l + 6)); }
    else if (!strncmp(l, "@@RANGE ", 8)) { float a = 0, b = 1; if (sscanf(l + 8, "%f %f", &a, &b) == 2 && b >= a) { if (a > sub_f) sub_f = a; rng_lo = a; rng_hi = b; } }
    else if (counter(l, '[', ']', &cf) || counter(l, '(', ')', &cf)) { set_sub(cf); log_line(l); }
    else if (!strncmp(l, "@@FAIL ", 7)) { snprintf(fail_msg, sizeof fail_msg, "%s", l + 7); }
    else log_line(l);
    SDL_UnlockMutex(mtx);
}
static int run_cmd(const char *cmdline, const char *cwd, char *const *env_add)
{
#ifdef _WIN32
    /* Output goes to a file, not a pipe: daemons that MSYS2 starts (gpg-agent,
     * dirmngr) inherit the handles and would keep a pipe open forever. We wait
     * on the process, tail the file, and close every leftover child through a job. */
    for (int i = 0; env_add && env_add[i]; i++) { char kv[1600]; snprintf(kv, sizeof kv, "%s", env_add[i]); char *e = strchr(kv, '='); if (e) { *e = 0; SetEnvironmentVariableA(kv, e + 1); } }
    wchar_t tmpd[MAX_PATH], outp[MAX_PATH + 64]; GetTempPathW(MAX_PATH, tmpd);
    static unsigned seq; swprintf(outp, MAX_PATH + 64, L"%lsgkc_%lu_%u.log", tmpd, (unsigned long)GetCurrentProcessId(), ++seq);
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    HANDLE wr = CreateFileW(outp, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
    if (wr == INVALID_HANDLE_VALUE) return -1;
    HANDLE rd = CreateFileW(outp, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    STARTUPINFOW si; PROCESS_INFORMATION pi; memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = wr; si.hStdError = wr; si.hStdInput = nul;
    static wchar_t wcmd[8000]; wchar_t wcwd[1200]; MultiByteToWideChar(CP_UTF8, 0, cmdline, -1, wcmd, 8000); MultiByteToWideChar(CP_UTF8, 0, cwd, -1, wcwd, 1200);
    HANDLE job = CreateJobObjectW(NULL, NULL);
    if (job) { JOBOBJECT_EXTENDED_LIMIT_INFORMATION li; memset(&li, 0, sizeof li); li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
               SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li); }
    { char m[600]; snprintf(m, sizeof m, "> %s", cmdline); handle_line(m); }
    if (!CreateProcessW(NULL, wcmd, NULL, NULL, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, NULL, wcwd, &si, &pi)) {
        char m[200]; snprintf(m, sizeof m, "CreateProcess error %lu", (unsigned long)GetLastError()); handle_line(m);
        CloseHandle(wr); CloseHandle(nul); if (rd != INVALID_HANDLE_VALUE) CloseHandle(rd); if (job) CloseHandle(job); DeleteFileW(outp); return -1; }
    if (job) AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(wr); CloseHandle(nul);
    char buf[8192], line[2000]; size_t ln = 0; DWORD got; int done = 0;
    for (;;) {
        done = WaitForSingleObject(pi.hProcess, 150) == WAIT_OBJECT_0;
        while (rd != INVALID_HANDLE_VALUE && ReadFile(rd, buf, sizeof buf, &got, NULL) && got) for (DWORD i = 0; i < got; i++) {
            if (buf[i] == '\n' || buf[i] == '\r' || ln == sizeof line - 1) { line[ln] = 0; if (ln) handle_line(line); ln = 0; } else line[ln++] = buf[i]; }
        if (done) break;
    }
    if (ln) { line[ln] = 0; handle_line(line); }
    DWORD code = 1; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    if (job) { TerminateJobObject(job, 0); CloseHandle(job); }
    if (rd != INVALID_HANDLE_VALUE) CloseHandle(rd); DeleteFileW(outp);
    { char m[100]; snprintf(m, sizeof m, "< exit %lu", (unsigned long)code); handle_line(m); }
    return (int)code;
#else
    for (int i = 0; env_add && env_add[i]; i++) putenv(env_add[i]);
    char full[5000]; snprintf(full, sizeof full, "cd \"%s\" && %s 2>&1", cwd, cmdline);
    FILE *p = popen(full, "r"); if (!p) return -1;
    char line[2000]; while (fgets(line, sizeof line, p)) handle_line(line);
    int st = pclose(p); return WIFEXITED(st) ? WEXITSTATUS(st) : 1;
#endif
}
static int copy_file(const char *a, const char *b)
{
    FILE *i = ufopen(a, "rb"); if (!i) return 0;
    FILE *o = ufopen(b, "wb"); if (!o) { fclose(i); return 0; }
    char buf[65536]; size_t n; int ok = 1;
    while ((n = fread(buf, 1, sizeof buf, i)) > 0) if (fwrite(buf, 1, n, o) != n) { ok = 0; break; }
    fclose(i); if (fclose(o)) ok = 0; return ok;
}
static void fwd(char *s) { for (; *s; s++) if (*s == '\\') *s = '/'; }

static void make_shortcut(const char *name, const char *exe, const char *dir)
{
#ifdef _WIN32
    char q[3][2400]; const char *src3[3] = { exe, dir, name };
    for (int k = 0; k < 3; k++) { int j = 0; for (int i = 0; src3[k][i] && j < 2390; i++) { if (src3[k][i] == '\'') q[k][j++] = '\''; q[k][j++] = src3[k][i]; } q[k][j] = 0; }
    char cmd[8000];
    snprintf(cmd, sizeof cmd, "powershell -NoProfile -ExecutionPolicy Bypass -Command \"$s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('Desktop')+'\\%s.lnk');"
             "$s.TargetPath='%s';$s.WorkingDirectory='%s';$s.IconLocation='%s,0';$s.Save()\"", q[2], q[0], q[1], q[0]);
    run_cmd(cmd, dir, NULL);
#else
    (void)name; (void)exe; (void)dir;
#endif
}

static int install_thread(void *u)
{
    (void)u; char a[2400], b[2400]; int rc = 0;
    char build[1300]; snprintf(build, sizeof build, "%s" SEP "_build", dest);
    make_dirs(build);
    { char lg[1400]; snprintf(lg, sizeof lg, "%s" SEP "logs", build); make_dirs(lg); snprintf(lg, sizeof lg, "%s" SEP "logs" SEP "setup.log", build); slog = ufopen(lg, "a");
      if (slog) { time_t t = time(NULL); fprintf(slog, "\n==== Gekido Collection Setup %s", ctime(&t)); fflush(slog); } }
    SDL_LockMutex(mtx); step_k = 0; set_step(1); step_n = NST; t_install0 = now_s(); snprintf(step_text, sizeof step_text, "%s", "Preparo la cartella|Preparing the folder"); SDL_UnlockMutex(mtx);
    /* the backend script, sources (bundles while there is no public repository) */
    static const char *pkg[] = { "build_all.sh", "Gekido-Collection.bundle" };
    for (int i = 0; i < 2; i++) { snprintf(a, sizeof a, "%s%s", here, pkg[i]); snprintf(b, sizeof b, "%s" SEP "%s", build, pkg[i]); if (file_exists(a)) { if (!copy_file(a, b)) { SDL_LockMutex(mtx); log_line(b); log_line("^ copia non riuscita / copy failed"); SDL_UnlockMutex(mtx); } } }
#ifdef _WIN32
    snprintf(a, sizeof a, "%s" SEP "msys64" SEP "usr" SEP "bin" SEP "bash.exe", build);
    if (!file_exists(a)) {
        SDL_LockMutex(mtx); rng_lo = 0; rng_hi = 0.12f; snprintf(step_text, sizeof step_text, "%s", "Scarico MSYS2 (strumenti portatili)|Downloading MSYS2 (portable tools)"); SDL_UnlockMutex(mtx);
        snprintf(b, sizeof b, "curl.exe -L --fail --retry 3 -o \"%s\\msys2-base.sfx.exe\" https://github.com/msys2/msys2-installer/releases/download/nightly-x86_64/msys2-base-x86_64-latest.sfx.exe", build);
        if (run_cmd(b, build, NULL)) { SDL_LockMutex(mtx); state = ST_FAIL; snprintf(fail_msg, sizeof fail_msg, "%s", "Download di MSYS2 non riuscito: controlla la connessione.|MSYS2 download failed: check the connection."); SDL_UnlockMutex(mtx); return 0; }
        SDL_LockMutex(mtx); set_sub(1); rng_lo = 0.12f; rng_hi = 0.2f; SDL_UnlockMutex(mtx);
        snprintf(b, sizeof b, "\"%s\\msys2-base.sfx.exe\" -y \"-o%s\\\\\"", build, build);
        if (run_cmd(b, build, NULL) || !file_exists(a)) { SDL_LockMutex(mtx); state = ST_FAIL; snprintf(fail_msg, sizeof fail_msg, "%s", "Non riesco a estrarre MSYS2.|Cannot extract MSYS2."); SDL_UnlockMutex(mtx); return 0; }
    }
    {   /* MSYS2's first -Syu may replace its own runtime and end the shell, so it
         * runs in separate shells before the build script, twice, as on msys2.org */
        static char m1[64] = "MSYSTEM=MINGW64", m2[64] = "CHERE_INVOKING=1"; char *menv[] = { m1, m2, NULL };
        char ok_mark[1400]; snprintf(ok_mark, sizeof ok_mark, "%s" SEP ".tools-ok", build);
        if (!file_exists(ok_mark)) {
            /* the sequence of msys2/setup-msys2: first login (keyring, post-install),
             * no CheckSpace (very slow on Windows), core update, full update */
            static const char *init[] = {
                "\"%s\" -lc \"echo MSYS2 pronto / ready\"",
                "\"%s\" -lc \"sed -i 's/^CheckSpace/#CheckSpace/g' /etc/pacman.conf; "
                /* packages already downloaded by an MSYS2 installed on this PC: copied, never touched */
                "for d in /?; do c=$d/msys64/var/cache/pacman/pkg; [ -d $c ] || continue; "
                "[ \\\"$(cd $c && pwd -W)\\\" = \\\"$(cd /var/cache/pacman/pkg && pwd -W)\\\" ] && continue; "
                "echo Riuso i pacchetti di $c / reusing packages from $c; cp -n $c/*.pkg.tar.* /var/cache/pacman/pkg/ 2>/dev/null; done; true\"",
                "\"%s\" -lc \"pacman -Syuu --noconfirm --noprogressbar --overwrite '*'\"",
                "\"%s\" -lc \"pacman -Syuu --noconfirm --noprogressbar --overwrite '*'\"" };
            static const float rng[5] = { 0.2f, 0.28f, 0.32f, 0.45f, 0.55f };
            static const char *msg[] = { "Preparo MSYS2 (chiavi dei pacchetti)|Setting up MSYS2 (package keys)", "Preparo MSYS2 (pacchetti gia' scaricati)|Setting up MSYS2 (already downloaded packages)",
                                         "Aggiorno MSYS2 (1/2)|Updating MSYS2 (1/2)", "Aggiorno MSYS2 (2/2)|Updating MSYS2 (2/2)" };
            for (int i = 0; i < 4; i++) {
                SDL_LockMutex(mtx); set_sub(1); rng_lo = rng[i]; rng_hi = rng[i + 1]; snprintf(step_text, sizeof step_text, "%s", msg[i]); SDL_UnlockMutex(mtx);
                snprintf(b, sizeof b, init[i], a);
                int r = run_cmd(b, build, menv);
                if (r && i == 3) { SDL_LockMutex(mtx); state = ST_FAIL; snprintf(fail_msg, sizeof fail_msg, "%s", "Aggiornamento di MSYS2 non riuscito: guarda _build/logs/setup.log.|MSYS2 update failed: see _build/logs/setup.log."); SDL_UnlockMutex(mtx); return 0; }
            }
        }
    }
    snprintf(b, sizeof b, "\"%s\" -lc \"./build_all.sh\"", a);
    static char e1[1400], e2[1400], e3[1400], e4[1400], e5[1400], e6[64], e7[64], e8[64];
    char t[1300];
    snprintf(e1, sizeof e1, "MSYSTEM=MINGW64"); snprintf(e2, sizeof e2, "CHERE_INVOKING=1");
#else
    snprintf(b, sizeof b, "bash ./build_all.sh");
    static char e1[1400], e2[1400], e3[1400], e4[1400], e5[1400], e6[64], e7[64], e8[64];
    char t[1300]; e1[0] = e2[0] = 0;
    snprintf(e1, sizeof e1, "GKC_UNUSED=1"); snprintf(e2, sizeof e2, "GKC_UNUSED2=1");
#endif
    snprintf(t, sizeof t, "%s", dest); fwd(t); snprintf(e3, sizeof e3, "GKC_DEST=%s", t);
    snprintf(t, sizeof t, "%s", ps1.ok ? ps1.path : ""); fwd(t); snprintf(e4, sizeof e4, "GKC_PS1_CUE=%s", t);
    { char r[1300], bb[1300]; snprintf(r, sizeof r, "%s", gba.ok && bios.ok ? gba.path : ""); fwd(r); snprintf(bb, sizeof bb, "%s", gba.ok && bios.ok ? bios.path : ""); fwd(bb);
      snprintf(e5, sizeof e5, "GKC_GBA_ROM=%s", r); static char e9[1400]; snprintf(e9, sizeof e9, "GKC_GBA_BIOS=%s", bb); putenv(e9);
#ifdef _WIN32
      SetEnvironmentVariableA("GKC_GBA_BIOS", bb);
#endif
    }
    snprintf(e6, sizeof e6, "GKC_COVERS=%d", covers); snprintf(e7, sizeof e7, "GKC_CLEAN=%d", clean); snprintf(e8, sizeof e8, "GKC_LANG=%s", ui_lang ? "en" : "it");
    static char e10[1400]; snprintf(t, sizeof t, "%s", covers_dir); fwd(t); snprintf(e10, sizeof e10, "GKC_COVERS_DIR=%s", t);
    char *env[] = { e1, e2, e3, e4, e5, e6, e7, e8, e10, NULL };
    rc = run_cmd(b, build, env);
    if (!rc) {
        /* the collection launcher (our own program, no game inside) */
        snprintf(b, sizeof b, "%s" SEP "Collection", dest); make_dirs(b);
        static const char *lf[] = { "GekidoCollection" EXE_SUFFIX, "SDL2.dll" };
        for (int i = 0; i < 2; i++) { snprintf(a, sizeof a, "%s%s", here, lf[i]); snprintf(b, sizeof b, "%s" SEP "Collection" SEP "%s", dest, lf[i]); if (file_exists(a)) copy_file(a, b); }
#ifndef _WIN32
        snprintf(b, sizeof b, "%s" SEP "Collection" SEP "GekidoCollection", dest); chmod(b, 0755);
#endif
        /* the omake texts (ours): Collection/extras/history */
        snprintf(b, sizeof b, "%s" SEP "Collection" SEP "extras" SEP "history", dest); make_dirs(b);
        static const char *hf[] = { "it.txt", "en.txt" };
        for (int i = 0; i < 2; i++) { snprintf(a, sizeof a, "%sextras" SEP "history" SEP "%s", here, hf[i]); snprintf(b, sizeof b, "%s" SEP "Collection" SEP "extras" SEP "history" SEP "%s", dest, hf[i]); if (file_exists(a)) copy_file(a, b); }
        /* the setup keeps a copy of itself next to the installation: "Aggiorna / ripara" */
        snprintf(b, sizeof b, "%s" SEP "Setup", dest); make_dirs(b);
        static const char *sf[] = { "GekidoCollection-Setup" EXE_SUFFIX, "SDL2.dll", "build_all.sh", "Gekido-Collection.bundle", "LEGGIMI.txt", "README.txt" };
        for (int i = 0; i < 6; i++) { snprintf(a, sizeof a, "%s%s", here, sf[i]); snprintf(b, sizeof b, "%s" SEP "Setup" SEP "%s", dest, sf[i]);
                                      if (SDL_strcasecmp(a, b) && file_exists(a)) copy_file(a, b); }   /* never onto itself */
        snprintf(b, sizeof b, "%s" SEP "Setup" SEP "extras" SEP "history", dest); make_dirs(b);
        for (int i = 0; i < 2; i++) { snprintf(a, sizeof a, "%sextras" SEP "history" SEP "%s", here, hf[i]); snprintf(b, sizeof b, "%s" SEP "Setup" SEP "extras" SEP "history" SEP "%s", dest, hf[i]); if (SDL_strcasecmp(a, b) && file_exists(a)) copy_file(a, b); }
#ifndef _WIN32
        snprintf(b, sizeof b, "%s" SEP "Setup" SEP "GekidoCollection-Setup", dest); chmod(b, 0755);
#endif
    }
    if (!rc && shortcut) {
        snprintf(a, sizeof a, "%s" SEP "Collection" SEP "GekidoCollection.exe", dest);
        snprintf(b, sizeof b, "%s" SEP "Collection", dest);
        if (file_exists(a)) make_shortcut("Gekido Collection", a, b);
#ifdef _WIN32
        {   /* the per-game shortcuts of the earlier test setups: one shortcut now */
            wchar_t dk[MAX_PATH], f[MAX_PATH + 64];
            if (SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, dk) == S_OK) {
                swprintf(f, MAX_PATH + 64, L"%ls\\Gekido Urban Fighters.lnk", dk); DeleteFileW(f);
                swprintf(f, MAX_PATH + 64, L"%ls\\Gekido Advance.lnk", dk); DeleteFileW(f);
            }
        }
        /* Explorer keeps old icons for a shortcut that already existed */
        run_cmd("ie4uinit.exe -show", dest, NULL);
#endif
    }
    SDL_LockMutex(mtx);
    if (rc) { state = ST_FAIL; if (!fail_msg[0]) snprintf(fail_msg, sizeof fail_msg, "%s", "L'installazione si e' fermata: guarda i dettagli e _build/logs.|Installation stopped: see the details and _build/logs."); }
    else { t_dur[step_k] = now_s() - t_step0[step_k]; state = ST_DONE; progress = 1; save_timings(); }
    SDL_UnlockMutex(mtx);
    return 0;
}
static void play(void)
{
    char exe[1400], dir[1400];
    snprintf(dir, sizeof dir, "%s" SEP "Collection", dest);
    snprintf(exe, sizeof exe, "%s" SEP "GekidoCollection" EXE_SUFFIX, dir);
#ifdef _WIN32
    { wchar_t we[1400], wd[1400]; MultiByteToWideChar(CP_UTF8, 0, exe, -1, we, 1400); MultiByteToWideChar(CP_UTF8, 0, dir, -1, wd, 1400);
      ShellExecuteW(NULL, L"open", we, NULL, wd, SW_SHOWNORMAL); }
#else
    char cmd[3000]; snprintf(cmd, sizeof cmd, "cd \"%s\" && \"%s\" >/dev/null 2>&1 &", dir, exe); if (system(cmd)) {}
#endif
}

/* ---------------------------------------------------------------- disegno */
static void status(font_t *f, int x, int y, int w, input_t *in)
{
    SDL_LockMutex(mtx); const char *m = in->msg; int ok = in->ok, busy = in->busy; SDL_UnlockMutex(mtx);
    if (m) text_fit(f, x + 2, y, w, m, busy ? SILVER : ok ? OKC : ERRC);
}
static int draw(void)
{
    int quit = 0;
    SDL_RenderCopy(ren, bg, NULL, NULL);
    frame(12, 12, W - 24, H - 24, RED_D, 2);
    font_t *body = font(font_body, 17), *small = font(font_body, 15), *lab = font(font_semi, 17);
    if (logo_tex) { int lh = 150, lw = logo_w * lh / logo_h; SDL_Rect r = { (W - lw) / 2, 22, lw, lh }; SDL_RenderCopy(ren, logo_tex, NULL, &r); }
    if (button(W - 50 - 120, 30, 120, 32, ui_lang ? "English" : "Italiano", state == ST_EDIT, 0)) ui_lang = !ui_lang;
    int edit = state == ST_EDIT, x0 = 50, fw = W - 100; char p[1200];

    header(x0, 186, "1", "I tuoi giochi");
    text(lab, x0, 224, "Gekido: Urban Fighters (PS1) - file .cue del disco", SILVER);
    field(x0, 248, fw - 150, 34, ps1.path, "trascina qui il .cue (BIN/CUE, versione europea)");
    if (button(x0 + fw - 138, 248, 138, 34, "Scegli...", edit, 0) && pick(p, sizeof p, K_CUE, "Gekido: Urban Fighters (PS1) - file .cue del disco")) set_ps1(p);
    status(small, x0, 287, fw, &ps1);

    text(lab, x0, 316, "Gekido Advance (GBA) - la ROM", SILVER);
    field(x0, 340, fw - 150, 34, gba.path, "trascina qui la ROM .gba (versione europea)");
    if (button(x0 + fw - 138, 340, 138, 34, "Scegli...", edit, 0) && pick(p, sizeof p, K_GBA, "Gekido Advance (GBA) - la ROM")) set_gba(p);
    status(small, x0, 379, fw, &gba);

    text(lab, x0, 408, "BIOS del GBA (open source o originale)", SILVER);
    field(x0, 432, fw - 300, 34, bios.path, "trascina qui gba_bios.bin");
    { SDL_LockMutex(mtx); int bb = bios.busy; SDL_UnlockMutex(mtx);
      if (button(x0 + fw - 288, 432, 138, 34, "Scegli...", edit && !bb, 0) && pick(p, sizeof p, K_BIOS, "BIOS del GBA (open source o originale)")) set_bios(p);
      if (button(x0 + fw - 138, 432, 138, 34, "Scarica", edit && !bb, 0)) download_bios(); }
    if (bios.msg) status(small, x0, 471, fw, &bios);
    else if (gba.ok) text_fit(small, x0 + 2, 471, fw, "Senza BIOS, Gekido Advance non viene installato.", SILVER);

    header(x0, 506, "2", "Copertine (facoltativo)");
    text_fit(body, x0 + 2, 548, fw - 200, "Le tue immagini: foto o scansioni delle tue copie (copertina, retro, disco).", SILVER);
    if (button(x0 + fw - 180, 542, 180, 32, "Le mie immagini...", edit, 0)) { if (covers_dir[0]) covers_dir[0] = 0; else pick(covers_dir, sizeof covers_dir, K_DIR, "Le mie immagini..."); }
    if (covers_dir[0]) text_fit(small, x0 + 2, 580, fw, covers_dir, OKC); else text_fit(small, x0 + 2, 580, fw, "Le immagini nella cartella scelta vanno in artwork (nomi con front, back, disc).", GREY);

    header(x0, 614, "3", "Dove installare");
    field(x0, 652, fw - 150, 34, dest, "crea o scegli la cartella dove installare la collection");
    /* the folder chosen is the installation itself: no name is added to it */
    if (button(x0 + fw - 138, 652, 138, 34, dest[0] ? "Cambia..." : "Scegli...", edit, 0) && pick(p, sizeof p, K_DIR, "Dove installare"))
        snprintf(dest, sizeof dest, "%s", p);
    checkbox(x0, 696, "Collegamento sul desktop", &shortcut, edit);
    checkbox(x0, 726, "Elimina i file intermedi alla fine (libera spazio, la prossima build sara' piu' lenta)", &clean, edit);

    int by = H - 104;
    if (state == ST_EDIT) {
        double fg = free_gb(); char bm[1400]; snprintf(bm, sizeof bm, "%s" SEP "_build" SEP "msys64" SEP "usr" SEP "bin" SEP "bash.exe", dest);
#ifdef _WIN32
        double need = file_exists(bm) ? 1.5 : 4;
#else
        double need = 1.5;
#endif
        int space_ok = fg < 0 || fg >= need;
        if (!space_ok) { char m[400]; snprintf(m, sizeof m, "Spazio libero insufficiente: %.1f GB, ne servono circa %.0f. Scegli un altro disco o libera spazio.|Not enough free space: %.1f GB, about %.0f needed. Pick another drive or free some space.", fg, need, fg, need);
            text_wrap(small, x0, 764, fw, tr(m), ERRC, 19); }
        else if (dest[0] && folder_state() == 2)
            text_wrap(small, x0, 764, fw, "La cartella scelta non e' vuota: la collection si installa qui dentro, nelle cartelle Collection, Setup, _build, dumps e artwork.|The chosen folder is not empty: the collection installs inside it, in the folders Collection, Setup, _build, dumps and artwork.", SILVER, 19);
        else text_wrap(small, x0, 764, fw, "La prima installazione scarica gli strumenti (circa 3 GB) e ricompila i giochi: dai 30 ai 60 minuti, a seconda del PC. Puoi installare anche un solo gioco e aggiungere l'altro rilanciando il setup.", GREY, 19);
        int any = (ps1.ok || (gba.ok && bios.ok)) && space_ok;
        if (button(W / 2 - 160, H - 92, 320, 60, existing_install() ? "AGGIORNA" : "INSTALLA", any && dest[0], 1)) {
            start_timing(); state = ST_RUN; progress = 0; fail_msg[0] = 0; logc = 0; SDL_DetachThread(SDL_CreateThread(install_thread, "install", NULL));
        }
    } else {
        SDL_LockMutex(mtx); int st = state, k = step_k, n = step_n; char line[700], stx[320];
        float pr = st == ST_RUN ? time_progress() : st == ST_DONE ? 1 : time_progress();
        double eta = st == ST_RUN ? eta_seconds() : -1, el = now_s() - t_install0;
        snprintf(stx, sizeof stx, "%s", step_text);
        if (st == ST_FAIL) snprintf(line, sizeof line, "%s", fail_msg);
        else {   /* the log lives in Dettagli; here only the time */
            int es = (int)el; char tm[32]; snprintf(tm, sizeof tm, "%d:%02d", es / 60, es % 60);
            if (el < 45 || eta < 0) snprintf(line, sizeof line, "Trascorsi %s|Elapsed %s", tm, tm);
            else if (eta < 60) snprintf(line, sizeof line, "Trascorsi %s - meno di un minuto alla fine|Elapsed %s - less than a minute left", tm, tm);
            else { int mn = (int)((eta + 59) / 60); snprintf(line, sizeof line, "Trascorsi %s - circa %d minut%s alla fine|Elapsed %s - about %d minute%s left", tm, mn, mn == 1 ? "o" : "i", tm, mn, mn == 1 ? "" : "s"); }
        }
        char lines[LOGN][300]; int lc = logc; for (int i = 0; i < LOGN; i++) snprintf(lines[i], 300, "%s", loglines[i]); SDL_UnlockMutex(mtx);
        if (show_log) {
            fill(x0, 160, fw, by - 176, (SDL_Color){ 4, 4, 6, 245 }); frame(x0, 160, fw, by - 176, GREY, 1);
            int first = lc > LOGN ? lc - LOGN : 0;
            for (int i = first, row = 0; i < lc; i++, row++) text_fit(small, x0 + 10, 170 + row * 21, fw - 20, lines[i % LOGN], SILVER);
        }
        char hdr[400]; snprintf(hdr, sizeof hdr, "%s %d/%d: %s", tr("Fase"), k, n, tr(stx));
        if (st == ST_RUN) text_fit(lab, x0, by - 30, fw, hdr, WHITE);
        fill(x0, by, fw, 14, (SDL_Color){ 6, 6, 9, 255 });
        fill(x0, by, (int)(fw * pr), 14, st == ST_FAIL ? RED_D : RED);
        frame(x0, by, fw, 14, GREY, 1);
        if (st == ST_DONE) text_wrap(body, x0, by + 24, fw - 490, "Installazione completata. I giochi sono stati ricompilati dai tuoi file: il pacchetto non ne contiene.", OKC, 21);
        else text_wrap(small, x0, by + 24, fw - (st == ST_RUN ? 170 : 330), tr(line), st == ST_FAIL ? ERRC : SILVER, 19);
        if (button(W - 50 - (st == ST_RUN ? 150 : st == ST_DONE ? 470 : 310), by + 24, 150, 40, "Dettagli", 1, 0)) show_log = !show_log;
        if (st == ST_DONE) {
            if (button(W - 50 - 310, by + 24, 150, 44, "Gioca", 1, 0)) { play(); quit = 1; }
            if (button(W - 50 - 150, by + 24, 150, 44, "Chiudi", 1, 0)) quit = 1;
        } else if (st == ST_FAIL) { if (button(W - 50 - 150, by + 24, 150, 44, "Indietro", 1, 0)) state = ST_EDIT; }
    }
    return quit;
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    { char *bp = SDL_GetBasePath(); snprintf(here, sizeof here, "%s", bp ? bp : "./"); if (bp) SDL_free(bp); }
    dest[0] = 0;   /* no default: the player creates or picks the folder */
    win = SDL_CreateWindow("Gekido Collection - Setup", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, 0);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);
    mtx = SDL_CreateMutex();
    make_background(W, H);
    { int w, h, n; unsigned char *px = stbi_load_from_memory(art_logo, (int)art_logo_size, &w, &h, &n, 4);
      if (px) { logo_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h); SDL_UpdateTexture(logo_tex, NULL, px, w * 4);
                SDL_SetTextureBlendMode(logo_tex, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(logo_tex, SDL_ScaleModeBest); logo_w = w; logo_h = h; stbi_image_free(px); }
      px = stbi_load_from_memory(art_icon, (int)art_icon_size, &w, &h, &n, 4);
      if (px) { SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(px, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32); if (sf) { SDL_SetWindowIcon(win, sf); SDL_FreeSurface(sf); } stbi_image_free(px); } }
    ui_lang = getenv("GKC_SETUP_LANG") ? atoi(getenv("GKC_SETUP_LANG")) : lang_default();
    if (getenv("GKC_SETUP_PS1")) set_ps1(getenv("GKC_SETUP_PS1"));
    if (getenv("GKC_SETUP_GBA")) set_gba(getenv("GKC_SETUP_GBA"));
    if (getenv("GKC_SETUP_BIOS")) set_bios(getenv("GKC_SETUP_BIOS"));
    if (getenv("GKC_SETUP_DLBIOS")) download_bios();
    if (getenv("GKC_SETUP_DEST")) snprintf(dest, sizeof dest, "%s", getenv("GKC_SETUP_DEST"));
    else {   /* started from <install>/Setup */
        char p[1200]; snprintf(p, sizeof p, "%s", here); size_t l = strlen(p); if (l && (p[l - 1] == '/' || p[l - 1] == '\\')) p[--l] = 0;
        char *c = strrchr(p, SEP[0]);
        if (c && !strcmp(c + 1, "Setup")) { *c = 0; char m[1400]; snprintf(m, sizeof m, "%s" SEP "_build" SEP "build_all.sh", p); if (file_exists(m)) snprintf(dest, sizeof dest, "%s", p); }
    }
    {   /* the copies the last installation made of the user's files */
        char p[1400];
        snprintf(p, sizeof p, "%s" SEP "dumps" SEP "gba" SEP "gekido_advance_eur.gba", dest); if (!gba.path[0] && file_exists(p)) set_gba(p);
        snprintf(p, sizeof p, "%s" SEP "dumps" SEP "gba" SEP "gba_bios.bin", dest); if (!bios.path[0] && file_exists(p)) set_bios(p);
        if (!ps1.path[0]) { snprintf(p, sizeof p, "%s" SEP "dumps" SEP "ps1", dest); char cue[1400];
            if (find_cue(p, cue, sizeof cue)) set_ps1(cue); }
    }
    int autorun = getenv("GKC_SETUP_AUTO") != NULL, frames = 0, run = 1;
    while (run) {
        SDL_Event e; clicked = 0;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { if (state != ST_RUN) run = 0; }
            else if (e.type == SDL_MOUSEMOTION) { mx = e.motion.x; my = e.motion.y; }
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) { mx = e.button.x; my = e.button.y; clicked = 1; }
            else if (e.type == SDL_DROPFILE) { if (state == ST_EDIT) drop(e.drop.file); SDL_free(e.drop.file); }
        }
        SDL_LockMutex(mtx); int ps1busy = ps1.busy; SDL_UnlockMutex(mtx);
        if (autorun && state == ST_EDIT && !ps1busy && (ps1.ok || (gba.ok && bios.ok))) { start_timing(); state = ST_RUN; SDL_DetachThread(SDL_CreateThread(install_thread, "install", NULL)); }
        if (draw()) run = 0;
        frames++;
        const char *shot = getenv("GKC_SETUP_SHOT");
        if (shot && ((!autorun && frames == (getenv("GKC_SETUP_SHOT_FRAME") ? atoi(getenv("GKC_SETUP_SHOT_FRAME")) : 40)) || (autorun && (state == ST_DONE || state == ST_FAIL)))) {
            SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
            SDL_SaveBMP(s, shot); SDL_FreeSurface(s); run = 0;
        }
        SDL_RenderPresent(ren);
        SDL_Delay(state == ST_RUN ? 30 : 15);
    }
    SDL_Quit();
    return 0;
}

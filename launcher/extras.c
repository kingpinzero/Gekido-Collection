/* extras.c - the omake of the Gekido Collection: Storia, Galleria, Jukebox.
 * Included by launcher.c (one translation unit). Nothing here holds game
 * content: the history is our own text (Collection/extras/history), the
 * gallery shows the pictures in <install>/artwork, and the jukebox plays the
 * CD audio tracks straight from the user's disc copy in <install>/dumps/ps1. */

enum { V_MAIN, V_GALLERY, V_JUKEBOX, V_HISTORY };
static int view = V_MAIN, wheel_y;

static void view_header(const char *title)
{
    if (logo_tex) { int lh = 84, lw = logo_w * lh / logo_h; SDL_Rect r = { W - 60 - lw, 22, lw, lh }; SDL_RenderCopy(ren, logo_tex, NULL, &r); }
    font_t *t = font(font_title, 46); fill(60, 44, 8, 40, RED); text(t, 80, 36, title, WHITE);
    text(font(font_body, 15), 82, 92, "Esc / B: indietro|Esc / B: back", GREY);
}
static int back_button(void)
{
    int act = focus_item(60, H - 78, 160, 42, 700, 1); ui_hot = focus_id == 700;
    return button(60, H - 78, 160, 42, "Indietro|Back", 1, 0) || act;
}

/* ================================================================ Storia */
typedef struct { char part[120], title[160]; char *body; } page_t;
static page_t pages[64]; static int npages = -1, hist_lang = -1, page_sel, hist_scroll;
static char *hist_data;
static void load_history(void)
{
    if (hist_lang == ui_lang && npages >= 0) return;
    free(hist_data); hist_data = NULL; npages = 0; hist_lang = ui_lang; page_sel = 0; hist_scroll = 0;
    char p[1400]; snprintf(p, sizeof p, "%sextras" SEP "history" SEP "%s.txt", base, ui_lang ? "en" : "it");
    hist_data = slurp(p, NULL); if (!hist_data) return;
    char part[120] = "";
    for (char *l = hist_data; *l; ) {
        char *nl = strchr(l, '\n'), *next = nl ? nl + 1 : l + strlen(l);
        int len = (int)(nl ? nl - l : (long)strlen(l)); if (len && l[len - 1] == '\r') len--;
        if (len > 2 && l[0] == '#') {
            int sub = l[1] == '#'; const char *t = l + (sub ? 3 : 2); int tl = len - (sub ? 3 : 2);
            if (!sub) snprintf(part, sizeof part, "%.*s", tl, t);
            /* a "#" heading is a page only when text follows it (Fonti) */
            const char *peek = next; while (*peek == '\n' || *peek == '\r') peek++;
            if ((sub || *peek != '#') && npages < 64) {
                page_t *pg = &pages[npages++]; snprintf(pg->part, sizeof pg->part, "%s", part);
                snprintf(pg->title, sizeof pg->title, "%.*s", tl, t); pg->body = next;
            }
        }
        l = next;
    }
}
static void draw_history(void)
{
    load_history();
    view_header("Storia|History");
    int lx = 60, ly = 130, lw = 330, rx = 420, ry = 130, rw = W - rx - 60, rh = H - ry - 110;
    if (npages <= 0) { text(font(font_body, 18), rx, ry, "Testi non trovati: rilancia il setup.|Texts not found: run the setup again.", ERRC); if (back_button()) view = V_MAIN; return; }
    if (nav_dy) { page_sel = (page_sel + nav_dy + npages) % npages; hist_scroll = 0; nav_dy = 0; }
    if (nav_dx) { page_sel = (page_sel + nav_dx + npages) % npages; hist_scroll = 0; nav_dx = 0; }
    /* left: the chapters */
    fill(lx, ly, lw, rh, (SDL_Color){ 10, 10, 13, 225 }); frame(lx, ly, lw, rh, (SDL_Color){ 60, 60, 68, 255 }, 1);
    font_t *ps = font(font_semi, 15), *pt = font(font_body, 16);
    int rowpage[96], nrow = 0, selrow = 0;   /* -1 - i: part header before page i */
    for (int i = 0; i < npages && nrow < 94; i++) {
        if (i == 0 || strcmp(pages[i].part, pages[i - 1].part)) rowpage[nrow++] = -1 - i;
        if (i == page_sel) selrow = nrow;
        rowpage[nrow++] = i;
    }
    int vis = (rh - 20) / 24, first = selrow - vis + 2; if (first < 0) first = 0;
    for (int r = first, y = ly + 10; r < nrow && r < first + vis; r++, y += 24) {
        int i = rowpage[r];
        if (i < 0) { text_fit(ps, lx + 14, y + 2, lw - 28, pages[-1 - i].part, RED); continue; }
        int sel = i == page_sel;
        if (sel) fill(lx + 6, y - 2, lw - 12, 24, PANEL_H);
        if (hit(lx + 6, y - 2, lw - 12, 24) && clicked) { page_sel = i; hist_scroll = 0; }
        text_fit(pt, lx + 24, y, lw - 40, pages[i].title, sel ? WHITE : SILVER);
    }
    /* right: the page */
    fill(rx, ry, rw, rh, (SDL_Color){ 10, 10, 13, 225 }); frame(rx, ry, rw, rh, RED_D, 1);
    page_t *pg = &pages[page_sel];
    text_fit(font(font_body, 15), rx + 28, ry + 18, rw - 56, pg->part, GREY);
    text_fit(font(font_title, 32), rx + 28, ry + 38, rw - 56, pg->title, WHITE);
    fill(rx + 28, ry + 80, 70, 3, RED);
    SDL_Rect clip = { rx + 1, ry + 92, rw - 2, rh - 100 }; SDL_RenderSetClipRect(ren, &clip);
    if (hit(rx, ry, rw, rh) && wheel_y) { hist_scroll -= wheel_y * 40; wheel_y = 0; }
    if (hist_scroll < 0) hist_scroll = 0;
    font_t *bf = font(font_body, 18); int ty = ry + 100 - hist_scroll, tw = rw - 56;
    if (pg->body) for (const char *l = pg->body; l; ) {
        const char *nl = strchr(l, '\n'); char line[1600]; snprintf(line, sizeof line, "%.*s", (int)(nl ? nl - l : (long)strlen(l)), l);
        size_t n = strlen(line); if (n && line[n - 1] == '\r') line[--n] = 0;
        if (!strncmp(line, "#", 1)) break;
        if (!line[0]) ty += 10;
        else if (!strncmp(line, "- ", 2)) { fill(rx + 32, ty + 10, 6, 6, RED); ty += 26 * text_wrap(bf, rx + 48, ty, tw - 20, line + 2, SILVER, 26) + 4; }
        else ty += 26 * text_wrap(bf, rx + 28, ty, tw, line, SILVER, 26) + 12;
        if (!nl) break; l = nl + 1;
    }
    int content = ty + hist_scroll - (ry + 100), room = rh - 110;
    if (hist_scroll > content - room) hist_scroll = content - room > 0 ? content - room : 0;
    SDL_RenderSetClipRect(ren, NULL);
    if (content > room) text(font(font_body, 14), rx + rw - 200, ry + rh - 22, "rotellina: scorri|wheel: scroll", GREY);
    char pn[40]; snprintf(pn, sizeof pn, "%d / %d", page_sel + 1, npages); text(font(font_body, 15), rx + rw - 70, ry + 22, pn, GREY);
    if (back_button()) view = V_MAIN;
}

/* ================================================================ Galleria */
typedef struct { char path[1500], label[200]; SDL_Texture *tex; int w, h, tried; } pic_t;
static pic_t pics[96]; static int npics = -1, pic_sel, pic_full;
static void scan_gallery(void)
{
    if (npics >= 0) return;
    npics = 0;
    static const char *dirs[2][2] = { { "SLES-01241", "Gekido: Urban Fighters" }, { "AGEP", "Gekido Advance" } };
    for (int d = 0; d < 2; d++) {
        char dir[1400]; snprintf(dir, sizeof dir, "%s" SEP "artwork" SEP "%s", install_root, dirs[d][0]);
        static char names[96][260]; int n = list_dir(dir, names, 96);
        /* sorted by name: front, back, disc... stay together */
        for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (strcmp(names[j], names[i]) < 0) { char t[260]; memcpy(t, names[i], 260); memcpy(names[i], names[j], 260); memcpy(names[j], t, 260); }
        for (int i = 0; i < n && npics < 96; i++) {
            if (!(ends_with(names[i], ".png") || ends_with(names[i], ".jpg") || ends_with(names[i], ".jpeg"))) continue;
            pic_t *p = &pics[npics++]; memset(p, 0, sizeof *p);
            snprintf(p->path, sizeof p->path, "%s" SEP "%s", dir, names[i]);
            char nm[260]; snprintf(nm, sizeof nm, "%s", names[i]); char *dot = strrchr(nm, '.'); if (dot) *dot = 0;
            for (char *c = nm; *c; c++) if (*c == '_' || *c == '-') *c = ' ';
            /* the setup's own names read as words; the user's keep theirs */
            const char *kind = contains_ci(nm, "front") ? "Copertina|Cover" : contains_ci(nm, "back") ? "Retro|Back" :
                               contains_ci(nm, "title") ? "Schermata del titolo|Title screen" : contains_ci(nm, "snap") ? "In gioco|In game" :
                               contains_ci(nm, "disc") ? "Disco|Disc" : NULL;
            if (kind && contains_ci(nm, "libretro")) { const char *bar = strchr(kind, '|');
                snprintf(p->label, sizeof p->label, "%s - %.*s|%s - %s", dirs[d][1], (int)(bar - kind), kind, dirs[d][1], bar + 1); }
            else snprintf(p->label, sizeof p->label, "%s - %s", dirs[d][1], nm);
        }
    }
}
static int gallery_ready(void) { scan_gallery(); return npics > 0; }
static SDL_Texture *pic_tex(pic_t *p)
{
    if (!p->tried) { p->tried = 1; p->tex = load_texture(p->path, &p->w, &p->h); }
    return p->tex;
}
static void fit_draw(SDL_Texture *t, int tw, int th, int x, int y, int w, int h)
{
    float s = fminf((float)w / tw, (float)h / th); int dw = (int)(tw * s), dh = (int)(th * s);
    SDL_Rect r = { x + (w - dw) / 2, y + (h - dh) / 2, dw, dh }; SDL_RenderCopy(ren, t, NULL, &r);
}
static void draw_gallery(void)
{
    scan_gallery();
    view_header("Galleria|Gallery");
    if (npics <= 0) { text(font(font_body, 18), 80, 140, "Nessuna immagine in artwork: aggiungine con il setup.|No pictures in artwork: add some with the setup.", ERRC); if (back_button()) view = V_MAIN; return; }
    if (pic_full) {
        pic_t *p = &pics[pic_sel];
        if (nav_dx) { pic_sel = (pic_sel + nav_dx + npics) % npics; nav_dx = 0; }
        fill(60, 120, W - 120, H - 210, (SDL_Color){ 4, 4, 6, 240 }); frame(60, 120, W - 120, H - 210, RED_D, 1);
        if (pic_tex(p)) fit_draw(p->tex, p->w, p->h, 80, 130, W - 160, H - 250);
        text_fit(font(font_semi, 18), 260, H - 70, W - 520, pics[pic_sel].label, SILVER);
        char pn[40]; snprintf(pn, sizeof pn, "%d / %d", pic_sel + 1, npics); text(font(font_body, 16), W - 150, H - 68, pn, GREY);
        if (nav_ok || (clicked && hit(60, 120, W - 120, H - 210))) { pic_full = 0; nav_ok = 0; clicked = 0; }
        if (back_button()) pic_full = 0;
        return;
    }
    const int cols = 5, cw = 210, chh = 230, gx = (W - cols * cw - (cols - 1) * 20) / 2, gy = 130;
    int rows_vis = 2;
    if (nav_dx) { pic_sel += nav_dx; nav_dx = 0; } if (nav_dy) { pic_sel += nav_dy * cols; nav_dy = 0; }
    if (pic_sel < 0) pic_sel = 0; if (pic_sel >= npics) pic_sel = npics - 1;
    int first_row = pic_sel / cols - (rows_vis - 1); if (first_row < 0) first_row = 0;
    for (int i = first_row * cols; i < npics && i < (first_row + rows_vis) * cols; i++) {
        int c = i % cols, r = i / cols - first_row, x = gx + c * (cw + 20), y = gy + r * (chh + 20);
        int sel = i == pic_sel;
        fill(x, y, cw, chh, (SDL_Color){ 10, 10, 13, 230 }); frame(x, y, cw, chh, sel ? RED : (SDL_Color){ 60, 60, 68, 255 }, sel ? 2 : 1);
        if (pic_tex(&pics[i])) fit_draw(pics[i].tex, pics[i].w, pics[i].h, x + 10, y + 10, cw - 20, chh - 50);
        text_fit(font(font_body, 13), x + 10, y + chh - 32, cw - 20, pics[i].label, sel ? WHITE : GREY);
        if (hit(x, y, cw, chh) && mouse_moved) pic_sel = i;
        if (hit(x, y, cw, chh) && clicked) { pic_sel = i; pic_full = 1; clicked = 0; }
    }
    if (nav_ok) { pic_full = 1; nav_ok = 0; }
    text(font(font_body, 15), gx, H - 120, "Invio / A: ingrandisci   Frecce: scegli|Enter / A: enlarge   Arrows: choose", GREY);
    if (back_button()) view = V_MAIN;
}

/* ================================================================ Jukebox */
typedef struct { char path[1500]; long long start, len; int num; } track_t;
static track_t tracks[99]; static int ntracks = -1, track_sel, track_play = -1, track_paused;
static SDL_AudioDeviceID audio_dev; static SDL_RWops *audio_rw; static long long audio_pos;
static SDL_mutex *audio_mtx;
static int find_cue_file(const char *dir, char *out, size_t n)
{
    static char names[64][260]; int c = list_dir(dir, names, 64);
    for (int i = 0; i < c; i++) if (ends_with(names[i], ".cue")) { snprintf(out, n, "%s" SEP "%s", dir, names[i]); return 1; }
    return 0;
}
/* the audio tracks of the cue: one .bin per track (Redump), from INDEX 01 */
static void scan_tracks(void)
{
    if (ntracks >= 0) return;
    ntracks = 0;
    char dir[1400], cue[1700]; snprintf(dir, sizeof dir, "%s" SEP "dumps" SEP "ps1", install_root);
    if (!find_cue_file(dir, cue, sizeof cue)) return;
    char *b = slurp(cue, NULL); if (!b) return;
    char file[1500] = ""; int num = 0, audio = 0;
    for (char *l = strtok(b, "\r\n"); l; l = strtok(NULL, "\r\n")) {
        while (*l == ' ' || *l == '\t') l++;
        if (!strncmp(l, "FILE ", 5)) { char *q = strchr(l, '"'), *e = q ? strchr(q + 1, '"') : NULL; if (q && e) snprintf(file, sizeof file, "%s" SEP "%.*s", dir, (int)(e - q - 1), q + 1); }
        else if (!strncmp(l, "TRACK ", 6)) { num = atoi(l + 6); audio = strstr(l, "AUDIO") != NULL; }
        else if (!strncmp(l, "INDEX 01 ", 9) && audio && ntracks < 99) {
            int m = 0, s = 0, f = 0; sscanf(l + 9, "%d:%d:%d", &m, &s, &f);
            SDL_RWops *rw = SDL_RWFromFile(file, "rb"); if (!rw) continue;
            long long size = SDL_RWsize(rw); SDL_RWclose(rw);
            long long st = ((long long)m * 60 * 75 + s * 75 + f) * 2352;
            if (size <= st) continue;
            track_t *t = &tracks[ntracks++]; snprintf(t->path, sizeof t->path, "%s", file); t->start = st; t->len = size - st; t->num = num;
        }
    }
    free(b);
}
static int jukebox_ready(void) { scan_tracks(); return ntracks > 0; }
static void SDLCALL audio_cb(void *u, Uint8 *out, int n)
{
    (void)u; memset(out, 0, (size_t)n);
    SDL_LockMutex(audio_mtx);
    if (audio_rw && track_play >= 0) {
        track_t *t = &tracks[track_play];
        long long left = t->len - audio_pos; int want = n < left ? n : (int)left;
        if (want > 0) { size_t got = SDL_RWread(audio_rw, out, 1, (size_t)want); audio_pos += (long long)got; }
        if (audio_pos >= t->len) { SDL_RWclose(audio_rw); audio_rw = NULL; audio_pos = -1; }   /* -1: the main loop moves on */
    }
    SDL_UnlockMutex(audio_mtx);
}
static void play_track(int i)
{
    if (!audio_mtx) audio_mtx = SDL_CreateMutex();
    if (!audio_dev) {
        SDL_InitSubSystem(SDL_INIT_AUDIO);
        SDL_AudioSpec want = { 0 }, have; want.freq = 44100; want.format = AUDIO_S16LSB; want.channels = 2; want.samples = 4096; want.callback = audio_cb;
        audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (!audio_dev) return;
    }
    SDL_LockMutex(audio_mtx);
    if (audio_rw) { SDL_RWclose(audio_rw); audio_rw = NULL; }
    track_play = -1;
    if (i >= 0 && i < ntracks) {
        audio_rw = SDL_RWFromFile(tracks[i].path, "rb");
        if (audio_rw) { SDL_RWseek(audio_rw, tracks[i].start, RW_SEEK_SET); audio_pos = 0; track_play = i; }
    }
    SDL_UnlockMutex(audio_mtx);
    track_paused = 0; SDL_PauseAudioDevice(audio_dev, track_play < 0);
}
static void stop_music(void) { if (audio_dev) { play_track(-1); SDL_PauseAudioDevice(audio_dev, 1); } }
static void jukebox_tick(void)   /* end of a track: the next one */
{
    if (!audio_mtx) return;
    SDL_LockMutex(audio_mtx); int ended = audio_pos < 0 && track_play >= 0; int cur = track_play; SDL_UnlockMutex(audio_mtx);
    if (ended) play_track(cur + 1 < ntracks ? cur + 1 : -1);
}
static void tm(long long bytes, char *o, size_t n) { long long s = bytes / 176400; snprintf(o, n, "%lld:%02lld", s / 60, s % 60); }
static void draw_jukebox(void)
{
    scan_tracks();
    view_header("Jukebox");
    if (ntracks <= 0) { text(font(font_body, 18), 80, 140, "Tracce audio non trovate: serve il disco PS1 installato con il setup.|Audio tracks not found: the PS1 disc installed by the setup is needed.", ERRC); if (back_button()) view = V_MAIN; return; }
    if (nav_dy) { track_sel = (track_sel + nav_dy + ntracks) % ntracks; nav_dy = 0; }
    int lx = 60, ly = 130, lw = 560, row = 48;
    text(font(font_semi, 16), lx, ly - 2, "Gekido: Urban Fighters - tracce audio del disco|Gekido: Urban Fighters - the disc's audio tracks", RED);
    for (int i = 0; i < ntracks; i++) {
        int y = ly + 28 + i * row, sel = i == track_sel, pl = i == track_play;
        fill(lx, y, lw, row - 8, sel ? PANEL_H : (SDL_Color){ 12, 12, 15, 230 }); frame(lx, y, lw, row - 8, sel ? RED : (SDL_Color){ 50, 50, 58, 255 }, 1);
        char name[80], len[20]; snprintf(name, sizeof name, "Traccia %d|Track %d", tracks[i].num, tracks[i].num); tm(tracks[i].len, len, sizeof len);
        if (pl) fill(lx + 14, y + 12, 8, 16, track_paused ? GREY : RED);
        text(font(font_semi, 19), lx + 36, y + 9, name, pl ? WHITE : SILVER);
        text(font(font_body, 17), lx + lw - 70, y + 10, len, GREY);
        if (hit(lx, y, lw, row - 8) && mouse_moved) track_sel = i;
        if (hit(lx, y, lw, row - 8) && clicked) { track_sel = i; nav_ok = 1; clicked = 0; }
    }
    if (nav_ok) {   /* Enter / A: play, or pause the one playing */
        nav_ok = 0;
        if (track_sel == track_play) { track_paused = !track_paused; SDL_PauseAudioDevice(audio_dev, track_paused); }
        else play_track(track_sel);
    }
    /* right: now playing */
    int rx = 660, ry = 158, rw = W - rx - 60, rh = 300;
    fill(rx, ry, rw, rh, (SDL_Color){ 10, 10, 13, 225 }); frame(rx, ry, rw, rh, RED_D, 1);
    font_t *big = font(font_title, 34);
    if (track_play >= 0) {
        SDL_LockMutex(audio_mtx); long long pos = audio_pos < 0 ? tracks[track_play].len : audio_pos; SDL_UnlockMutex(audio_mtx);
        char nm[80], a[20], b2[20]; snprintf(nm, sizeof nm, "Traccia %d|Track %d", tracks[track_play].num, tracks[track_play].num);
        text(font(font_body, 15), rx + 28, ry + 24, track_paused ? "In pausa|Paused" : "In riproduzione|Now playing", GREY);
        text(big, rx + 28, ry + 46, nm, WHITE);
        int bx = rx + 28, bw = rw - 56, byy = ry + 120;
        fill(bx, byy, bw, 10, (SDL_Color){ 6, 6, 9, 255 }); fill(bx, byy, (int)(bw * (double)pos / tracks[track_play].len), 10, RED); frame(bx, byy, bw, 10, GREY, 1);
        tm(pos, a, sizeof a); tm(tracks[track_play].len, b2, sizeof b2); text(font(font_body, 15), bx, byy + 18, a, SILVER); text(font(font_body, 15), bx + bw - 40, byy + 18, b2, SILVER);
        int act = focus_item(rx + 28, ry + rh - 70, 150, 42, 710, 1); ui_hot = focus_id == 710;
        if (button(rx + 28, ry + rh - 70, 150, 42, track_paused ? "Riprendi|Resume" : "Pausa|Pause", 1, 0) || act) { track_paused = !track_paused; SDL_PauseAudioDevice(audio_dev, track_paused); }
        act = focus_item(rx + 194, ry + rh - 70, 150, 42, 711, 1); ui_hot = focus_id == 711;
        if (button(rx + 194, ry + rh - 70, 150, 42, "Stop", 1, 0) || act) stop_music();
    } else {
        text(big, rx + 28, ry + 46, "Silenzio|Silence", GREY);
        text_wrap(font(font_body, 17), rx + 28, ry + 100, rw - 56, "Scegli una traccia e premi Invio / A. La musica continua anche nelle altre schermate della collection e si ferma quando parte un gioco.|Pick a track and press Enter / A. The music keeps playing in the other screens of the collection and stops when a game starts.", SILVER, 24);
    }
    text(font(font_body, 15), lx, H - 120, "Frecce: scegli   Invio / A: riproduci o metti in pausa|Arrows: choose   Enter / A: play or pause", GREY);
    if (back_button()) view = V_MAIN;
}

static void draw_extra(void)
{
    SDL_RenderCopy(ren, bg, NULL, NULL);
    frame(10, 10, W - 20, H - 20, RED_D, 2);
    if (view == V_HISTORY) draw_history();
    else if (view == V_GALLERY) draw_gallery();
    else if (view == V_JUKEBOX) draw_jukebox();
}

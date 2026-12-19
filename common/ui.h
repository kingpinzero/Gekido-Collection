/* ui.h - shared look of the Gekido Collection setup and launcher (theme 激怒:
 * black, brush red, silver). Header-only: include once, after defining
 * ren, tr(), font_title/font_body/font_semi. */
#ifndef GKC_UI_H
#define GKC_UI_H
/* ---------------------------------------------------------------- font */
typedef struct { SDL_Texture *tex; stbtt_bakedchar ch[224]; float size; int ascent; const unsigned char *ttf; } font_t;
static font_t fonts[40]; static int nfonts;
static font_t *font(const unsigned char *ttf, float size)
{
    for (int i = 0; i < nfonts; i++) if (fonts[i].size == size && fonts[i].ttf == ttf) return &fonts[i];
    if (nfonts == 40) return &fonts[0];
    font_t *f = &fonts[nfonts++];
    unsigned char *bmp = calloc(1, 1024 * 1024);
    stbtt_BakeFontBitmap(ttf, 0, size, bmp, 1024, 1024, 32, 224, f->ch);
    stbtt_fontinfo fi; stbtt_InitFont(&fi, ttf, 0);
    int a, d, g; stbtt_GetFontVMetrics(&fi, &a, &d, &g);
    f->ascent = (int)(a * stbtt_ScaleForPixelHeight(&fi, size));
    uint32_t *rgba = malloc(1024 * 1024 * 4);
    for (int i = 0; i < 1024 * 1024; i++) rgba[i] = 0x00ffffffu | (uint32_t)bmp[i] << 24;
    f->tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1024, 1024);
    SDL_UpdateTexture(f->tex, NULL, rgba, 1024 * 4); SDL_SetTextureBlendMode(f->tex, SDL_BLENDMODE_BLEND);
    f->size = size; f->ttf = ttf; free(bmp); free(rgba);
    return f;
}
static int next_cp(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s; int c = *p++;
    if (c >= 0xc0 && c < 0xe0 && (*p & 0xc0) == 0x80) c = (c & 0x1f) << 6 | (*p++ & 0x3f);
    else if (c >= 0xe0) { c = '?'; while ((*p & 0xc0) == 0x80) p++; }
    *s = (const char *)p; return c;
}
static float text_w(font_t *f, const char *s)
{
    s = tr(s); float x = 0, y = 0; stbtt_aligned_quad q;
    while (*s) { int c = next_cp(&s); if (c < 32 || c > 255) c = '?'; stbtt_GetBakedQuad(f->ch, 1024, 1024, c - 32, &x, &y, &q, 1); }
    return x;
}
static void text(font_t *f, float x, float y, const char *s, SDL_Color col)
{
    s = tr(s);
    SDL_SetTextureColorMod(f->tex, col.r, col.g, col.b); SDL_SetTextureAlphaMod(f->tex, col.a);
    float cx = x, cy = y + f->ascent;
    while (*s) {
        int c = next_cp(&s); if (c < 32 || c > 255) c = '?';
        stbtt_aligned_quad q; stbtt_GetBakedQuad(f->ch, 1024, 1024, c - 32, &cx, &cy, &q, 1);
        SDL_Rect src = { (int)(q.s0 * 1024), (int)(q.t0 * 1024), (int)((q.s1 - q.s0) * 1024 + 0.5f), (int)((q.t1 - q.t0) * 1024 + 0.5f) };
        SDL_Rect dst = { (int)q.x0, (int)q.y0, (int)(q.x1 - q.x0 + 0.5f), (int)(q.y1 - q.y0 + 0.5f) };
        SDL_RenderCopy(ren, f->tex, &src, &dst);
    }
}
static void text_fit(font_t *f, float x, float y, float w, const char *s, SDL_Color col)
{
    s = tr(s);
    if (text_w(f, s) <= w) { text(f, x, y, s, col); return; }
    char b[1200]; size_t n = strlen(s), keep = n;
    while (keep > 8) { keep -= 2; size_t h = keep / 3; snprintf(b, sizeof b, "%.*s...%s", (int)h, s, s + n - (keep - h)); if (text_w(f, b) <= w) break; }
    text(f, x, y, b, col);
}
static int text_wrap(font_t *f, float x, float y, float w, const char *s, SDL_Color col, float lh)
{
    s = tr(s); int lines = 0;
    char line[800] = ""; const char *p = s;
    while (*p) {
        const char *e = p; while (*e && *e != ' ') e++;
        char trial[900]; snprintf(trial, sizeof trial, "%s%s%.*s", line, line[0] ? " " : "", (int)(e - p), p);
        if (line[0] && text_w(f, trial) > w) { text(f, x, y, line, col); y += lh; lines++; snprintf(line, sizeof line, "%.*s", (int)(e - p), p); }
        else snprintf(line, sizeof line, "%s", trial);
        p = *e ? e + 1 : e;
    }
    if (line[0]) { text(f, x, y, line, col); lines++; }
    return lines;
}

/* ---------------------------------------------------------------- tema 激怒: nero, rosso pennello, argento */
static const SDL_Color RED = { 205, 32, 38, 255 }, RED_D = { 110, 22, 26, 255 }, WHITE = { 238, 238, 242, 255 },
    SILVER = { 186, 190, 198, 255 }, GREY = { 120, 124, 134, 255 }, OKC = { 140, 220, 150, 255 }, ERRC = { 255, 110, 100, 255 },
    PANEL = { 16, 16, 20, 235 }, PANEL_H = { 40, 16, 20, 255 };
static void fill(int x, int y, int w, int h, SDL_Color c) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a); SDL_Rect r = { x, y, w, h }; SDL_RenderFillRect(ren, &r); }
static void frame(int x, int y, int w, int h, SDL_Color c, int t) { fill(x, y, w, t, c); fill(x, y + h - t, w, t, c); fill(x, y, t, h, c); fill(x + w - t, y, t, h, c); }

/* sfondo: nero con vignetta, alone rosso dietro il logo, pennellate rosse ai bordi; procedurale */
static SDL_Texture *bg, *logo_tex; static int logo_w, logo_h;
static float hash2(int x, int y) { unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float)(h & 0xffff) / 65535.0f; }
static float vnoise(float x, float y)
{
    int xi = (int)x, yi = (int)y; float fx = x - xi, fy = y - yi;
    float a = hash2(xi, yi), b = hash2(xi + 1, yi), c = hash2(xi, yi + 1), d = hash2(xi + 1, yi + 1);
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static void make_background(int W, int H)
{
    uint32_t *px = malloc((size_t)W * H * 4);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float fx = (float)x / W, fy = (float)y / H;
        float v = 1.0f - 0.55f * ((fx - 0.5f) * (fx - 0.5f) * 1.6f + (fy - 0.45f) * (fy - 0.45f) * 1.2f);
        float r = 11 * v, g = 11 * v, b = 13 * v;
        float halo = 1.0f - ((fx - 0.5f) * (fx - 0.5f) * 3.0f + (fy - 0.11f) * (fy - 0.11f) * 18.0f); if (halo > 0) r += 70 * halo * halo, g += 6 * halo, b += 8 * halo;
        /* diagonal dry-brush stroke bottom-right */
        float t = (fx * 0.9f + fy * 0.5f) - 1.18f, stroke = 1.0f - fabsf(t) * 9.0f;
        if (stroke > 0) { float n = vnoise(x * 0.012f, y * 0.25f) * 0.7f + vnoise(x * 0.05f, y * 0.05f) * 0.3f; float k = stroke * (n > 0.42f ? 1.0f : 0.15f) * 0.22f; r += 190 * k; g += 26 * k; b += 30 * k; }
        float grain = hash2(x * 7, y * 13) * 4; r += grain; g += grain; b += grain;
        px[y * W + x] = 0xff000000u | (uint32_t)(r > 255 ? 255 : r) << 16 | (uint32_t)(g > 255 ? 255 : g) << 8 | (uint32_t)(b > 255 ? 255 : b);
    }
    bg = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, W, H);
    SDL_UpdateTexture(bg, NULL, px, W * 4); free(px);
}

/* ---------------------------------------------------------------- controlli */
static int mx, my, clicked;
static int hit(int x, int y, int w, int h) { return mx >= x && mx < x + w && my >= y && my < y + h; }
static int ui_hot;   /* set by a caller to draw the next button as highlighted (keyboard / pad focus) */
static int button(int x, int y, int w, int h, const char *label, int enabled, int big)
{
    int over = enabled && hit(x, y, w, h), hot = over || (enabled && ui_hot); ui_hot = 0;
    fill(x, y, w, h, hot ? (big ? (SDL_Color){ 120, 20, 26, 255 } : PANEL_H) : enabled ? (SDL_Color){ 22, 22, 28, 255 } : (SDL_Color){ 18, 18, 22, 255 });
    frame(x, y, w, h, enabled ? (big ? RED : SILVER) : GREY, big ? 2 : 1);
    if (big && enabled) fill(x + 8, y + h - 6, w - 16, 3, RED);
    font_t *f = big ? font(font_title, 34) : font(font_semi, 18);
    text(f, x + (w - text_w(f, label)) / 2, y + (h - f->size) / 2 - 1, label, enabled ? WHITE : GREY);
    return over && clicked;
}
static void field(int x, int y, int w, int h, const char *value, const char *placeholder)
{
    fill(x, y, w, h, (SDL_Color){ 6, 6, 9, 230 }); frame(x, y, w, h, (SDL_Color){ 70, 70, 80, 255 }, 1);
    font_t *f = font(font_body, 17);
    text_fit(f, x + 10, y + (h - 17) / 2 - 1, w - 20, value && value[0] ? value : placeholder, value && value[0] ? WHITE : GREY);
}
static int checkbox(int x, int y, const char *label, int *v, int enabled)
{
    font_t *f = font(font_body, 17);
    int w = 32 + (int)text_w(f, label), over = enabled && hit(x, y, w, 22);
    fill(x, y, 22, 22, (SDL_Color){ 6, 6, 9, 255 }); frame(x, y, 22, 22, enabled ? SILVER : GREY, 1);
    if (*v) fill(x + 5, y + 5, 12, 12, enabled ? RED : GREY);
    text(f, x + 32, y + 1, label, enabled ? (over ? WHITE : SILVER) : GREY);
    if (over && clicked) { *v = !*v; return 1; }
    return 0;
}
static void header(int x, int y, const char *num, const char *label)
{
    font_t *g = font(font_title, 28);
    fill(x, y + 4, 6, 24, RED);
    text(g, x + 16, y, num, RED); text(g, x + 40, y, label, WHITE);
}

#endif

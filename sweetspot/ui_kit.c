// SWEET SPOT — 新しい画面の部品（シーズンのハブなど。見た目は release/mock/Main.dc.html）
//   ・座標と大きさは HTML の値（1600×900 の画面）のまま書き、ウィンドウの大きさに合わせて全体を等倍で縮めて描く（UiBegin）
//   ・文字：Barlow Condensed（英字・数字）と Noto Sans JP（日本語）。SDF で読み込むので、どの大きさでも滑らか
//     大きさは CSS の font-size（px）で渡す。CSS の「文字の箱」（行の高さ normal）の上端に合わせて描く
//   ・角の丸い四角は DrawRectangleRounded。枠は「外側を枠の色・内側を地の色」で 2 回塗る（線がにじまない）
//   ・カーソルが乗った・選ばれたときの動き：0.18 秒で少し明るく・大きく（UiAnim）
#include "game.h"
#include "rlgl.h"
#include "ja_glyphs.h"
#include <string.h>

UiState gUi = { 1.0f, 0.0f, 0.0f };

// ---- フォント ----
typedef struct { const char *file; int base; float asc, desc; bool jp; } UiFontDef;
static const UiFontDef FD[UF_COUNT] = {   // asc・desc は hhea（単位は em）。CSS の文字の箱の高さ = asc + desc
    { "fonts/ui/NotoSansJP-Regular.ttf",      44, 1.160f, 0.288f, true },
    { "fonts/ui/NotoSansJP-Medium.ttf",       44, 1.160f, 0.288f, true },
    { "fonts/ui/NotoSansJP-Bold.ttf",         44, 1.160f, 0.288f, true },
    { "fonts/ui/BarlowCondensed-Medium.ttf",   64, 1.000f, 0.200f, false },
    { "fonts/ui/BarlowCondensed-SemiBold.ttf", 64, 1.000f, 0.200f, false },
    { "fonts/ui/BarlowCondensed-Bold.ttf",     72, 1.000f, 0.200f, false },
};
static Font gF[UF_COUNT];
static int gFontState = 0;   // 0 まだ、1 読めた、-1 読めなかった（ふつうの字で描く）
static Shader gSdf; static bool gSdfOk = false;

#if defined(PLATFORM_WEB)
static const char *SDF_FS =
    "#version 100\n#extension GL_OES_standard_derivatives : enable\nprecision mediump float;\n"
    "varying vec2 fragTexCoord; varying vec4 fragColor; uniform sampler2D texture0; uniform vec4 colDiffuse;\n"
    "void main() { float d = texture2D(texture0, fragTexCoord).a; float w = max(fwidth(d), 0.0001) * 0.75;\n"
    "  vec4 c = fragColor * colDiffuse; gl_FragColor = vec4(c.rgb, c.a * smoothstep(0.5 - w, 0.5 + w, d)); }\n";
#else
static const char *SDF_FS =
    "#version 330\nin vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; uniform vec4 colDiffuse; out vec4 finalColor;\n"
    "void main() { float d = texture(texture0, fragTexCoord).a; float w = max(fwidth(d), 0.0001) * 0.75;\n"
    "  vec4 c = fragColor * colDiffuse; finalColor = vec4(c.rgb, c.a * smoothstep(0.5 - w, 0.5 + w, d)); }\n";
#endif

static const char *FindUiFile(const char *rel)
{
    const char *c[3] = { rel, TextFormat("%s%s", GetApplicationDirectory(), rel), TextFormat("sweetspot/%s", rel) };
    static char out[1100];
    for (int i = 0; i < 3; i++) if (FileExists(c[i])) { snprintf(out, sizeof(out), "%s", c[i]); return out; }
    return NULL;
}

static bool LoadSdfFont(int id)
{
    const char *path = FindUiFile(FD[id].file);
    if (!path) { TraceLog(LOG_WARNING, "UI font not found: %s", FD[id].file); return false; }
    int size = 0; unsigned char *data = LoadFileData(path, &size);
    if (!data) return false;
    // 文字：ASCII ＋（日本語のフォントは）画面に出す日本語（ja_glyphs.h）
    int nJa = 0, *ja = FD[id].jp ? LoadCodepoints(JA_GLYPHS, &nJa) : NULL;
    int n = 95 + nJa;
    int *cps = (int *)MemAlloc(sizeof(int) * n);
    for (int i = 0; i < 95; i++) cps[i] = 32 + i;
    for (int i = 0; i < nJa; i++) cps[95 + i] = ja[i];
    if (ja) UnloadCodepoints(ja);
    Font f = { 0 };
    f.baseSize = FD[id].base;
#if RAYLIB_VERSION_MAJOR >= 6
    int got = 0;
    f.glyphs = LoadFontData(data, size, f.baseSize, cps, n, FONT_SDF, &got);
    f.glyphCount = got;
#else
    f.glyphs = LoadFontData(data, size, f.baseSize, cps, n, FONT_SDF);
    f.glyphCount = n;
#endif
    MemFree(cps);
    UnloadFileData(data);
    if (!f.glyphs || f.glyphCount <= 0) return false;
    Image atlas = GenImageFontAtlas(f.glyphs, &f.recs, f.glyphCount, f.baseSize, 0, 1);
    f.texture = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    gF[id] = f;
    return f.texture.id != 0;
}

bool UiFontsLoaded(void) { return gFontState != 0; }   // もう読み込んだか（読み込みには数秒かかるので、まだなら準備中の画面を出す）
// 1 つずつ読む（起動の準備中の画面で進み具合を出すため）。戻り値：読み終えた数（0〜UF_COUNT）
static int gFontNext = 0;
int UiFontsLoadStep(void)
{
    if (gFontState != 0) return UF_COUNT;
    if (gFontNext < UF_COUNT) {
        if (!LoadSdfFont(gFontNext)) { gFontState = -1; TraceLog(LOG_INFO, "UI: fonts missing (SDF)"); return UF_COUNT; }
        gFontNext++;
    }
    if (gFontNext >= UF_COUNT) {
        gSdf = LoadShaderFromMemory(NULL, SDF_FS);
        gSdfOk = gSdf.id > 0 && gSdf.id != rlGetShaderIdDefault();
        if (!gSdfOk) TraceLog(LOG_WARNING, "UI: SDF shader not available (text will be less smooth)");
        gFontState = 1;
        TraceLog(LOG_INFO, "UI: fonts ready (SDF)");
        return UF_COUNT;
    }
    return gFontNext;
}
void UiFontsDisable(void) { if (gFontState == 0) gFontState = -1; }   // スマホ版：メモリのため新しい字を読まない（前からの字で描く）
bool UiFontsReady(void)
{
    while (gFontState == 0) UiFontsLoadStep();
    return gFontState > 0;
}

// ---- 座標：HTML の 1600×900 → 画面 ----
void UiBegin(int W, int H, Color bg)
{
    gUi.s = fminf(W / 1600.0f, H / 900.0f);
    gUi.ox = (W - 1600.0f * gUi.s) * 0.5f;
    gUi.oy = (H - 900.0f * gUi.s) * 0.5f;
    gUi.tk = 1.0f; gUi.tcx = gUi.tcy = 0.0f;
    ClearBackground(bg);
    UiFontsReady();
}
void UiScaleOnly(int W, int H)   // 倍率だけ合わせる（背景は消さない：前からの画面の上に新しい字を描くとき）
{
    gUi.s = fminf(W / 1600.0f, H / 900.0f);
    gUi.ox = (W - 1600.0f * gUi.s) * 0.5f;
    gUi.oy = (H - 900.0f * gUi.s) * 0.5f;
    gUi.tk = 1.0f; gUi.tcx = gUi.tcy = 0.0f;
}
Rectangle UiR(float x, float y, float w, float h) { return (Rectangle){ gUi.ox + x * gUi.s, gUi.oy + y * gUi.s, w * gUi.s, h * gUi.s }; }
Vector2 UiMouse(void)   // マウスの位置（HTML の座標）
{
    Vector2 m = GetMousePosition();
    return (Vector2){ (m.x - gUi.ox) / gUi.s, (m.y - gUi.oy) / gUi.s };
}
bool UiOver(float x, float y, float w, float h) { Vector2 m = UiMouse(); return m.x >= x && m.x < x + w && m.y >= y && m.y < y + h; }

// 拡大（カードの動き）：中心 (cx, cy) を中心に k 倍。rlgl の行列で、描くものすべてにかかる
void UiPushScale(float cx, float cy, float k)
{
    Vector2 c = { gUi.ox + cx * gUi.s, gUi.oy + cy * gUi.s };
    rlDrawRenderBatchActive();
    rlPushMatrix();
    rlTranslatef(c.x, c.y, 0.0f); rlScalef(k, k, 1.0f); rlTranslatef(-c.x, -c.y, 0.0f);
    gUi.tk = k; gUi.tcx = c.x; gUi.tcy = c.y;
}
void UiPopScale(void) { rlDrawRenderBatchActive(); rlPopMatrix(); gUi.tk = 1.0f; }

// ---- 四角 ----
static float Roundness(Rectangle r, float radPx) { float m = fminf(r.width, r.height); return m > 0.0f ? Clamp(2.0f * radPx / m, 0.0f, 1.0f) : 0.0f; }
void UiRect(float x, float y, float w, float h, Color c) { DrawRectangleRec(UiR(x, y, w, h), c); }
void UiRound(float x, float y, float w, float h, float rad, Color c)
{
    Rectangle r = UiR(x, y, w, h);
    if (rad <= 0.0f) { DrawRectangleRec(r, c); return; }
    if (fabsf(w - h) < 0.01f && rad * 2.0f >= w - 0.01f) { DrawCircleV((Vector2){ r.x + r.width / 2, r.y + r.height / 2 }, r.width / 2, c); return; }   // 丸
    DrawRectangleRounded(r, Roundness(r, rad * gUi.s), 0, c);
}
// 枠つきの角丸（CSS の border：枠は箱の内側）
void UiCard(float x, float y, float w, float h, float rad, Color fill, float bw, Color border)
{
    if (bw > 0.0f) {
        UiRound(x, y, w, h, rad, border);
        UiRound(x + bw, y + bw, w - 2 * bw, h - 2 * bw, fmaxf(rad - bw, 0.0f), fill);
    } else UiRound(x, y, w, h, rad, fill);
}
// 角丸の箱の上の帯（overflow:hidden の中の色の帯）。箱の形で塗って、上 bandH だけ見せる
void UiRoundTopBand(float x, float y, float w, float h, float rad, float bandH, Color c)
{
    Rectangle r = UiR(x, y, w, h), b = UiR(x, y, w, bandH);
    if (gUi.tk != 1.0f) {   // 拡大中は、切り抜きの範囲も同じだけ動かす
        b.x = gUi.tcx + (b.x - gUi.tcx) * gUi.tk; b.y = gUi.tcy + (b.y - gUi.tcy) * gUi.tk; b.width *= gUi.tk; b.height *= gUi.tk;
    }
    rlDrawRenderBatchActive();
    BeginScissorMode((int)floorf(b.x), (int)floorf(b.y), (int)ceilf(b.width) + 1, (int)ceilf(b.height));
    DrawRectangleRounded(r, Roundness(r, rad * gUi.s), 0, c);
    EndScissorMode();
}

// ---- 文字 ----
// 1 文字ずつ描く。英字のフォントにない字（「位」など）は、同じ太さの日本語のフォントで、同じベースラインに描く（ブラウザの代わりの字と同じ）
static int JpOf(UiFontId f) { return f == UF_BC500 ? UF_JP500 : f == UF_BC600 ? UF_JP500 : f == UF_BC700 ? UF_JP700 : f; }
static bool HasGlyph(const Font *fo, int cp) { int g = GetGlyphIndex(*fo, cp); return g >= 0 && g < fo->glyphCount && fo->glyphs[g].value == cp; }
static float Run(UiFontId f, const char *t, float x, float top, float px, float ls, Color c, bool draw)
{
    if (!t) return 0.0f;
    if (gFontState <= 0) {   // フォントがない：今までの字で
        int fs = (int)(px * gUi.s * 1.2f);
        if (draw) UiDrawText(t, (int)(gUi.ox + x * gUi.s), (int)(gUi.oy + top * gUi.s), fs, c);
        return UiMeasureText(t, fs) / gUi.s;
    }
    float base = top + FD[f].asc * px;   // ベースライン（HTML の座標）
    float pen = x;
    if (draw && gSdfOk) BeginShaderMode(gSdf);
    int i = 0, len = (int)strlen(t);
    while (i < len) {
        int nb = 0, cp = GetCodepointNext(t + i, &nb);
        i += nb > 0 ? nb : 1;
        int fid = f;
        if (!HasGlyph(&gF[fid], cp)) fid = JpOf(f);
        const Font *fo = &gF[fid];
        float em = px;                                   // 1 em（HTML の px）
        float sz = em * (FD[fid].asc + FD[fid].desc);    // raylib の大きさ（文字の箱の高さ）
        int g = GetGlyphIndex(*fo, cp);
        float adv = (fo->glyphs[g].advanceX ? fo->glyphs[g].advanceX : fo->recs[g].width) * sz / fo->baseSize;
        if (draw && cp != ' ') {
            float gy = base - FD[fid].asc * em;
            DrawTextCodepoint(*fo, cp, (Vector2){ gUi.ox + pen * gUi.s, gUi.oy + gy * gUi.s }, sz * gUi.s, c);
        }
        pen += adv + ls;
    }
    if (draw && gSdfOk) EndShaderMode();
    return pen - x;
}
float UiTextW(UiFontId f, const char *t, float px, float ls) { return Run(f, t, 0, 0, px, ls, BLANK, false); }
// 文字の箱の高さ（行の高さ normal）
float UiTextH(UiFontId f, float px) { return px * (FD[f].asc + FD[f].desc); }
void UiText(UiFontId f, const char *t, float x, float top, float px, Color c, float ls) { Run(f, t, x, top, px, ls, c, true); }
// 行の高さを決めた文字（line-height）：文字の箱を行の真ん中に
void UiTextLH(UiFontId f, const char *t, float x, float boxTop, float px, float lineH, Color c, float ls)
{
    Run(f, t, x, boxTop + (lineH - UiTextH(f, px)) * 0.5f, px, ls, c, true);
}
// 右寄せ・中央寄せ
void UiTextR(UiFontId f, const char *t, float right, float top, float px, Color c, float ls) { Run(f, t, right - UiTextW(f, t, px, ls), top, px, ls, c, true); }
void UiTextC(UiFontId f, const char *t, float cx, float top, float px, Color c, float ls) { Run(f, t, cx - UiTextW(f, t, px, ls) * 0.5f, top, px, ls, c, true); }
// 幅に収まる大きさ（px から下げていく。最小 minPx）
float UiFitPx(UiFontId f, const char *t, float px, float maxW, float minPx, float ls)
{
    while (px > minPx && UiTextW(f, t, px, ls) > maxW) px -= 0.5f;
    return px;
}

// ---- 色 ----
Color UiHex(unsigned int rgb) { return (Color){ (unsigned char)(rgb >> 16), (unsigned char)(rgb >> 8), (unsigned char)rgb, 255 }; }
Color UiLift(Color c, float k)   // k（0〜1）だけ白へ寄せる（明るく）
{
    return (Color){ (unsigned char)(c.r + (255 - c.r) * k), (unsigned char)(c.g + (255 - c.g) * k), (unsigned char)(c.b + (255 - c.b) * k), c.a };
}

// ---- 動き：カーソルが乗った・選ばれた ----
//   id ごとに 0〜1 を持ち、on なら 0.18 秒で 1 へ、off なら同じ速さで 0 へ。返すのはなめらかにした値
#define UI_ANIM_N 256
static float gAnim[UI_ANIM_N];
float UiAnim(int id, bool on)
{
    if (id < 0 || id >= UI_ANIM_N) return on ? 1.0f : 0.0f;
    float dt = fminf(GetFrameTime(), 0.05f);
    float v = gAnim[id] + (on ? dt : -dt) / UI_ANIM_TIME;
    gAnim[id] = Clamp(v, 0.0f, 1.0f);
    float t = gAnim[id];
    return t * t * (3.0f - 2.0f * t);
}

// キーの印（ENTER・S など）：枠つきの小さな角丸（CSS：border bw・padding padY padX・角 4px）。地の色 bg で中を塗る。幅を返す
float UiKeyChip(const char *k, float x, float top, float px, Color text, Color border, Color bg, float bw, float padX, float padY)
{
    float w = UiTextW(UF_BC500, k, px, 0.0f) + (padX + bw) * 2.0f, h = UiTextH(UF_BC500, px) + (padY + bw) * 2.0f;
    UiCard(x, top, w, h, 4.0f, bg, bw, border);
    UiText(UF_BC500, k, x + bw + padX, top + bw + padY, px, text, 0.0f);
    return w;
}

// 読み込み中の画面：ロゴ・見出し・進み具合（0〜1、負なら出さない）・ヒント。字の読み込みの前は前からの字で描く
void DrawLoadingScreen(int W, int H, float prog, const char *hint, const char *title)
{
    BeginDrawing();
    ClearBackground(UiHex(0x0A111C));
    bool sdf = gFontState > 0;
    if (sdf) { UiScaleOnly(W, H); UiSdfTextMode(true); }
    float k = fminf(W / 1280.0f, H / 720.0f);
    int lf = (int)(84 * k), y0 = (int)(H * 0.30f);
    const char *logo = "SWEET SPOT";
    if (sdf) UiTextC(UF_BC700, logo, 800, (y0 - gUi.oy) / gUi.s, lf / gUi.s * 1.15f, UiHex(0xE8C24A), 2);
    else DrawText(logo, W / 2 - MeasureText(logo, lf) / 2, y0, lf, (Color){ 232, 194, 74, 255 });
    const char *t = title ? title : TR("Loading...", "読み込み中…");
    int tf = (int)(24 * k), ty = y0 + (int)(lf * 1.35f);
    DrawText(t, W / 2 - MeasureText(t, tf) / 2, ty, tf, (Color){ 201, 240, 74, 255 });
    if (prog >= 0.0f) {
        int bw = (int)(W * 0.36f), bh = (int)fmaxf(6 * k, 4), bx = W / 2 - bw / 2, by = ty + tf + (int)(22 * k);
        DrawRectangleRounded((Rectangle){ (float)bx, (float)by, (float)bw, (float)bh }, 1.0f, 8, UiHex(0x1E2B3F));
        float p = Clamp(prog, 0.0f, 1.0f);
        if (p > 0.01f) DrawRectangleRounded((Rectangle){ (float)bx, (float)by, bw * p, (float)bh }, 1.0f, 8, UiHex(0xC9F04A));
    }
    if (hint && hint[0]) {
        const char *hl = TR("HINT", "ヒント");
        int hf = (int)(22 * k), hy = (int)(H * 0.70f);
        while (hf > 12 && MeasureText(hint, hf) > W - 80) hf--;
        DrawText(hl, W / 2 - MeasureText(hl, (int)(15 * k)) / 2, hy - (int)(30 * k), (int)(15 * k), UiHex(0x8A97AB));
        DrawText(hint, W / 2 - MeasureText(hint, hf) / 2, hy, hf, UiHex(0xE8EDF5));
    }
    const char *ver = VersionLabel();
    DrawText(ver, W - MeasureText(ver, 14) - 14, H - 26, 14, Fade(RAYWHITE, 0.45f));
    if (sdf) UiSdfTextMode(false);
    EndDrawing();
}

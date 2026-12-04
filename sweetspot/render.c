// SWEET SPOT — コートと人とラケットの描画、表示用の文字
#include "game.h"
#include "rlgl.h"

// ---- 陰影：光の向き（左上前の太陽）から、面ごとに明るさを変えて描く（一色ののっぺりした見た目をやめる） ----
// 光の向きと強さは時間帯・天気で変わる（AtmosApply）
static Vector3 gLightL = { 0.348f, 0.846f, 0.403f };   // 光の来る向き（正規化済み）
static float   gLightAmb = 0.55f, gLightDiff = 0.50f;   // 当たらない面の明るさ、光の当たる分
// 見た目（メニューの「見た目」）：0 = ふつう、1 = アニメ調（陰を 3 段に分け、人に輪郭線）、2 = ドット風（アニメ調を低い解像度で描いて拡大）
int gLook = 0;
static bool gOutline = false;          // 輪郭線を描く回：形を少し太らせて暗い色で、裏側の面だけ描く
#define OUTLINE_W (gLook == 2 ? 0.030f : gLook == 1 ? 0.014f : 0.007f)   // 輪郭線の太さ（m）。ドット風は粗いので太く。ふつうの見た目でパーツモデルに付ける輪郭線は細く
static const Color OUTLINE_COL = { 28, 24, 32, 255 };
static Color Shade(Color c, Vector3 n)
{
    float d = Vector3DotProduct(n, gLightL);
    float l = gLightAmb + gLightDiff * fmaxf(d, 0.0f);
    if (gLook >= 1) {   // アニメ調・ドット風：光・中間・陰の 3 段。色は少し濃く
        l = d > 0.45f ? gLightAmb + gLightDiff * 0.95f : d > 0.0f ? gLightAmb + gLightDiff * 0.55f : gLightAmb * 0.92f;
        float g = (c.r + c.g + c.b) / 3.0f, sat = 1.18f;
        c = (Color){ (unsigned char)Clamp(g + (c.r - g) * sat, 0, 255), (unsigned char)Clamp(g + (c.g - g) * sat, 0, 255), (unsigned char)Clamp(g + (c.b - g) * sat, 0, 255), c.a };
    }
    l = fminf(l, 1.05f);
    return (Color){ (unsigned char)fminf(c.r * l, 255.0f), (unsigned char)fminf(c.g * l, 255.0f), (unsigned char)fminf(c.b * l, 255.0f), c.a };
}
static void LitVertex(Vector3 p, Vector3 n, Color c);
// 輪郭線の回で、両面に描いている形の三角を 1 枚だけ（面の向きが外を向く順で）描く
static void OutlineTri(Vector3 a, Vector3 na, Vector3 b, Vector3 nb, Vector3 c, Vector3 nc)
{
    Vector3 fn = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
    if (Vector3DotProduct(fn, Vector3Add(na, Vector3Add(nb, nc))) < 0.0f) { Vector3 t = b; b = c; c = t; t = nb; nb = nc; nc = t; }
    LitVertex(a, na, BLACK); LitVertex(b, nb, BLACK); LitVertex(c, nc, BLACK);
}
static void LitVertex(Vector3 p, Vector3 n, Color c)
{
    if (gOutline) {   // 輪郭線の回：面の向きへ少し押し出して、暗い色で
        p = Vector3Add(p, Vector3Scale(n, OUTLINE_W));
        rlColor4ub(OUTLINE_COL.r, OUTLINE_COL.g, OUTLINE_COL.b, 255); rlVertex3f(p.x, p.y, p.z);
        return;
    }
    Color s = Shade(c, n); rlColor4ub(s.r, s.g, s.b, s.a); rlVertex3f(p.x, p.y, p.z);
}
void LitVertexExt(Vector3 p, Vector3 n, Color c) { LitVertex(p, n, c); }   // body_model.c・parts_model.c から
bool LitOutlinePass(void) { return gOutline; }
#define SKIN_NECK_K 0.41f    // スキニングのモデル：頭の付け根の位置（首の付け根 → 頭の中心の割合）。あご先〜襟ぐり（正面の真ん中）が頭の高さの約 0.30 倍になる値（実測：0.46 で 0.33、0.56 で 0.39）
void LitGetParams(Vector3 *L, float *amb, float *diff, float *outlineW, Color *outlineCol)   // スキニングのシェーダーに、同じ光と輪郭線を渡す
{
    *L = gLightL; *amb = gLightAmb; *diff = gLightDiff; *outlineW = OUTLINE_W; *outlineCol = OUTLINE_COL;
}
float gHbUp = 0.165f, gHbFwd = -0.010f, gHbRF = 0.124f, gHbRS = 0.108f, gHbH = 0.035f, gHbK = 0.89f;   // スキニングのヘッドバンドの位置・大きさ（頭の付け根から）
int  gBodyModel = 2;   // 初めはスキニング（Blender のモデル）。読めなければ図形で描く。前は 0（図形）で、配った版を初めて起動すると古い見た目で、しかも重かった（図形は細かい形を毎フレーム 1 つずつ送るので遅い）
bool gModelOutline = false;
// 太さの変わる筒（側面とふた）
void LitCylinderEx(Vector3 a, Vector3 b, float ra, float rb, int sl, Color col)
{
    Vector3 ax = Vector3Subtract(b, a);
    float len = Vector3Length(ax);
    if (len < 1e-5f) return;
    ax = Vector3Scale(ax, 1.0f / len);
    if (sl < 6) sl = 6;
    Vector3 u = fabsf(ax.y) < 0.9f ? Vector3Normalize(Vector3CrossProduct(ax, (Vector3){ 0, 1, 0 })) : (Vector3){ 1, 0, 0 };
    Vector3 w = Vector3CrossProduct(ax, u);
    rlCheckRenderBatchLimit(sl * 12);
    rlBegin(RL_TRIANGLES);
    for (int j = 0; j < sl; j++) {
        float p0 = 2 * PI * j / sl, p1 = 2 * PI * (j + 1) / sl;
        Vector3 d0 = Vector3Add(Vector3Scale(u, cosf(p0)), Vector3Scale(w, sinf(p0)));
        Vector3 d1 = Vector3Add(Vector3Scale(u, cosf(p1)), Vector3Scale(w, sinf(p1)));
        Vector3 a0 = Vector3Add(a, Vector3Scale(d0, ra)), a1 = Vector3Add(a, Vector3Scale(d1, ra));
        Vector3 b0 = Vector3Add(b, Vector3Scale(d0, rb)), b1 = Vector3Add(b, Vector3Scale(d1, rb));
        LitVertex(a0, d0, col); LitVertex(b1, d1, col); LitVertex(b0, d0, col);
        LitVertex(a0, d0, col); LitVertex(a1, d1, col); LitVertex(b1, d1, col);
        Vector3 nb = ax, na = Vector3Negate(ax);
        LitVertex(b, nb, col); LitVertex(b0, nb, col); LitVertex(b1, nb, col);
        LitVertex(a, na, col); LitVertex(a1, na, col); LitVertex(a0, na, col);
    }
    rlEnd();
}
void LitSphereEx(Vector3 c, float r, int rings, int slices, Color col)
{
    if (rings < 4) rings = 4;
    if (slices < 6) slices = 6;
    rlCheckRenderBatchLimit(rings * slices * 6);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < rings; i++) {
        float t0 = PI * i / rings, t1 = PI * (i + 1) / rings;
        for (int j = 0; j < slices; j++) {
            float q0 = 2 * PI * j / slices, q1 = 2 * PI * (j + 1) / slices;
            Vector3 n00 = { sinf(t0) * cosf(q0), cosf(t0), sinf(t0) * sinf(q0) }, n01 = { sinf(t0) * cosf(q1), cosf(t0), sinf(t0) * sinf(q1) };
            Vector3 n10 = { sinf(t1) * cosf(q0), cosf(t1), sinf(t1) * sinf(q0) }, n11 = { sinf(t1) * cosf(q1), cosf(t1), sinf(t1) * sinf(q1) };
            Vector3 p00 = Vector3Add(c, Vector3Scale(n00, r)), p01 = Vector3Add(c, Vector3Scale(n01, r));
            Vector3 p10 = Vector3Add(c, Vector3Scale(n10, r)), p11 = Vector3Add(c, Vector3Scale(n11, r));
            LitVertex(p00, n00, col); LitVertex(p11, n11, col); LitVertex(p10, n10, col);
            LitVertex(p00, n00, col); LitVertex(p01, n01, col); LitVertex(p11, n11, col);
        }
    }
    rlEnd();
}
// 楕円の円板（顔に貼る目など）：中心 c、面の向き n、横 ex・縦 ey の半径 a・b。両面に描く
static void LitEllipseDisc(Vector3 c, Vector3 n, Vector3 ex, Vector3 ey, float a, float b, int seg, Color col)
{
    if (gOutline) return;
    rlCheckRenderBatchLimit(seg * 6);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < seg; i++) {
        float t0 = 2 * PI * i / seg, t1 = 2 * PI * (i + 1) / seg;
        Vector3 p0 = Vector3Add(c, Vector3Add(Vector3Scale(ex, a * cosf(t0)), Vector3Scale(ey, b * sinf(t0))));
        Vector3 p1 = Vector3Add(c, Vector3Add(Vector3Scale(ex, a * cosf(t1)), Vector3Scale(ey, b * sinf(t1))));
        LitVertex(c, n, col); LitVertex(p0, n, col); LitVertex(p1, n, col);
        LitVertex(c, n, col); LitVertex(p1, n, col); LitVertex(p0, n, col);
    }
    rlEnd();
}
// だ円の球：中心 c、軸 ex・ey・ez（長さ 1 の向き）とそれぞれの半径。両面に描く（左右反転しても消えないように）
static void LitBlob(Vector3 c, Vector3 ex, Vector3 ey, Vector3 ez, float rx, float ry, float rz, Color col)
{
    const int RG = 7, SL = 10;
    rlCheckRenderBatchLimit(RG * SL * 12);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < RG; i++) for (int j = 0; j < SL; j++) {
        Vector3 P[4], N[4];
        for (int k = 0; k < 4; k++) {
            float th = PI * (i + (k >> 1)) / RG, q = 2 * PI * (j + (k & 1)) / SL;
            float nz = cosf(th), nx = sinf(th) * cosf(q), ny = sinf(th) * sinf(q);
            P[k] = Vector3Add(c, Vector3Add(Vector3Scale(ex, nx * rx), Vector3Add(Vector3Scale(ey, ny * ry), Vector3Scale(ez, nz * rz))));
            N[k] = Vector3Normalize(Vector3Add(Vector3Scale(ex, nx / rx), Vector3Add(Vector3Scale(ey, ny / ry), Vector3Scale(ez, nz / rz))));
        }
        if (gOutline) { OutlineTri(P[0], N[0], P[3], N[3], P[2], N[2]); OutlineTri(P[0], N[0], P[1], N[1], P[3], N[3]); continue; }
        LitVertex(P[0], N[0], col); LitVertex(P[3], N[3], col); LitVertex(P[2], N[2], col);
        LitVertex(P[0], N[0], col); LitVertex(P[1], N[1], col); LitVertex(P[3], N[3], col);
        LitVertex(P[0], N[0], col); LitVertex(P[2], N[2], col); LitVertex(P[3], N[3], col);
        LitVertex(P[0], N[0], col); LitVertex(P[3], N[3], col); LitVertex(P[1], N[1], col);
    }
    rlEnd();
}
// 箱（面ごとに明るさを変える）
void LitCube(Vector3 p, float wx, float hy, float lz, Color col)
{
    float x = wx * 0.5f, y = hy * 0.5f, z = lz * 0.5f;
    Vector3 P[8];
    for (int i = 0; i < 8; i++) P[i] = (Vector3){ p.x + ((i & 1) ? x : -x), p.y + ((i & 2) ? y : -y), p.z + ((i & 4) ? z : -z) };
    static const int F[6][4] = { { 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 4, 6, 2 }, { 1, 3, 7, 5 } };
    static const Vector3 N[6] = { { 0, 0, -1 }, { 0, 0, 1 }, { 0, -1, 0 }, { 0, 1, 0 }, { -1, 0, 0 }, { 1, 0, 0 } };
    rlCheckRenderBatchLimit(36);
    rlBegin(RL_TRIANGLES);
    for (int f = 0; f < 6; f++) {
        Vector3 a = P[F[f][0]], b = P[F[f][1]], c = P[F[f][2]], d = P[F[f][3]];
        LitVertex(a, N[f], col); LitVertex(b, N[f], col); LitVertex(c, N[f], col);
        LitVertex(a, N[f], col); LitVertex(c, N[f], col); LitVertex(d, N[f], col);
    }
    rlEnd();
}
// ---- 柔らかい影（FX_SOFT_SHADOW）：地面に、真ん中が濃く、ふちへ向けて消えるだ円を描く ----
//   c：中心（地面のすぐ上）、ax：長い方の向き（x・z。長さ 1）、ra・rb：長い方・短い方の半径、alpha：真ん中の濃さ
//   真ん中 → 中ほどの輪 → ふち の 3 段で濃さを落とす（まっすぐ落とすより、ふちがふんわり消える）。頂点の色だけで描くので軽い
static void SoftShadow(Vector3 c, Vector2 ax, float ra, float rb, float alpha)
{
    const int seg = 20;
    const float mid = 0.52f;
    unsigned char a0 = (unsigned char)(Clamp01(alpha) * 255.0f), a1 = (unsigned char)(Clamp01(alpha) * 0.50f * 255.0f);
    Vector2 px = { ax.y, -ax.x };   // 上から見て左回りに 90°
    rlCheckRenderBatchLimit(seg * 9);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < seg; i++) {
        float t0 = 2.0f * PI * i / seg, t1 = 2.0f * PI * (i + 1) / seg;
        float c0 = cosf(t0) * ra, s0 = sinf(t0) * rb, c1 = cosf(t1) * ra, s1 = sinf(t1) * rb;
        Vector3 o0 = { c.x + ax.x * c0 + px.x * s0, c.y, c.z + ax.y * c0 + px.y * s0 }, o1 = { c.x + ax.x * c1 + px.x * s1, c.y, c.z + ax.y * c1 + px.y * s1 };
        Vector3 m0 = Vector3Lerp(c, o0, mid), m1 = Vector3Lerp(c, o1, mid);
        rlColor4ub(0, 0, 0, a0); rlVertex3f(c.x, c.y, c.z);
        rlColor4ub(0, 0, 0, a1); rlVertex3f(m0.x, m0.y, m0.z); rlVertex3f(m1.x, m1.y, m1.z);
        rlColor4ub(0, 0, 0, a1); rlVertex3f(m0.x, m0.y, m0.z);
        rlColor4ub(0, 0, 0, 0);  rlVertex3f(o0.x, o0.y, o0.z); rlVertex3f(o1.x, o1.y, o1.z);
        rlColor4ub(0, 0, 0, a1); rlVertex3f(m0.x, m0.y, m0.z);
        rlColor4ub(0, 0, 0, 0);  rlVertex3f(o1.x, o1.y, o1.z);
        rlColor4ub(0, 0, 0, a1); rlVertex3f(m1.x, m1.y, m1.z);
    }
    rlEnd();
}
// 人の影：足元の濃い影（地面に立っている感じ）と、光と反対の向きへ伸びる体の影。影の長さと濃さは時間帯・天気の光で変わる
//   （昼は約 1.1m、夕方は長く、ナイターは真上のライトで短い。くもりは体の影がほとんど出ない）
static void FigureShadow(Vector3 pos, float sc)
{
    float hl = sqrtf(gLightL.x * gLightL.x + gLightL.z * gLightL.z);
    Vector2 dir = hl > 1e-3f ? (Vector2){ -gLightL.x / hl, -gLightL.z / hl } : (Vector2){ 0.0f, -1.0f };
    float len = Clamp(1.75f * sc * hl / fmaxf(gLightL.y, 0.2f), 0.0f, 2.4f);
    float sun = Clamp01((gLightDiff - 0.15f) / 0.40f);
    SoftShadow((Vector3){ pos.x + dir.x * 0.06f, 0.006f, pos.z + dir.y * 0.06f }, dir, 0.50f * sc, 0.40f * sc, 0.36f);
    if (sun > 0.02f)
        SoftShadow((Vector3){ pos.x + dir.x * len * 0.5f, 0.007f, pos.z + dir.y * len * 0.5f }, dir, 0.34f * sc + len * 0.5f, 0.36f * sc, 0.10f + 0.20f * sun);
}
// ボールの影：真下に落とす（どこに落ちるかを読む手がかりなので、光の向きへはずらさない）。高いほど大きく薄くぼける
void DrawBallShadow(Vector3 ball, float vr)
{
    Vector3 g = { ball.x, 0.004f, ball.z };
    if (!FX_SOFT_SHADOW || gLook != 0) { DrawCylinder(g, vr * 1.1f, vr * 1.1f, 0.002f, 14, (Color){ 0, 0, 0, 150 }); return; }   // 今までの影
    float h = Clamp01((ball.y - BALL_R) / 3.0f);
    float r = vr * (1.7f + 1.3f * h);
    SoftShadow(g, (Vector2){ 1.0f, 0.0f }, r, r, 0.66f - 0.22f * h);
}
// ボールの残像（FX_BALL_TRAIL）：通った所に、ボールの太さから細く消えていく帯を描く。pts は古い順（最後がボールの今の位置）
//   strength（0〜1）は球の速さで決める：遅い球（トス、ボールつき）には出さない
void DrawBallAfterimage(const Vector3 *pts, int n, Vector3 camPos, float vr, float strength, Color col)
{
    if (!FX_BALL_TRAIL || gLook != 0 || n < 2 || strength <= 0.01f) return;
    rlDrawRenderBatchActive(); rlDisableDepthMask(); rlDisableBackfaceCulling();   // 奥行きは書かない（ボールや人を隠さない）。帯は両面
    rlCheckRenderBatchLimit((n - 1) * 6);
    rlBegin(RL_TRIANGLES);
    Vector3 pl = { 0 }, pr = { 0 }, side = { 0 };
    unsigned char pa = 0;
    for (int i = 0; i < n; i++) {
        float k = (float)i / (float)(n - 1);   // 0 = いちばん古い、1 = ボール
        Vector3 d = i + 1 < n ? Vector3Subtract(pts[i + 1], pts[i]) : Vector3Subtract(pts[i], pts[i - 1]);
        Vector3 cr = Vector3CrossProduct(d, Vector3Subtract(camPos, pts[i]));   // 進む向きと、カメラへの向きの両方に直角（帯がいつもカメラを向く）
        float cl = Vector3Length(cr);
        if (cl > 1e-6f) side = Vector3Scale(cr, 1.0f / cl);
        float w = vr * 0.92f * powf(k, 0.6f);
        unsigned char al = (unsigned char)(255.0f * Clamp01(strength) * 0.60f * k * k);
        Vector3 l = Vector3Subtract(pts[i], Vector3Scale(side, w)), r = Vector3Add(pts[i], Vector3Scale(side, w));
        if (i > 0) {
            rlColor4ub(col.r, col.g, col.b, pa); rlVertex3f(pl.x, pl.y, pl.z); rlVertex3f(pr.x, pr.y, pr.z);
            rlColor4ub(col.r, col.g, col.b, al); rlVertex3f(r.x, r.y, r.z);
            rlColor4ub(col.r, col.g, col.b, pa); rlVertex3f(pl.x, pl.y, pl.z);
            rlColor4ub(col.r, col.g, col.b, al); rlVertex3f(r.x, r.y, r.z); rlVertex3f(l.x, l.y, l.z);
        }
        pl = l; pr = r; pa = al;
    }
    rlEnd();
    rlDrawRenderBatchActive(); rlEnableDepthMask(); rlEnableBackfaceCulling();
}

// このファイルの中では、筒・球・箱をすべて陰影つきで描く
static void LitSphere(Vector3 c, float r, Color col) { LitSphereEx(c, r, 8, 10, col); }
// 楕円の断面の筒（胴体用）：横（sideA/B の向き）に広く、前後に薄い。下と上で向きを変えられる（腰と肩のひねり）
static void LitEllipseTube(Vector3 a, Vector3 b, Vector3 sideA, Vector3 sideB, float wa, float da, float wb, float db, int sl, Color col, bool capTop, bool capBot)
{
    Vector3 ax = Vector3Subtract(b, a);
    float len = Vector3Length(ax);
    if (len < 1e-5f) return;
    ax = Vector3Scale(ax, 1.0f / len);
    Vector3 sa = Vector3Normalize(Vector3Subtract(sideA, Vector3Scale(ax, Vector3DotProduct(sideA, ax))));
    Vector3 sb = Vector3Normalize(Vector3Subtract(sideB, Vector3Scale(ax, Vector3DotProduct(sideB, ax))));
    Vector3 fa = Vector3CrossProduct(ax, sa), fb = Vector3CrossProduct(ax, sb);
    rlCheckRenderBatchLimit(sl * 12);
    rlBegin(RL_TRIANGLES);
    for (int j = 0; j < sl; j++) {
        float p0 = 2 * PI * j / sl, p1 = 2 * PI * (j + 1) / sl;
        #define RIM(base, s, f, w, d, p) Vector3Add(base, Vector3Add(Vector3Scale(s, (w) * cosf(p)), Vector3Scale(f, (d) * sinf(p))))
        #define NRM(s, f, w, d, p) Vector3Normalize(Vector3Add(Vector3Scale(s, cosf(p) / (w)), Vector3Scale(f, sinf(p) / (d))))
        Vector3 a0 = RIM(a, sa, fa, wa, da, p0), a1 = RIM(a, sa, fa, wa, da, p1);
        Vector3 b0 = RIM(b, sb, fb, wb, db, p0), b1 = RIM(b, sb, fb, wb, db, p1);
        Vector3 na0 = NRM(sa, fa, wa, da, p0), na1 = NRM(sa, fa, wa, da, p1), nb0 = NRM(sb, fb, wb, db, p0), nb1 = NRM(sb, fb, wb, db, p1);
        LitVertex(a0, na0, col); LitVertex(b1, nb1, col); LitVertex(b0, nb0, col);
        LitVertex(a0, na0, col); LitVertex(a1, na1, col); LitVertex(b1, nb1, col);
        if (capTop) { LitVertex(b, ax, col); LitVertex(b0, ax, col); LitVertex(b1, ax, col); }
        if (capBot) { Vector3 nd = Vector3Negate(ax); LitVertex(a, nd, col); LitVertex(a1, nd, col); LitVertex(a0, nd, col); }
        #undef RIM
        #undef NRM
    }
    rlEnd();
}
#define DrawCylinderEx(...) LitCylinderEx(__VA_ARGS__)
#define DrawSphere(...)     LitSphere(__VA_ARGS__)
#define DrawSphereEx(...)   LitSphereEx(__VA_ARGS__)
#define DrawCube(...)       LitCube(__VA_ARGS__)

// ---- 描画まわり ----
// ドット風では線が 1 ドットより細くなって途切れるので、太く描く
#define LINE_DRAW_W (gLook == 2 ? LINE_W * 1.7f : LINE_W)
void LineAlongX(float z, float x0, float x1)
{
    DrawCube((Vector3){ (x0 + x1) * 0.5f, 0.002f, z }, fabsf(x1 - x0), 0.004f, LINE_DRAW_W, RAYWHITE);
}

void LineAlongZ(float x, float z0, float z1)
{
    DrawCube((Vector3){ x, 0.002f, (z0 + z1) * 0.5f }, LINE_DRAW_W, 0.004f, fabsf(z1 - z0), RAYWHITE);
}

// シーズンの大会のコート：大会ごとの色と、ベースラインの後ろの街の名前
int gCourtEvent = -1;   // 今の試合の大会（-1 = 大会ではない）
Color CourtColorIn(void)  { Color i, o; if (gHapActive) return (Color){ 92, 52, 150, 255 }; if (gCourtEvent >= 0 && SeasonCourtColors(gCourtEvent, &i, &o)) return i; return SURFACES[gSurface].court; }
Color CourtColorOut(void) { Color i, o; if (gHapActive) return (Color){ 225, 120, 45, 255 }; if (gCourtEvent >= 0 && SeasonCourtColors(gCourtEvent, &i, &o)) return o; return SURFACES[gSurface].outside; }
static RenderTexture2D sWordRT; static int sWordEv = -2;
void CourtPrepare(void)   // 3D を描く前に呼ぶ（街の名前の絵を作っておく。大会が変わったときだけ）
{
    int ev = (gCourtEvent >= 0 && gSurface != SURF_GRASS) ? gCourtEvent : -1;
    if (ev == sWordEv) return;
    sWordEv = ev;
    if (ev < 0) return;
    const char *city = SeasonEventCity(ev);
    if (!sWordRT.id) { sWordRT = LoadRenderTexture(1024, 128); SetTextureFilter(sWordRT.texture, TEXTURE_FILTER_BILINEAR); }
    BeginTextureMode(sWordRT);
    ClearBackground(BLANK);
    const Font *sf = UiSmoothFont();
    if (sf) {   // なめらかな字で、少し字間をあけて
        float fs = 112.0f, sp = 14.0f; Vector2 m = MeasureTextEx(*sf, city, fs, sp);
        if (m.x > 1000.0f) { fs *= 1000.0f / m.x; sp *= 1000.0f / m.x; m = MeasureTextEx(*sf, city, fs, sp); }
        DrawTextEx(*sf, city, (Vector2){ 512 - m.x / 2, 64 - m.y / 2 }, fs, sp, WHITE);
    } else {
        int fs = 104, w = MeasureText(city, fs);
        if (w > 1000) { fs = fs * 1000 / w; w = MeasureText(city, fs); }
        DrawText(city, 512 - w / 2, 64 - fs / 2, fs, WHITE);
    }
    EndTextureMode();
}
static void CourtWordmark(void)
{
    if (sWordEv < 0 || !sWordRT.id) return;
    float w = 8.5f, h = w / 8.0f;   // 絵の縦横比 1024:128
    Color c = Fade(WHITE, gSurface == SURF_CLAY ? 0.55f : 0.80f);
    rlSetTexture(sWordRT.texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(c.r, c.g, c.b, c.a);
    for (int side = -1; side <= 1; side += 2) {   // 奥（AI 側）は手前から読める向き、手前は奥から読める向き
        float zc = side * (HALF_LEN + 2.1f), y = 0.0018f;
        float s = 1.0f;   // どちらも自分のカメラ（手前 +z の後ろから奥を見る）から読める向き。前は手前の文字を奥から読む向きにしていて、自分からは逆さだった
        rlNormal3f(0, 1, 0);
        rlTexCoord2f(0, 1); rlVertex3f(-w / 2 * s, y, zc - h / 2 * s);   // 描いた絵は上下が逆に入っている
        rlTexCoord2f(0, 0); rlVertex3f(-w / 2 * s, y, zc + h / 2 * s);
        rlTexCoord2f(1, 0); rlVertex3f( w / 2 * s, y, zc + h / 2 * s);
        rlTexCoord2f(1, 1); rlVertex3f( w / 2 * s, y, zc - h / 2 * s);
    }
    rlEnd();
    rlSetTexture(0);
}

void DrawCourt(void)
{
    const Surface *sf = &SURFACES[gSurface];
    // 地面・コート・芝の縞・ラインは 1〜2mm しか離れていないので、奥行きの精度が低い GPU（スマホなど）では
    //   遠くのコートに地面の色（緑）が透けて出ていた。この平らな層は奥行きを使わず、描く順（地面 → コート → 縞 → ライン）で重ねる。
    //   DrawCourt は 3D の一番初めに呼ぶので、後から描く物（選手・スタンド・ネット）の隠れ方は変わらない
    rlDrawRenderBatchActive(); rlDisableDepthTest();
    DrawPlane((Vector3){ 0, -0.001f, 0 }, (Vector2){ 40.0f, 60.0f }, CourtColorOut());
    DrawPlane((Vector3){ 0, 0.0f, 0 }, (Vector2){ DOUBLES_W, COURT_LEN }, CourtColorIn());
    (void)sf;
    if (gSurface == SURF_GRASS) {
        // 芝の刈り目（縞）
        for (int i = 0; i < 12; i++) {
            float z = -HALF_LEN + COURT_LEN * (i + 0.5f) / 12.0f;
            if (i % 2) DrawPlane((Vector3){ 0, 0.0012f, z }, (Vector2){ DOUBLES_W, COURT_LEN / 12.0f }, (Color){ 80, 155, 68, 255 });
        }
        // ベースラインのあたりは芝がすり切れて土が見える
        for (int e = -1; e <= 1; e += 2)
            for (int k = 0; k < 7; k++) {
                float x = -2.4f + 0.8f * k, r = 0.9f - 0.12f * fabsf(k - 3.0f);
                DrawCylinder((Vector3){ x, 0.0015f, e * (HALF_LEN + 0.3f) }, r, r, 0.0005f, 16, (Color){ 165, 150, 95, 150 });
                DrawCylinder((Vector3){ x * 0.6f, 0.0016f, e * (HALF_LEN - 0.4f) }, r * 0.6f, r * 0.6f, 0.0005f, 14, (Color){ 150, 145, 90, 110 });
            }
    }

    // ラインは規則どおりコートの内側に引く（コートの寸法はラインの外側まで。ラインに触れればイン）
    float dx = DOUBLES_W * 0.5f, sx = SINGLES_W * 0.5f, h = LINE_W * 0.5f;
    LineAlongX( HALF_LEN - h, -dx, dx);
    LineAlongX(-HALF_LEN + h, -dx, dx);
    LineAlongZ(-dx + h, -HALF_LEN, HALF_LEN);
    LineAlongZ( dx - h, -HALF_LEN, HALF_LEN);
    LineAlongZ(-sx + h, -HALF_LEN, HALF_LEN);
    LineAlongZ( sx - h, -HALF_LEN, HALF_LEN);
    LineAlongX( SERVICE_Z - h, -sx, sx);
    LineAlongX(-SERVICE_Z + h, -sx, sx);
    LineAlongZ(0.0f, -SERVICE_Z, SERVICE_Z);
    LineAlongZ(0.0f,  HALF_LEN - 0.10f,  HALF_LEN);   // センターマーク
    LineAlongZ(0.0f, -HALF_LEN, -HALF_LEN + 0.10f);
    CourtWordmark();
    rlDrawRenderBatchActive(); rlEnableDepthTest();

    // ネット（たるみを再現するため細かく分けて描く）
    const int segs = 24;
    for (int i = 0; i < segs; i++) {
        float x0 = -NET_POST_X + (2.0f * NET_POST_X) * i / segs;
        float x1 = -NET_POST_X + (2.0f * NET_POST_X) * (i + 1) / segs;
        float h = NetHeightAt((x0 + x1) * 0.5f);
        DrawCube((Vector3){ (x0 + x1) * 0.5f, h * 0.5f, 0 }, x1 - x0, h, 0.01f, (Color){ 20, 20, 20, 160 });
        DrawCube((Vector3){ (x0 + x1) * 0.5f, h - 0.025f, 0 }, x1 - x0, 0.05f, 0.015f, RAYWHITE);
    }
    // ネットの網目（たるみに沿って）
    {
        Color mesh = { 235, 235, 235, 70 };
        for (float x = -NET_POST_X; x <= NET_POST_X; x += 0.10f)
            DrawLine3D((Vector3){ x, 0.0f, 0.0f }, (Vector3){ x, NetHeightAt(x) - 0.05f, 0.0f }, mesh);
        for (float y = 0.10f; y < NET_H_POST; y += 0.10f) {
            for (int i = 0; i < segs; i++) {
                float x0 = -NET_POST_X + (2.0f * NET_POST_X) * i / segs, x1 = -NET_POST_X + (2.0f * NET_POST_X) * (i + 1) / segs;
                if (y < NetHeightAt(x0) - 0.05f && y < NetHeightAt(x1) - 0.05f) DrawLine3D((Vector3){ x0, y, 0.0f }, (Vector3){ x1, y, 0.0f }, mesh);
            }
        }
    }
    DrawCylinder((Vector3){ -NET_POST_X, 0, 0 }, 0.05f, 0.05f, NET_H_POST, 8, DARKGRAY);
    DrawCylinder((Vector3){  NET_POST_X, 0, 0 }, 0.05f, 0.05f, NET_H_POST, 8, DARKGRAY);
}

// ================= 観客席と審判 =================
// 観客席：コートの両横と奥に段々の席。カメラとコートの間に来る側は描かない（視界をふさがないように）
// 観客は 1 人ずつ形（頭・髪・目・口・肩・腕・脚）を作り、席ごとに 1 つの 3D モデルにまとめて描く（速い）。
//   盛り上がったときは、上げた腕（拍手）だけを上に描き足す
int gUmpSide = -1;   // 審判台とベンチのある側（x の符号）。コートチェンジで入れ替わる
typedef struct { Vector3 p, f, r; Color shirt, skin; float seed; } Fan;
#define FAN_MAX 1800
static Fan gFans[FAN_MAX];
static int gFanCount = 0;
static float gStandX0, gStandZ0;   // 横の席の内側の x、奥の席の内側の z
#define STAND_ROWS  9
#define STAND_STEP  0.80f   // 1 段の奥行き
#define STAND_RISE  0.45f   // 1 段の高さ
static Model gCrowd[3];             // 0 = 左, 1 = 右, 2 = 奥
static bool  gCrowdOk = false;

// ---- 頂点を積み上げて 1 つのメッシュにする（色は面の向きで陰をつける） ----
typedef struct { float *v, *n; unsigned char *c; int count, cap; } MeshB;
static void MBPush(MeshB *m, Vector3 p, Vector3 n, Color c)
{
    if (m->count >= m->cap) {
        m->cap = m->cap ? m->cap * 2 : 4096;
        m->v = MemRealloc(m->v, m->cap * 3 * sizeof(float));
        m->n = MemRealloc(m->n, m->cap * 3 * sizeof(float));
        m->c = MemRealloc(m->c, m->cap * 4);
    }
    int i = m->count++;
    m->v[i * 3] = p.x; m->v[i * 3 + 1] = p.y; m->v[i * 3 + 2] = p.z;
    m->n[i * 3] = n.x; m->n[i * 3 + 1] = n.y; m->n[i * 3 + 2] = n.z;
    m->c[i * 4] = c.r; m->c[i * 4 + 1] = c.g; m->c[i * 4 + 2] = c.b; m->c[i * 4 + 3] = 255;
}
static void MBTri(MeshB *m, Vector3 a, Vector3 b, Vector3 c, Color col)
{
    Vector3 n = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)));
    float l = 0.70f + 0.30f * fmaxf(Vector3DotProduct(n, (Vector3){ 0.30f, 0.85f, 0.42f }), 0.0f);
    Color s = { (unsigned char)(col.r * l), (unsigned char)(col.g * l), (unsigned char)(col.b * l), 255 };
    MBPush(m, a, n, s); MBPush(m, b, n, s); MBPush(m, c, n, s);
}
static void MBQuad(MeshB *m, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color col) { MBTri(m, a, b, c, col); MBTri(m, a, c, d, col); }
// 向きのある箱：中心、3 つの軸（半分の長さを掛けたもの）
static void MBBox(MeshB *m, Vector3 o, Vector3 ax, Vector3 ay, Vector3 az, Color col)
{
    Vector3 P[8];
    for (int i = 0; i < 8; i++)
        P[i] = Vector3Add(o, Vector3Add(Vector3Scale(ax, (i & 1) ? 1.0f : -1.0f),
                             Vector3Add(Vector3Scale(ay, (i & 2) ? 1.0f : -1.0f), Vector3Scale(az, (i & 4) ? 1.0f : -1.0f))));
    MBQuad(m, P[0], P[2], P[3], P[1], col); MBQuad(m, P[4], P[5], P[7], P[6], col);   // -z, +z
    MBQuad(m, P[0], P[1], P[5], P[4], col); MBQuad(m, P[2], P[6], P[7], P[3], col);   // -y, +y
    MBQuad(m, P[0], P[4], P[6], P[2], col); MBQuad(m, P[1], P[3], P[7], P[5], col);   // -x, +x
}
static void MBSphere(MeshB *m, Vector3 c, float r, int rings, int slices, Color col)
{
    for (int i = 0; i < rings; i++) {
        float t0 = PI * i / rings, t1 = PI * (i + 1) / rings;
        for (int j = 0; j < slices; j++) {
            float p0 = 2 * PI * j / slices, p1 = 2 * PI * (j + 1) / slices;
            #define SP(t, p) (Vector3){ c.x + r * sinf(t) * cosf(p), c.y + r * cosf(t), c.z + r * sinf(t) * sinf(p) }
            Vector3 a = SP(t0, p0), b = SP(t0, p1), d = SP(t1, p0), e = SP(t1, p1);
            #undef SP
            if (i > 0) MBTri(m, a, b, e, col);
            if (i < rings - 1) MBTri(m, a, e, d, col);
        }
    }
}
// 太さの変わる筒（側面とふた）
static void MBCyl(MeshB *m, Vector3 a, Vector3 b, float ra, float rb, int sl, Color col)
{
    Vector3 ax = Vector3Normalize(Vector3Subtract(b, a));
    Vector3 u = fabsf(ax.y) < 0.9f ? Vector3Normalize(Vector3CrossProduct(ax, (Vector3){ 0, 1, 0 })) : (Vector3){ 1, 0, 0 };
    Vector3 w = Vector3CrossProduct(ax, u);
    for (int j = 0; j < sl; j++) {
        float p0 = 2 * PI * j / sl, p1 = 2 * PI * (j + 1) / sl;
        Vector3 d0 = Vector3Add(Vector3Scale(u, cosf(p0)), Vector3Scale(w, sinf(p0)));
        Vector3 d1 = Vector3Add(Vector3Scale(u, cosf(p1)), Vector3Scale(w, sinf(p1)));
        Vector3 a0 = Vector3Add(a, Vector3Scale(d0, ra)), a1 = Vector3Add(a, Vector3Scale(d1, ra));
        Vector3 b0 = Vector3Add(b, Vector3Scale(d0, rb)), b1 = Vector3Add(b, Vector3Scale(d1, rb));
        MBQuad(m, a0, a1, b1, b0, col);
        MBTri(m, b, b0, b1, col);
    }
}

// 座った観客 1 人。p：座面、f：顔の向き（コートの方）、r：右
static void BuildFan(MeshB *m, const Fan *fn, unsigned int *rs)
{
    #define RND() ((*rs = *rs * 1103515245u + 12345u) >> 8 & 0xffff) / 65535.0f
    Vector3 p = fn->p, f = fn->f, r = fn->r, up = { 0, 1, 0 };
    #define AT(fw, rt, y) Vector3Add(p, Vector3Add(Vector3Scale(f, (fw)), Vector3Add(Vector3Scale(r, (rt)), Vector3Scale(up, (y)))))
    const Color hairs[] = { { 40, 30, 25, 255 }, { 90, 60, 35, 255 }, { 200, 170, 110, 255 }, { 150, 150, 150, 255 }, { 20, 20, 20, 255 }, { 120, 60, 30, 255 } };
    const Color pants[] = { { 50, 55, 70, 255 }, { 200, 190, 170, 255 }, { 30, 30, 35, 255 }, { 80, 90, 120, 255 } };
    Color hair = hairs[(int)(RND() * 5.99f)], leg = pants[(int)(RND() * 3.99f)];
    float w = 0.85f + 0.3f * RND();   // 体格
    Color dark = { 30, 25, 25, 255 };
    // 脚：太ももは前へ、すねは下の段へ
    for (int s = -1; s <= 1; s += 2) {
        MBBox(m, AT(0.18f, s * 0.09f * w, 0.07f), Vector3Scale(f, 0.20f), Vector3Scale(up, 0.06f), Vector3Scale(r, 0.065f * w), leg);
        MBBox(m, AT(0.38f, s * 0.09f * w, -0.17f), Vector3Scale(f, 0.055f), Vector3Scale(up, 0.22f), Vector3Scale(r, 0.055f), leg);
    }
    // 胴：腰から肩へ（シャツ）。肩
    MBCyl(m, AT(-0.02f, 0, 0.02f), AT(0.0f, 0, 0.46f), 0.13f * w, 0.16f * w, 8, fn->shirt);
    MBBox(m, AT(0.0f, 0, 0.47f), Vector3Scale(f, 0.08f), Vector3Scale(up, 0.045f), Vector3Scale(r, 0.20f * w), fn->shirt);
    // 腕：肩から膝の上へ（袖と手）
    for (int s = -1; s <= 1; s += 2) {
        Vector3 sh = AT(0.0f, s * 0.19f * w, 0.44f), el = AT(0.08f, s * 0.21f * w, 0.20f), hd = AT(0.26f, s * 0.12f * w, 0.14f);
        MBCyl(m, sh, el, 0.055f, 0.048f, 6, fn->shirt);
        MBCyl(m, el, hd, 0.042f, 0.036f, 6, fn->skin);
    }
    // 首と頭。髪（後ろと上）、帽子の人も。顔：目・口・眉
    MBCyl(m, AT(0, 0, 0.48f), AT(0.01f, 0, 0.58f), 0.045f, 0.045f, 6, fn->skin);
    Vector3 hc = AT(0.02f, 0, 0.68f);
    MBSphere(m, hc, 0.105f, 6, 8, fn->skin);
    float hat = RND();
    if (hat < 0.15f) {   // キャップ
        Color cap = fn->shirt.r > 200 && fn->shirt.g > 200 ? (Color){ 30, 50, 110, 255 } : (Color){ 245, 245, 245, 255 };
        MBCyl(m, AT(0.0f, 0, 0.71f), AT(0.0f, 0, 0.79f), 0.112f, 0.10f, 8, cap);
        MBBox(m, AT(0.13f, 0, 0.725f), Vector3Scale(f, 0.07f), Vector3Scale(up, 0.008f), Vector3Scale(r, 0.08f), cap);
    } else if (hat < 0.22f) {   // つば広の帽子
        Color sh = { 235, 225, 200, 255 };
        MBCyl(m, AT(0.0f, 0, 0.72f), AT(0.0f, 0, 0.81f), 0.11f, 0.10f, 8, sh);
        MBCyl(m, AT(0.0f, 0, 0.72f), AT(0.0f, 0, 0.73f), 0.19f, 0.19f, 10, sh);
    } else if (RND() > 0.08f) {   // 髪（たまに坊主・はげ）
        MBSphere(m, AT(-0.025f, 0, 0.70f), 0.108f, 6, 8, hair);
        if (RND() < 0.35f) MBSphere(m, AT(-0.07f, 0, 0.60f), 0.09f, 5, 7, hair);   // 長い髪
    }
    Vector3 fc = AT(0.02f + 0.098f, 0, 0.68f);
    if (RND() < 0.12f) {   // サングラス
        MBBox(m, Vector3Add(fc, Vector3Scale(up, 0.02f)), Vector3Scale(f, 0.012f), Vector3Scale(up, 0.018f), Vector3Scale(r, 0.065f), dark);
    } else {
        for (int s = -1; s <= 1; s += 2) {
            MBBox(m, Vector3Add(fc, Vector3Add(Vector3Scale(r, s * 0.036f), Vector3Scale(up, 0.018f))), Vector3Scale(f, 0.012f), Vector3Scale(up, 0.012f), Vector3Scale(r, 0.011f), dark);       // 目
            MBBox(m, Vector3Add(Vector3Add(fc, Vector3Scale(f, -0.004f)), Vector3Add(Vector3Scale(r, s * 0.036f), Vector3Scale(up, 0.043f))), Vector3Scale(f, 0.01f), Vector3Scale(up, 0.006f), Vector3Scale(r, 0.02f), hair);   // 眉
        }
    }
    MBBox(m, Vector3Add(Vector3Add(fc, Vector3Scale(f, -0.012f)), Vector3Scale(up, -0.045f)), Vector3Scale(f, 0.01f), Vector3Scale(up, 0.008f), Vector3Scale(r, 0.028f), (Color){ 150, 70, 70, 255 });   // 口
    MBBox(m, Vector3Add(fc, Vector3Add(Vector3Scale(f, 0.012f), Vector3Scale(up, -0.008f))), Vector3Scale(f, 0.02f), Vector3Scale(up, 0.022f), Vector3Scale(r, 0.012f), fn->skin);   // 鼻
    #undef AT
    #undef RND
}

float gCrowdFill = 0.88f;   // 観客の入り（0〜1）。大会の格・ラウンド・選手の人気で変える（シーズン）
static void BuildFans(void)
{
    static float builtFill = -1.0f;
    if (gFanCount && fabsf(builtFill - gCrowdFill) < 0.02f) return;
    if (gCrowdOk) { for (int i = 0; i < 3; i++) UnloadModel(gCrowd[i]); gCrowdOk = false; }   // 入りが変わった：作り直す
    gFanCount = 0; builtFill = gCrowdFill;
    unsigned int r = 12345;
    #define RND() ((r = r * 1103515245u + 12345u) >> 8 & 0xffff) / 65535.0f
    gStandX0 = DOUBLES_W * 0.5f + 5.5f;
    gStandZ0 = HALF_LEN + 6.4f;
    const Color shirts[] = { { 230, 230, 235, 255 }, { 40, 60, 120, 255 }, { 200, 50, 50, 255 }, { 250, 210, 60, 255 }, { 60, 140, 80, 255 },
                             { 30, 30, 35, 255 }, { 120, 170, 220, 255 }, { 240, 150, 170, 255 }, { 150, 110, 70, 255 }, { 245, 245, 245, 255 } };
    const Color skins[] = { { 240, 205, 170, 255 }, { 225, 180, 140, 255 }, { 190, 140, 100, 255 }, { 140, 95, 65, 255 }, { 250, 220, 190, 255 } };
    MeshB mb[3] = { 0 };
    for (int side = 0; side < 3; side++) {      // 0 = 左, 1 = 右, 2 = 奥
        Vector3 f = side == 0 ? (Vector3){ 1, 0, 0 } : side == 1 ? (Vector3){ -1, 0, 0 } : (Vector3){ 0, 0, 1 };
        Vector3 rt = Vector3CrossProduct(f, (Vector3){ 0, 1, 0 });   // 顔の向きから見た右
        for (int row = 0; row < STAND_ROWS; row++) {
            float len = side < 2 ? 36.0f : 2.0f * (gStandX0 - 0.5f);
            int n = (int)(len / 0.62f);
            for (int i = 0; i < n && gFanCount < FAN_MAX; i++) {
                {   // 空席：入りが少ないほど増える。後ろの段と端の席から空く（いい席から埋まる）
                    float rowK = (float)row / (STAND_ROWS - 1), endK = fabsf((-len * 0.5f + (i + 0.5f) * len / n) / (len * 0.5f));
                    float keep = gCrowdFill * (1.18f - 0.40f * rowK) * (1.12f - (side < 2 ? 0.30f : 0.10f) * endK);
                    if (RND() > keep) continue;
                }
                float u = -len * 0.5f + (i + 0.5f) * len / n;
                float out = 0.65f + row * STAND_STEP, y = 0.75f + row * STAND_RISE;   // 段の後ろ寄りに座る
                Vector3 p = side == 0 ? (Vector3){ -(gStandX0 + out), y, u } : side == 1 ? (Vector3){ gStandX0 + out, y, u }
                                      : (Vector3){ u, y, -(gStandZ0 + out) };
                Fan fn = { p, f, rt, shirts[(int)(RND() * 9.99f)], skins[(int)(RND() * 4.99f)], RND() * 6.28f };
                gFans[gFanCount++] = fn;
                BuildFan(&mb[side], &fn, &r);
            }
        }
    }
    #undef RND
    for (int i = 0; i < 3; i++) {
        Mesh mesh = { 0 };
        mesh.vertexCount = mb[i].count; mesh.triangleCount = mb[i].count / 3;
        mesh.vertices = mb[i].v; mesh.normals = mb[i].n; mesh.colors = mb[i].c;
        UploadMesh(&mesh, false);
        gCrowd[i] = LoadModelFromMesh(mesh);
    }
    gCrowdOk = true;
}

// 簡単な人（審判・線審・ボールキッズ）。base：足元（座っているなら椅子の座面の下の床）、f：顔の向き
//   pose 0 = 立つ、1 = 椅子に座る、2 = しゃがむ。armOut：右腕を横へ伸ばす（アウトのコール）
static void DrawPerson(Vector3 base, Vector3 f, int pose, Color shirt, Color pants, Color cap, Color skin, float armOut, Vector3 lookAt)
{
    Vector3 up = { 0, 1, 0 }, r = Vector3CrossProduct(f, up);
    #define AT(fw, rt, y) Vector3Add(base, Vector3Add(Vector3Scale(f, (fw)), Vector3Add(Vector3Scale(r, (rt)), Vector3Scale(up, (y)))))
    float hipY = pose == 0 ? 0.90f : pose == 1 ? 0.48f : 0.42f;
    for (int s = -1; s <= 1; s += 2) {
        Vector3 hip = AT(0, s * 0.10f, hipY), kn, ft;
        if (pose == 0)      { kn = AT(0.02f, s * 0.11f, 0.47f); ft = AT(0, s * 0.12f, 0.06f); }
        else if (pose == 1) { kn = AT(0.42f, s * 0.12f, 0.50f); ft = AT(0.46f, s * 0.12f, 0.06f); }
        else                { kn = AT(0.35f, s * 0.14f, s < 0 ? 0.50f : 0.12f); ft = AT(s < 0 ? 0.30f : -0.15f, s * 0.14f, 0.06f); }   // 片膝をつく
        DrawCylinderEx(hip, kn, 0.075f, 0.062f, 8, pants);
        DrawCylinderEx(kn, ft, 0.060f, 0.050f, 8, pants);
        DrawSphere(kn, 0.062f, pants);
        DrawCube(Vector3Add(ft, Vector3Scale(f, 0.06f)), fabsf(f.x) * 0.22f + fabsf(r.x) * 0.10f, 0.08f, fabsf(f.z) * 0.22f + fabsf(r.z) * 0.10f, (Color){ 30, 30, 30, 255 });
    }
    Vector3 hip = AT(0, 0, hipY), chest = AT(pose == 2 ? 0.10f : 0.02f, 0, hipY + 0.48f);
    DrawCylinderEx(hip, chest, 0.16f, 0.19f, 10, shirt);
    DrawCylinderEx(Vector3Add(chest, Vector3Scale(r, -0.21f)), Vector3Add(chest, Vector3Scale(r, 0.21f)), 0.075f, 0.075f, 8, shirt);
    for (int s = -1; s <= 1; s += 2) {
        Vector3 sh = Vector3Add(chest, Vector3Scale(r, s * 0.21f)), el, hd;
        if (s > 0 && armOut > 0.0f) {   // 右腕を横へまっすぐ伸ばす（アウト！）
            el = Vector3Add(sh, Vector3Add(Vector3Scale(r, 0.30f * armOut), Vector3Scale(up, -0.28f * (1.0f - armOut))));
            hd = Vector3Add(sh, Vector3Add(Vector3Scale(r, 0.60f * armOut), Vector3Scale(up, -0.55f * (1.0f - armOut) + 0.05f * armOut)));
        } else if (pose == 1) { el = Vector3Add(sh, (Vector3){ 0, -0.28f, 0 }); el = Vector3Add(el, Vector3Scale(f, 0.08f)); hd = AT(0.36f, s * 0.13f, hipY + 0.10f); }
        else                  { el = Vector3Add(sh, (Vector3){ 0, -0.28f, 0 }); hd = Vector3Add(el, Vector3Add((Vector3){ 0, -0.24f, 0 }, Vector3Scale(f, pose == 2 ? 0.20f : 0.04f))); }
        DrawCylinderEx(sh, el, 0.05f, 0.045f, 6, shirt);
        DrawCylinderEx(el, hd, 0.042f, 0.038f, 6, armOut > 0.0f && s > 0 ? shirt : skin);
        DrawSphereEx(hd, 0.045f, 4, 6, skin);
    }
    Vector3 head = AT(pose == 2 ? 0.12f : 0.03f, 0, hipY + 0.73f);
    DrawCylinderEx(chest, head, 0.05f, 0.05f, 6, skin);
    DrawSphereEx(head, 0.11f, 6, 8, skin);
    // 顔の向き：球を見る
    Vector3 lk = Vector3Subtract(lookAt, head); lk.y = 0;
    Vector3 ff = Vector3Length(lk) > 0.01f ? Vector3Normalize(lk) : f;
    if (Vector3DotProduct(ff, f) < 0.0f) ff = Vector3Normalize(Vector3Add(ff, Vector3Scale(f, 1.2f)));   // 真後ろは向かない
    DrawSphereEx(Vector3Add(head, Vector3Add(Vector3Scale(ff, -0.03f), (Vector3){ 0, 0.03f, 0 })), 0.105f, 6, 8, (Color){ 70, 55, 45, 255 });   // 髪
    if (cap.a) {
        DrawCylinderEx(Vector3Add(head, (Vector3){ 0, 0.03f, 0 }), Vector3Add(head, (Vector3){ 0, 0.12f, 0 }), 0.118f, 0.105f, 10, cap);
        DrawCube(Vector3Add(head, Vector3Add(Vector3Scale(ff, 0.15f), (Vector3){ 0, 0.045f, 0 })), 0.12f, 0.015f, 0.12f, cap);   // つば
    }
    Vector3 fc = Vector3Add(head, Vector3Scale(ff, 0.10f));
    Vector3 rr = Vector3CrossProduct(ff, up);
    for (int s = -1; s <= 1; s += 2) DrawSphereEx(Vector3Add(fc, Vector3Add(Vector3Scale(rr, s * 0.035f), (Vector3){ 0, 0.02f, 0 })), 0.014f, 3, 4, (Color){ 30, 25, 25, 255 });
    DrawSphereEx(Vector3Add(fc, Vector3Scale(ff, 0.01f)), 0.022f, 3, 4, skin);
    #undef AT
}

// ---- 奥の壁の看板とスピードメーター ----
//   看板は架空の広告（実在の会社ではない）。スピードメーターは最後のサーブの速さを電光で出す
#define AD_COUNT 4
static RenderTexture2D gAdRT[AD_COUNT], gSpeedRT;
static bool gBoardsOk = false;
static int  gSpeedShown = -1;
void InitBoards(void)
{
    static const char *NAME[AD_COUNT] = { "ACE WATER", "TOPSPIN BANK", "DEUCE MOTORS", "SLICE AIRWAYS" };
    static const char *SUB[AD_COUNT]  = { "stay cool on court", "spin your savings", "drive to the net", "fly over the net" };
    static const Color BG[AD_COUNT] = { { 20, 110, 190, 255 }, { 200, 40, 50, 255 }, { 30, 30, 35, 255 }, { 240, 240, 245, 255 } };
    static const Color FG[AD_COUNT] = { { 255, 255, 255, 255 }, { 255, 230, 120, 255 }, { 120, 220, 255, 255 }, { 20, 60, 140, 255 } };
    for (int i = 0; i < AD_COUNT; i++) {
        gAdRT[i] = LoadRenderTexture(512, 128);
        BeginTextureMode(gAdRT[i]);
        ClearBackground(BG[i]);
        int lang = gLang; gLang = LANG_EN;   // 看板は英語の字（ドット絵の字）で
        DrawText(NAME[i], 256 - MeasureText(NAME[i], 54) / 2, 18, 54, FG[i]);
        DrawText(SUB[i], 256 - MeasureText(SUB[i], 24) / 2, 86, 24, Fade(FG[i], 0.8f));
        gLang = lang;
        EndTextureMode();
        SetTextureFilter(gAdRT[i].texture, TEXTURE_FILTER_BILINEAR);
    }
    gSpeedRT = LoadRenderTexture(512, 128);
    gBoardsOk = true;
    UpdateSpeedBoard(0);
}
// スピードメーターの数字を書き直す（描画の前に呼ぶ）。kmh が 0 なら「---」
void UpdateSpeedBoard(int kmh)
{
    if (!gBoardsOk || kmh == gSpeedShown) return;
    gSpeedShown = kmh;
    BeginTextureMode(gSpeedRT);
    ClearBackground((Color){ 12, 12, 14, 255 });
    int lang = gLang; gLang = LANG_EN;
    Color led = { 255, 200, 40, 255 };
    DrawText("SERVE SPEED", 256 - MeasureText("SERVE SPEED", 22) / 2, 8, 22, Fade(led, 0.8f));
    const char *v = kmh > 0 ? TextFormat("%d KM/H", kmh) : "---";
    DrawText(v, 256 - MeasureText(v, 70) / 2, 40, 70, led);
    gLang = lang;
    EndTextureMode();
}
// 奥の壁（z = zWall、コート側を向く面）に絵を貼る。描画用のテクスチャは上下が逆なので、縦の座標を反転する
static void WallQuad(Texture2D tex, float cx, float w, float zWall, float y0, float y1)
{
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    rlNormal3f(0.0f, 0.0f, 1.0f);
    rlTexCoord2f(0.0f, 0.0f); rlVertex3f(cx - w * 0.5f, y0, zWall);
    rlTexCoord2f(1.0f, 0.0f); rlVertex3f(cx + w * 0.5f, y0, zWall);
    rlTexCoord2f(1.0f, 1.0f); rlVertex3f(cx + w * 0.5f, y1, zWall);
    rlTexCoord2f(0.0f, 1.0f); rlVertex3f(cx - w * 0.5f, y1, zWall);
    rlEnd();
    rlSetTexture(0);
}

static void DrawLightTowers(Vector3 camPos);
void DrawStadium(Vector3 camPos, Vector3 ballPos, float excite, float time, Vector3 callPos, float callT)
{
    BuildFans();
    Color wall = gSurface == SURF_HARD ? (Color){ 30, 60, 120, 255 } : (Color){ 25, 70, 45, 255 };
    Color step = { 150, 150, 155, 255 }, step2 = { 135, 135, 140, 255 };
    // カメラがその席より外にいたら、その席は描かない
    bool showL = camPos.x > -gStandX0, showR = camPos.x < gStandX0, showB = camPos.z > -gStandZ0;
    float H = STAND_ROWS * STAND_RISE, D = STAND_ROWS * STAND_STEP;
    for (int s = -1; s <= 1; s += 2) {
        if ((s < 0 && !showL) || (s > 0 && !showR)) continue;
        DrawCube((Vector3){ s * (gStandX0 - 0.1f), 0.6f, 0 }, 0.2f, 1.2f, 36.0f, wall);
        for (int row = 0; row < STAND_ROWS; row++)
            DrawCube((Vector3){ s * (gStandX0 + 0.5f + row * STAND_STEP), (0.75f + row * STAND_RISE) * 0.5f, 0 },
                     STAND_STEP, 0.75f + row * STAND_RISE, 36.0f, row % 2 ? step : step2);
        DrawCube((Vector3){ s * (gStandX0 + 0.5f + D), H + 1.0f, 0 }, 0.3f, 2.0f, 36.0f, wall);   // 一番上の壁
    }
    if (showB) {
        float w = 2.0f * gStandX0;
        DrawCube((Vector3){ 0, 0.6f, -(gStandZ0 - 0.1f) }, w, 1.2f, 0.2f, wall);
        if (gBoardsOk) {   // 壁の看板（左右に 2 枚ずつ）と真ん中のスピードメーター
            float zf = -(gStandZ0 - 0.21f);
            const float AX[AD_COUNT] = { -8.55f, -4.30f, 4.30f, 8.55f };
            for (int i = 0; i < AD_COUNT; i++) WallQuad(gAdRT[i].texture, AX[i], 4.1f, zf, 0.08f, 1.12f);
            WallQuad(gSpeedRT.texture, 0.0f, 4.1f, zf, 0.08f, 1.12f);
        }
        for (int row = 0; row < STAND_ROWS; row++)
            DrawCube((Vector3){ 0, (0.75f + row * STAND_RISE) * 0.5f, -(gStandZ0 + 0.5f + row * STAND_STEP) },
                     w, 0.75f + row * STAND_RISE, STAND_STEP, row % 2 ? step : step2);
        DrawCube((Vector3){ 0, H + 1.0f, -(gStandZ0 + 0.5f + D) }, w, 2.0f, 0.3f, wall);
    }
    DrawLightTowers(camPos);
    // 観客（席ごとのモデル）。盛り上がると少し弾む
    if (gCrowdOk) {
        bool show[3] = { showL, showR, showB };
        for (int i = 0; i < 3; i++)
            if (show[i]) DrawModel(gCrowd[i], (Vector3){ 0, excite * 0.04f * fabsf(sinf(time * 8.0f + i)), 0 }, 1.0f, WHITE);
    }
    // 盛り上がったら：半分くらいの人が両手を上げて拍手する
    if (excite > 0.05f) {
        for (int i = 0; i < gFanCount; i++) {
            const Fan *f = &gFans[i];
            if ((f->p.x < -gStandX0 && !showL) || (f->p.x > gStandX0 && !showR) || (f->p.z < -gStandZ0 && !showB)) continue;
            float up = excite * (0.5f + 0.5f * sinf(f->seed * 3.0f));
            if (up < 0.45f) continue;
            float cl = 0.06f * sinf(time * 14.0f + f->seed * 4.0f);
            for (int s = -1; s <= 1; s += 2) {
                Vector3 sh = Vector3Add(f->p, Vector3Add(Vector3Scale(f->r, s * 0.19f), (Vector3){ 0, 0.47f, 0 }));
                Vector3 hd = Vector3Add(f->p, Vector3Add(Vector3Add(Vector3Scale(f->r, s * (0.08f + cl)), Vector3Scale(f->f, 0.12f)), (Vector3){ 0, 1.02f, 0 }));
                DrawCylinderEx(sh, hd, 0.05f, 0.04f, 5, f->shirt);
                DrawSphereEx(hd, 0.045f, 3, 5, f->skin);
            }
        }
    }

    // 審判台：ネットの横（gUmpSide の側。コートチェンジのたびに反対側になる）。審判は座って、頭で球を追う
    Color uniform = { 235, 230, 215, 255 }, uniPants = { 40, 45, 70, 255 }, uniCap = { 40, 45, 70, 255 }, skin = { 230, 195, 160, 255 };
    float fs = -(float)gUmpSide;   // 審判台からコートを向く向き（x）
    {
        float ux = gUmpSide * (NET_POST_X + 1.0f);
        Color metal = { 70, 75, 80, 255 };
        for (int i = 0; i < 4; i++) {
            float lx = ux + ((i & 1) ? 0.40f : -0.40f), lz = (i & 2) ? 0.40f : -0.40f;
            DrawCylinderEx((Vector3){ lx, 0, lz }, (Vector3){ lx, 2.0f, lz * 0.9f }, 0.04f, 0.035f, 6, metal);
        }
        for (int k = 1; k <= 4; k++) DrawCube((Vector3){ ux - 0.41f * fs, k * 0.42f, 0 }, 0.05f, 0.04f, 0.7f, metal);   // はしご
        DrawCube((Vector3){ ux, 2.02f, 0 }, 0.90f, 0.06f, 0.90f, metal);                                    // 台
        DrawCube((Vector3){ ux + 0.44f * fs, 2.30f, 0 }, 0.05f, 0.50f, 0.90f, wall);                         // 前の囲い
        DrawCube((Vector3){ ux - 0.30f * fs, 2.45f, 0 }, 0.08f, 0.85f, 0.60f, metal);                        // 背もたれ
        DrawPerson((Vector3){ ux - 0.12f * fs, 2.05f, 0 }, (Vector3){ fs, 0, 0 }, 1, uniform, uniPants, uniCap, skin, 0.0f, ballPos);
        // 選手のベンチ：審判台の両側。コートを向いて座る。ベンチの横にタオルと飲み物
        for (int e = -1; e <= 1; e += 2) {
            float bx = gUmpSide * (NET_POST_X + 1.5f), bz = e * 2.3f;
            Color seat = { 230, 232, 236, 255 }, frame = { 60, 64, 72, 255 };
            DrawCube((Vector3){ bx, 0.44f, bz }, 0.50f, 0.06f, 1.4f, seat);
            DrawCube((Vector3){ bx - 0.24f * fs, 0.75f, bz }, 0.05f, 0.55f, 1.4f, seat);   // 背もたれ
            for (int k = -1; k <= 1; k += 2) DrawCube((Vector3){ bx, 0.21f, bz + k * 0.62f }, 0.45f, 0.42f, 0.05f, frame);
            DrawCube((Vector3){ bx + 0.05f * fs, 0.50f, bz + 0.45f * e }, 0.30f, 0.05f, 0.22f, (Color){ 250, 250, 250, 255 });   // タオル
            for (int k = 0; k < 2; k++)   // 飲み物のボトル
                DrawCylinder((Vector3){ bx + 0.38f * fs, 0.0f, bz - 0.55f * e + k * 0.12f }, 0.035f, 0.035f, 0.24f, 8, k ? (Color){ 60, 140, 220, 255 } : (Color){ 240, 120, 40, 255 });
        }
    }
    // 線審：コートのまわりの椅子に座る。アウトのときは、球に一番近い線審が立って右腕を横へ伸ばす
    {
        Vector3 judges[12];
        Vector3 facing[12];
        int nj = 0;
        float bz = HALF_LEN + 5.4f, sxw = gStandX0 - 0.7f, sx = SINGLES_W * 0.5f;
        for (int e = -1; e <= 1; e += 2) {   // 両方のベースラインの後ろ（サイドラインの延長）
            for (int s = -1; s <= 1; s += 2) { judges[nj] = (Vector3){ s * sx, 0, e * bz }; facing[nj++] = (Vector3){ 0, 0, (float)-e }; }
        }
        for (int s = -1; s <= 1; s += 2)     // 横の壁際（ベースラインとサービスラインの延長）
            for (int e = -1; e <= 1; e += 2) {
                judges[nj] = (Vector3){ s * sxw, 0, e * HALF_LEN }; facing[nj++] = (Vector3){ (float)-s, 0, 0 };
                judges[nj] = (Vector3){ s * sxw, 0, e * SERVICE_Z }; facing[nj++] = (Vector3){ (float)-s, 0, 0 };
            }
        int caller = -1;
        if (callT > 0.0f) {
            float best = 1e9f;
            for (int i = 0; i < nj; i++) { float d = Vector3Distance(judges[i], (Vector3){ callPos.x, 0, callPos.z }); if (d < best) { best = d; caller = i; } }
        }
        for (int i = 0; i < nj; i++) {
            if (judges[i].z > camPos.z - 2.5f) continue;   // カメラの手前（すぐ前）は描かない
            if (Vector3Distance(judges[i], (Vector3){ camPos.x, 0, camPos.z }) < 7.0f) continue;   // 横から見るとき、カメラのすぐ前の線審は描かない
            if ((judges[i].x < -gStandX0 + 1.0f && !showL) || (judges[i].x > gStandX0 - 1.0f && !showR)) continue;
            bool call = i == caller;
            float arm = call ? Clamp01((1.6f - callT) / 0.15f) * Clamp01(callT / 0.3f) : 0.0f;
            if (!call) {   // 椅子
                Vector3 c = Vector3Add(judges[i], Vector3Scale(facing[i], -0.05f));
                DrawCube((Vector3){ c.x, 0.45f, c.z }, 0.45f, 0.06f, 0.45f, (Color){ 60, 60, 65, 255 });
                DrawCube(Vector3Add((Vector3){ c.x, 0.75f, c.z }, Vector3Scale(facing[i], -0.22f)), fabsf(facing[i].z) * 0.45f + 0.05f, 0.6f, fabsf(facing[i].x) * 0.45f + 0.05f, (Color){ 60, 60, 65, 255 });
            }
            DrawPerson(judges[i], facing[i], call ? 0 : 1, uniform, uniPants, uniCap, skin, arm, ballPos);
        }
    }
    // ボールキッズ：ネットの両端にしゃがむ
    {
        Color kid = { 110, 60, 150, 255 }, kidPants = { 40, 40, 50, 255 };
        if (!PigeonKidOut())   // ハトを追い払いに出ている間は、DrawPigeon が走る姿を描く
            DrawPerson((Vector3){ gUmpSide * (NET_POST_X + 0.3f), 0, 0.9f }, (Vector3){ fs, 0, 0 }, 2, kid, kidPants, (Color){ 0 }, (Color){ 225, 185, 150, 255 }, 0.0f, ballPos);
        DrawPerson((Vector3){ -gUmpSide * (NET_POST_X + 0.6f), 0, -0.6f }, (Vector3){ -fs, 0, 0 }, 2, kid, kidPants, (Color){ 0 }, (Color){ 200, 150, 115, 255 }, 0.0f, ballPos);
    }
}

// ---- 鳥（ハト・カモメ）：pos は足元、yaw は向き、wing は羽ばたきの位相、peck はつつく（0〜1） ----
static void DrawBird(Vector3 pos, float yaw, float wing, float peck, bool flying, float S, Color grey, Color dark, Color neck)
{
    Vector3 f = { sinf(yaw), 0.0f, cosf(yaw) }, up = { 0, 1, 0 }, r = Vector3CrossProduct(f, up);
    Vector3 base = pos;
    #define PG(fw, rt, y) Vector3Add(base, Vector3Add(Vector3Scale(f, (fw) * S), Vector3Add(Vector3Scale(r, (rt) * S), Vector3Scale(up, (y) * S))))
    Color pink = { 220, 120, 130, 255 };
    if (!flying) for (int s = -1; s <= 1; s += 2) DrawCylinderEx(PG(0.0f, s * 0.03f, 0.0f), PG(0.0f, s * 0.03f, 0.07f), 0.006f * S, 0.006f * S, 6, pink);   // 足
    float tilt = flying ? 0.0f : -0.02f;
    LitBlob(PG(0.0f, 0.0f, 0.13f + tilt), f, r, up, 0.13f * S, 0.075f * S, 0.075f * S, grey);         // 胴
    DrawCylinderEx(PG(-0.12f, 0.0f, 0.14f), PG(-0.22f, 0.0f, 0.12f), 0.045f * S, 0.02f * S, 8, dark);  // 尾
    float pk = peck;
    Vector3 hd = PG(0.12f + 0.05f * pk, 0.0f, 0.24f - 0.13f * pk);
    DrawCylinderEx(PG(0.08f, 0.0f, 0.17f), hd, 0.045f * S, 0.035f * S, 8, neck);                     // 首
    DrawSphere(hd, 0.042f * S, grey);                                                                  // 頭
    DrawCylinderEx(Vector3Add(hd, Vector3Scale(f, 0.03f * S)), Vector3Add(hd, Vector3Add(Vector3Scale(f, 0.065f * S), Vector3Scale(up, -0.01f * S))), 0.010f * S, 0.003f * S, 6, (Color){ 60, 55, 50, 255 });   // くちばし
    for (int s = -1; s <= 1; s += 2) {   // 羽：止まっているときはたたみ、飛ぶときは羽ばたく
        float a = flying ? 0.9f * sinf(wing) : 0.0f;
        Vector3 root = PG(0.0f, s * 0.05f, 0.16f);
        Vector3 tip = flying ? Vector3Add(root, Vector3Add(Vector3Scale(r, s * 0.20f * S * cosf(a)), Vector3Scale(up, 0.20f * S * sinf(a))))
                             : PG(-0.10f, s * 0.07f, 0.15f);
        DrawCylinderEx(root, tip, 0.035f * S, 0.012f * S, 8, dark);
    }
    #undef PG
}

// ---- ハト（コートに降りてくる）と、追い払うボールキッズ ----
void DrawPigeon(void)
{
    const Pigeon *p = &gPigeon;
    if (!p->on) return;
    DrawBird(Vector3Add(p->pos, (Vector3){ 0, p->hop, 0 }), p->yaw, p->wing, p->peck, p->phase != 1, 1.8f,
             (Color){ 120, 125, 140, 255 }, (Color){ 70, 72, 85, 255 }, (Color){ 90, 130, 115, 255 });
    // 追い払うボールキッズ：走る（体が上下に弾む）
    if (p->kidPhase == 1 || p->kidPhase == 2) {
        Vector3 kf = { sinf(p->kidYaw), 0.0f, cosf(p->kidYaw) };
        Vector3 kb = Vector3Add(p->kid, (Vector3){ 0, 0.04f * fabsf(sinf(p->kidRun)), 0 });
        DrawPerson(kb, kf, 0, (Color){ 110, 60, 150, 255 }, (Color){ 40, 40, 50, 255 }, (Color){ 0 }, (Color){ 225, 185, 150, 255 },
                   p->kidPhase == 1 ? 0.6f + 0.4f * sinf(p->kidRun) : 0.0f, p->pos);   // 走りながら腕を振って追い払う
    }
}

// ================= ハプニングコートの物 =================
static void DrawDog(const HapObj *o)
{
    Vector3 f = { sinf(o->yaw), 0, cosf(o->yaw) }, up = { 0, 1, 0 }, r = Vector3CrossProduct(f, up);
    float run = o->anim * 16.0f, bob = 0.03f * fabsf(sinf(run));
    Vector3 c = Vector3Add(o->pos, (Vector3){ 0, 0.36f + bob, 0 });
    Color fur = o->col, dark = { 90, 55, 30, 255 };
    LitBlob(c, f, r, up, 0.30f, 0.13f, 0.14f, fur);                                         // 胴
    Vector3 hd = Vector3Add(c, Vector3Add(Vector3Scale(f, 0.30f), Vector3Scale(up, 0.14f)));
    DrawSphere(hd, 0.11f, fur);                                                              // 頭
    DrawCylinderEx(hd, Vector3Add(hd, Vector3Add(Vector3Scale(f, 0.13f), Vector3Scale(up, -0.03f))), 0.06f, 0.045f, 8, fur);   // 鼻先
    DrawSphere(Vector3Add(hd, Vector3Add(Vector3Scale(f, 0.13f), Vector3Scale(up, -0.02f))), 0.025f, (Color){ 30, 25, 25, 255 });
    for (int s = -1; s <= 1; s += 2) {
        DrawCylinderEx(Vector3Add(hd, Vector3Scale(r, s * 0.07f)), Vector3Add(hd, Vector3Add(Vector3Scale(r, s * 0.11f), Vector3Scale(up, -0.12f))), 0.04f, 0.02f, 6, dark);   // 耳
        for (int e = -1; e <= 1; e += 2) {   // 足：走る
            float sw = 0.12f * sinf(run + (s * e > 0 ? 0.0f : PI));
            Vector3 hip = Vector3Add(c, Vector3Add(Vector3Scale(f, e * 0.18f), Vector3Scale(r, s * 0.08f)));
            DrawCylinderEx(hip, Vector3Add(hip, Vector3Add(Vector3Scale(f, sw), Vector3Scale(up, -0.34f - bob))), 0.035f, 0.03f, 6, fur);
        }
    }
    DrawCylinderEx(Vector3Add(c, Vector3Scale(f, -0.28f)), Vector3Add(c, Vector3Add(Vector3Scale(f, -0.42f), Vector3Add(Vector3Scale(up, 0.16f), Vector3Scale(r, 0.08f * sinf(o->anim * 25.0f))))), 0.03f, 0.015f, 6, fur);   // しっぽを振る
}
static void DrawMascot(const HapObj *o)
{
    Vector3 f = { sinf(o->yaw), 0, cosf(o->yaw) }, up = { 0, 1, 0 }, r = Vector3CrossProduct(f, up);
    float run = o->anim * 11.0f, bob = 0.07f * fabsf(sinf(run)), lean = o->state == 1 ? -0.25f : 0.0f;
    Vector3 c = Vector3Add(o->pos, (Vector3){ 0, 1.05f + bob, 0 });
    Color body = o->col, orange = { 245, 140, 30, 255 };
    for (int s = -1; s <= 1; s += 2) {   // 足
        Vector3 hip = Vector3Add(c, Vector3Add(Vector3Scale(r, s * 0.2f), Vector3Scale(up, -0.35f)));
        Vector3 ft = Vector3Add(o->pos, Vector3Add(Vector3Scale(r, s * 0.22f), Vector3Scale(f, 0.3f * sinf(run + (s > 0 ? 0 : PI)))));
        DrawCylinderEx(hip, ft, 0.07f, 0.06f, 8, orange);
        DrawCube(Vector3Add(ft, Vector3Scale(f, 0.08f)), 0.2f, 0.06f, 0.2f, orange);
    }
    LitBlob(Vector3Add(c, Vector3Scale(f, lean * 0.3f)), f, r, up, 0.42f, 0.55f, 0.45f, body);                 // 丸い胴
    Vector3 hd = Vector3Add(c, Vector3Add(Vector3Scale(up, 0.72f), Vector3Scale(f, 0.05f + lean)));
    DrawSphere(hd, 0.30f, body);                                                                                 // 頭
    for (int s = -1; s <= 1; s += 2) {
        Vector3 eye = Vector3Add(hd, Vector3Add(Vector3Scale(f, 0.25f), Vector3Add(Vector3Scale(r, s * 0.11f), Vector3Scale(up, 0.08f))));
        DrawSphere(eye, 0.07f, WHITE);
        DrawSphere(Vector3Add(eye, Vector3Scale(f, 0.05f)), 0.035f, (Color){ 20, 20, 30, 255 });
        float flap = 0.9f * sinf(o->anim * 14.0f) + (o->state == 1 ? 1.2f : 0.0f);   // 手（羽）を振り回す
        Vector3 sh = Vector3Add(c, Vector3Add(Vector3Scale(r, s * 0.40f), Vector3Scale(up, 0.25f)));
        DrawCylinderEx(sh, Vector3Add(sh, Vector3Add(Vector3Scale(r, s * 0.45f * cosf(flap)), Vector3Scale(up, 0.45f * sinf(flap)))), 0.09f, 0.04f, 8, body);
    }
    DrawCylinderEx(Vector3Add(hd, Vector3Scale(f, 0.26f)), Vector3Add(hd, Vector3Add(Vector3Scale(f, 0.48f), Vector3Scale(up, -0.05f))), 0.09f, 0.01f, 8, orange);   // くちばし
    DrawCylinderEx(Vector3Add(hd, Vector3Scale(up, 0.26f)), Vector3Add(hd, Vector3Add(Vector3Scale(up, 0.42f), Vector3Scale(f, -0.05f))), 0.05f, 0.02f, 6, (Color){ 235, 60, 50, 255 });   // とさか
}

void DrawHappen(void)
{
    const Happen *h = &gHap;
    if (h->wetR > 0.01f) {   // 水たまり
        rlDrawRenderBatchActive(); rlDisableDepthTest();   // 平らな層：コートと同じく奥行きを使わずに重ねる
        DrawCylinder((Vector3){ h->wet.x, 0.0f, h->wet.z }, h->wetR, h->wetR, 0.0f, 36, Fade((Color){ 60, 150, 230, 255 }, 0.55f));
        DrawCylinder((Vector3){ h->wet.x, 0.0f, h->wet.z }, h->wetR * 0.6f, h->wetR * 0.6f, 0.0f, 36, Fade((Color){ 190, 230, 255, 255 }, 0.35f));
        rlDrawRenderBatchActive(); rlEnableDepthTest();
    }
    if (!h->live) return;
    float T = (float)GetTime();
    for (int i = 0; i < HAP_OBJS; i++) {
        const HapObj *o = &h->o[i];
        if (!o->on || o->t < 0.0f) continue;
        switch (h->kind) {
            case HAP_PIGEONS:
                DrawBird(o->pos, o->yaw, o->anim * 18.0f, o->state == 1 ? fmaxf(0.0f, sinf(o->anim * 5.0f)) * (fmodf(o->anim, 2.0f) < 1.0f ? 1.0f : 0.0f) : 0.0f,
                         o->state != 1, 1.8f, o->col, (Color){ 70, 72, 85, 255 }, (Color){ 90, 130, 115, 255 });
                break;
            case HAP_GULL:
                DrawBird(o->pos, o->yaw, o->anim * 14.0f, 0.0f, true, 2.6f, o->col, (Color){ 150, 155, 165, 255 }, o->col);
                break;
            case HAP_GUST: {   // 舞う葉っぱ・紙
                Vector3 n = Vector3Normalize((Vector3){ sinf(o->anim * 7.0f + i), cosf(o->anim * 5.0f), sinf(o->anim * 3.0f + 1.0f) });
                DrawCylinderEx(Vector3Subtract(o->pos, Vector3Scale(n, 0.004f)), Vector3Add(o->pos, Vector3Scale(n, 0.004f)), o->r * 1.4f, o->r * 1.4f, 7, o->col);
            } break;
            case HAP_STRAY: DrawSphere(o->pos, BALL_R, o->col); break;
            case HAP_BEACH: {
                DrawSphere(o->pos, o->r, o->col);
                Vector3 ax = Vector3Normalize((Vector3){ cosf(o->anim * 2.0f), 0.3f, sinf(o->anim * 2.0f) });
                Vector3 ax2 = Vector3Normalize(Vector3CrossProduct(ax, (Vector3){ 0, 1, 0 }));
                DrawCylinderEx(Vector3Subtract(o->pos, Vector3Scale(ax, 0.07f)), Vector3Add(o->pos, Vector3Scale(ax, 0.07f)), o->r * 1.005f, o->r * 1.005f, 20, WHITE);        // 白い帯
                DrawCylinderEx(Vector3Subtract(o->pos, Vector3Scale(ax2, 0.06f)), Vector3Add(o->pos, Vector3Scale(ax2, 0.06f)), o->r * 1.01f, o->r * 1.01f, 20, (Color){ 40, 120, 230, 255 });   // 青い帯
                DrawSphere(Vector3Add(o->pos, Vector3Scale(ax, o->r * 0.95f)), o->r * 0.18f, (Color){ 250, 220, 40, 255 });
            } break;
            case HAP_MASCOT: DrawMascot(o); break;
            case HAP_DOG: DrawDog(o); break;
            case HAP_SPRINKLER: {
                DrawCylinder(o->pos, 0.06f, 0.05f, 0.12f + o->h * 0.0f, 8, o->col);
                if (!h->over && h->t < h->dur) for (int j = 0; j < 4; j++) {   // 回る水の筋
                    float a = T * 2.4f + j * 1.571f;
                    Vector3 d = { cosf(a), 0, sinf(a) };
                    for (int k = 1; k <= 10; k++) {
                        float u = k / 10.0f, dist = h->wetR * 1.1f * u, y = 0.15f + 1.6f * u * (1.0f - u) * 2.0f;
                        DrawSphere(Vector3Add(o->pos, (Vector3){ d.x * dist, y, d.z * dist }), 0.055f, Fade((Color){ 190, 230, 255, 255 }, 0.8f));
                    }
                }
            } break;
            case HAP_FLASH: DrawSphere(o->pos, 0.18f * (1.0f - o->t / 0.15f) + 0.05f, WHITE); break;
            case HAP_UMBRELLA: {
                Vector3 ax = Vector3Normalize((Vector3){ sinf(o->anim * 3.0f) * 0.8f, cosf(o->anim * 3.0f), cosf(o->anim * 2.1f) * 0.5f });
                Vector3 top = Vector3Add(o->pos, Vector3Scale(ax, 0.25f)), rim = Vector3Subtract(o->pos, Vector3Scale(ax, 0.05f));
                DrawCylinderEx(rim, top, o->r, 0.02f, 12, o->col);                                   // 傘の布
                DrawCylinderEx(top, Vector3Subtract(o->pos, Vector3Scale(ax, 0.55f)), 0.012f, 0.012f, 6, (Color){ 50, 40, 35, 255 });   // 柄
            } break;
            case HAP_BALLOONS:
                if (o->state == 1) { DrawSphereWires(o->pos, o->r, 6, 8, Fade(o->col, 0.6f)); break; }   // 割れた
                DrawSphere(o->pos, o->r, o->col);
                DrawSphere(Vector3Add(o->pos, (Vector3){ -0.07f, 0.08f, 0.07f }), o->r * 0.25f, Fade(WHITE, 0.5f));
                DrawLine3D(Vector3Add(o->pos, (Vector3){ 0, -o->r, 0 }), Vector3Add(o->pos, (Vector3){ 0.05f * sinf(T * 3.0f + i), -o->r - 0.9f, 0 }), (Color){ 240, 240, 240, 255 });
                break;
        }
    }
}

// 画面全体：フラッシュで白く、停電で暗く（球だけが光って見える）。ハプニング中は上に札
void DrawHappenOverlay(Camera3D cam, Vector3 ballPos, bool ballOn)
{
    const Happen *h = &gHap;
    int W = GetScreenWidth(), H = GetScreenHeight();
    if (h->dark > 0.01f) {
        DrawRectangle(0, 0, W, H, Fade((Color){ 5, 5, 15, 255 }, h->dark));
        if (ballOn) {
            Vector2 sp = GetWorldToScreen(ballPos, cam);
            float k = H / 900.0f;
            DrawCircleV(sp, 16.0f * k, Fade((Color){ 200, 255, 80, 255 }, 0.25f * h->dark));
            DrawCircleV(sp, 6.0f * k, Fade((Color){ 230, 255, 120, 255 }, h->dark));
        }
    }
    if (h->flash > 0.01f) DrawRectangle(0, 0, W, H, Fade(WHITE, 0.88f * h->flash));
    if (h->live && !h->over) {   // ハプニング中の札
        const char *t = "HAPPENING - PLAY ON!";
        int fs = (int)(22 * H / 900.0f), tw = MeasureText(t, fs);
        float pu = 0.75f + 0.25f * sinf((float)GetTime() * 8.0f);
        int x = (W - tw) / 2, y = (int)(H * 0.11f);
        DrawRectangleRounded((Rectangle){ x - 14.0f, y - 6.0f, tw + 28.0f, fs + 12.0f }, 0.5f, 8, Fade((Color){ 235, 110, 30, 255 }, 0.85f * pu));
        DrawText(t, x, y, fs, WHITE);
    }
}

// ================= 体とラケットの描画 =================
// 体から見た座標（x=右、y=高さ、z=前）をワールド座標に直す。facingNegZ: -z 向き（自分）か +z 向き（AI）か
Vector3 LocalToWorld(Vector3 base, bool facingNegZ, Vector3 l)
{
    float sx = facingNegZ ? 1.0f : -1.0f;
    return (Vector3){ base.x + sx * l.x, base.y + l.y, base.z - sx * l.z };
}

float EaseOut(float u) { u = Clamp01(u); return 1.0f - (1.0f - u) * (1.0f - u); }

// ---- ラケットの動き ----
// 手（グリップ）の位置と、ラケットの向き（手から先端へ）を別々に動かす。
// 腕とラケットが一本の棒にならず、手首が返る・ラケットが遅れて出てくる・頭の後ろに巻きつく、が出る。
// 体から見た座標：x=右, y=高さ, z=前（ネットの方）。右利きで計算する
typedef struct { float t; Vector3 h, d, f; } RKey;   // 時刻、手、ラケットの向き、面の向き（だいたい）

static Vector3 V3(float x, float y, float z) { return (Vector3){ x, y, z }; }
static Vector3 CatRom(Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3, float s)
{
    float s2 = s * s, s3 = s2 * s;
    Vector3 r;
    r.x = 0.5f * (2 * p1.x + (-p0.x + p2.x) * s + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * s2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * s3);
    r.y = 0.5f * (2 * p1.y + (-p0.y + p2.y) * s + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * s2 + (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * s3);
    r.z = 0.5f * (2 * p1.z + (-p0.z + p2.z) * s + (2 * p0.z - 5 * p1.z + 4 * p2.z - p3.z) * s2 + (-p0.z + 3 * p1.z - 3 * p2.z + p3.z) * s3);
    return r;
}
// キーの間をなめらかにつなぐ（キャットマル–ロム曲線）。向きは正規化する
static void SampleKeys(const RKey *k, int n, float t, Vector3 *h, Vector3 *d, Vector3 *f)
{
    if (t <= k[0].t) { *h = k[0].h; *d = Vector3Normalize(k[0].d); *f = k[0].f; return; }
    if (t >= k[n - 1].t) { *h = k[n - 1].h; *d = Vector3Normalize(k[n - 1].d); *f = k[n - 1].f; return; }
    int i = 0;
    while (i < n - 2 && t > k[i + 1].t) i++;
    float s = (t - k[i].t) / fmaxf(k[i + 1].t - k[i].t, 1e-4f);
    int i0 = i > 0 ? i - 1 : i, i3 = i + 2 < n ? i + 2 : i + 1;
    *h = CatRom(k[i0].h, k[i].h, k[i + 1].h, k[i3].h, s);
    *d = Vector3Normalize(CatRom(Vector3Normalize(k[i0].d), Vector3Normalize(k[i].d), Vector3Normalize(k[i + 1].d), Vector3Normalize(k[i3].d), s));
    *f = CatRom(k[i0].f, k[i].f, k[i + 1].f, k[i3].f, s);
}
void DrawRacketBent(Vector3 hand, Vector3 dir, Vector3 normal, Color frame, float bend);
static Vector3 MirrorX(Vector3 v) { return (Vector3){ -v.x, v.y, v.z }; }

#define RACKET_REACH 0.50f   // 手から面の中心まで（m）
#define ARM_REACH    0.60f   // 肩から手まで届く長さ

// 構え（何もしていないとき）：ラケットを体の前で立てて、左手を首に添える
static const RKey READY = { 0, { 0.20f, 1.02f, 0.36f }, { 0.05f, 0.50f, 0.86f }, { 1.0f, 0.0f, 0.0f } };

// 当たる瞬間：球の位置に面の中心が来るように、手の位置とラケットの角度を決める（肩から届く範囲で）
static RKey ContactKey(Vector3 cl, float sgn, bool oneArm, bool slice)
{
    float rc = sqrtf(cl.x * cl.x + cl.z * cl.z), k = rc > 1.6f ? 1.6f / rc : (rc < 0.5f ? 0.5f / fmaxf(rc, 0.01f) : 1.0f);
    Vector3 p = { cl.x * k, Clamp(cl.y, 0.15f, 1.9f), cl.z * k };
    float down = Clamp((p.y - 1.05f) * 0.55f, -0.55f, 0.20f);   // 低い球はラケットの頭を下げて拾う
    Vector3 d = Vector3Normalize(V3(sgn * 0.93f, down, slice ? 0.30f : 0.18f));
    Vector3 h = Vector3Subtract(p, Vector3Scale(d, RACKET_REACH));
    // 肩から届かないなら、手を肩の方へ寄せて、ラケットを伸ばして当てる
    Vector3 sh = oneArm && sgn < 0.0f ? V3(0.05f, 1.42f, 0.18f) : V3(sgn * 0.18f, 1.42f, 0.05f);
    Vector3 sv = Vector3Subtract(h, sh);
    float sl = Vector3Length(sv);
    if (sl > ARM_REACH) { h = Vector3Add(sh, Vector3Scale(sv, ARM_REACH / sl)); d = Vector3Normalize(Vector3Subtract(p, h)); }
    Vector3 f = slice ? V3(0.0f, 0.45f, 1.0f) : V3(0.0f, -0.12f, 1.0f);   // スライスは面が上、トップは少し伏せる
    return (RKey){ SWING_LEAD, h, d, f };
}

// ストロークのキー（時刻は振り出しからの秒。SWING_LEAD で当たる）
//   grace：優雅さ（フェデラー）。フォロースルーが高く大きく、最後まで振り切る
static int StrokeKeys(const SwingAnim *a, RKey *k, int *strokeOut)
{
    const Contact *c = &a->lastContact;
    bool fore = c->forehand;
    float sgn = fore ? 1.0f : -1.0f;
    float g = a->grace;
    *strokeOut = fore ? 0 : 1;
    RKey ck = ContactKey(a->contactLocal, sgn, a->oneHanded, a->slice);
    int n = 0;
    if (a->slice) {
        // スライス：ラケットを肩より高く引き、面を開いて、上から斜め下へ運ぶ。フォロースルーは前へ長く
        k[n++] = (RKey){ 0.00f, { 0.42f, 1.48f, -0.12f }, { 0.30f, 0.72f, -0.62f }, { 0.4f, 0.6f, 0.6f } };
        k[n++] = (RKey){ 0.04f, { 0.52f, 1.28f, 0.08f }, { 0.65f, 0.35f, -0.45f }, { 0.2f, 0.6f, 0.8f } };
        k[n++] = ck;
        k[n++] = (RKey){ 0.15f, { 0.10f, 1.02f, 0.72f }, { -0.15f, 0.25f, 0.95f }, { 0.0f, 0.8f, 0.4f } };
        k[n++] = (RKey){ 0.30f, { -0.12f + 0.05f * g, 1.08f + 0.08f * g, 0.70f }, { -0.30f, 0.45f, 0.85f }, { -0.2f, 0.9f, 0.2f } };
        if (!fore) for (int i = 0; i < n; i++) if (i != 2) { k[i].h = MirrorX(k[i].h); k[i].d = MirrorX(k[i].d); k[i].f = MirrorX(k[i].f); }
        return n;
    }
    if (fore && a->fhStyle == 1) {
        // ナダルのフォア（投げ縄）：ラケットを高く引き → 膝の下まで深く落とし → 下から真上へ一気に持ち上げ →
        //   肘を高く上げ、打った側の頭の上で振り終える（反対の肩に巻きつけない）。強い順回転のための極端な下から上
        k[n++] = (RKey){ 0.000f, { 0.55f, 1.42f, -0.22f }, { 0.05f, 0.90f, -0.42f }, { 1.0f, -0.3f, 0.2f } };
        k[n++] = (RKey){ 0.045f, { 0.58f, 0.60f, -0.25f }, { 0.20f, -0.82f, -0.50f }, { 0.4f, -0.4f, 1.0f } };
        {   // 球の下から入る：ラケットの頭を少し下げる（面の中心は球の位置のまま）
            Vector3 p = Vector3Add(ck.h, Vector3Scale(ck.d, RACKET_REACH));
            ck.d = Vector3Normalize(Vector3Add(ck.d, V3(0.0f, -0.15f, 0.0f)));
            ck.h = Vector3Subtract(p, Vector3Scale(ck.d, RACKET_REACH));
        }
        k[n++] = ck;
        k[n++] = (RKey){ 0.12f, { 0.40f, 1.38f, 0.42f }, { 0.12f, 0.96f, 0.22f }, { 0.0f, -0.5f, 0.85f } };
        k[n++] = (RKey){ 0.19f, { 0.22f, 1.88f, 0.12f }, { -0.42f, 0.40f, -0.80f }, { -0.3f, -0.9f, 0.2f } };
        k[n++] = (RKey){ 0.30f, { 0.12f, 1.95f, 0.00f }, { -0.55f, 0.22f, -0.80f }, { -0.2f, -0.95f, 0.1f } };
        return n;
    }
    if (fore) {
        // フォア：肩を入れてラケットを立てて引き（ユニットターン）→ ラケットの頭が背中側に落ちる →
        //   下から前へ振り抜いて → 左肩の上に巻きつける（ワイパー）
        k[n++] = (RKey){ 0.000f, { 0.50f, 1.28f, -0.25f }, { 0.10f, 0.80f, -0.60f }, { 1.0f, -0.3f, 0.3f } };
        k[n++] = (RKey){ 0.045f, { 0.55f, 0.82f, -0.28f }, { 0.25f, -0.65f, -0.70f }, { 0.4f, -0.3f, 1.0f } };
        k[n++] = ck;
        k[n++] = (RKey){ 0.13f, { 0.15f, 1.20f + 0.05f * g, 0.72f }, { 0.30f, 0.70f, 0.65f }, { -0.3f, -0.6f, 0.7f } };
        k[n++] = (RKey){ 0.20f, { -0.18f, 1.40f + 0.10f * g, 0.40f }, { -0.30f, 0.55f + 0.15f * g, -0.75f }, { -0.8f, -0.3f, 0.4f } };
        k[n++] = (RKey){ 0.30f, { -0.30f, 1.38f + 0.14f * g, 0.18f + 0.06f * g }, { -0.35f, 0.15f + 0.30f * g, -0.92f }, { -0.6f, -0.7f, 0.2f } };
        return n;
    }
    if (a->oneHanded) {
        // 片手バック：左手でラケットの首を持って大きく肩を入れ → 振り出しで左手を離す →
        //   腕を伸ばしたまま高く振り抜き、左手は後ろへ（両腕を広げて終わる）
        k[n++] = (RKey){ 0.000f, { -0.40f, 1.24f, -0.15f }, { -0.25f, 0.80f, -0.55f }, { -1.0f, -0.3f, 0.3f } };
        k[n++] = (RKey){ 0.045f, { -0.36f, 0.92f, -0.04f }, { -0.35f, -0.50f, -0.78f }, { -0.3f, -0.2f, 1.0f } };
        k[n++] = ck;
        k[n++] = (RKey){ 0.13f, { -0.02f, 1.32f, 0.78f }, { 0.10f, 0.80f, 0.55f }, { 0.3f, -0.5f, 0.8f } };
        k[n++] = (RKey){ 0.20f, { 0.32f, 1.66f + 0.06f * g, 0.48f }, { 0.30f, 0.90f, -0.25f }, { 0.9f, 0.0f, 0.3f } };
        k[n++] = (RKey){ 0.30f, { 0.40f, 1.70f + 0.08f * g, 0.36f }, { 0.45f, 0.82f, -0.35f }, { 0.9f, 0.0f, 0.3f } };
        return n;
    }
    // 両手バック：左手が主役のフォアのような形。右肩の上で終わる
    k[n++] = (RKey){ 0.000f, { -0.42f, 1.18f, -0.25f }, { -0.20f, 0.80f, -0.55f }, { -1.0f, -0.3f, 0.3f } };
    k[n++] = (RKey){ 0.045f, { -0.50f, 0.84f, -0.25f }, { -0.30f, -0.60f, -0.70f }, { -0.4f, -0.3f, 1.0f } };
    k[n++] = ck;
    k[n++] = (RKey){ 0.13f, { -0.05f, 1.15f, 0.70f }, { -0.10f, 0.70f, 0.70f }, { 0.3f, -0.6f, 0.7f } };
    k[n++] = (RKey){ 0.20f, { 0.22f, 1.38f, 0.36f }, { 0.30f, 0.50f, -0.80f }, { 0.8f, -0.3f, 0.4f } };
    k[n++] = (RKey){ 0.30f, { 0.30f, 1.38f, 0.14f }, { 0.35f, 0.20f, -0.90f }, { 0.6f, -0.7f, 0.2f } };
    return n;
}

// 構え（溜め）の終わりの形
static RKey WindupKey(int stroke, bool slice, bool oneHanded, int fhStyle)
{
    RKey k[8]; int s;
    SwingAnim t = { 0 };
    t.lastContact.forehand = (stroke == 0); t.slice = slice; t.oneHanded = oneHanded; t.fhStyle = fhStyle;
    t.contactLocal = V3(stroke == 0 ? 0.85f : -0.85f, 1.0f, 0.4f);
    StrokeKeys(&t, k, &s);
    return k[0];
}

// ---- サーブ（とスマッシュ）：構え → トス → トロフィー → ラケットダウン → 打点 → プロネーション → 左の腰へ ----
// 構え：横向きに立ち、ラケットの先をサービスボックスへ向け、ボールを持った左手をラケットののどに添える
static const RKey SERVE_STANCE = { 0.00f, { 0.10f, 1.05f, 0.35f }, { 0.00f, 0.25f, 0.97f }, { 1.0f, 0.0f, 0.0f } };
// 溜め（windup 0〜1）：振り子のように下から後ろへ回し、肘を肩の高さに上げてラケットを立てる（トロフィー）
static const RKey SERVE_WIND[] = {
    { 0.00f, { 0.10f, 1.05f, 0.35f }, { 0.00f, 0.25f, 0.97f }, { 1.0f, 0.0f, 0.0f } },
    { 0.30f, { 0.12f, 0.98f, 0.28f }, { 0.05f, 0.10f, 0.99f }, { 1.0f, 0.0f, 0.0f } },
    { 0.60f, { 0.40f, 0.85f, -0.05f }, { 0.25f, -0.55f, -0.80f }, { 1.0f, 0.0f, 0.2f } },
    { 0.85f, { 0.42f, 1.30f, -0.25f }, { 0.30f, 0.40f, -0.85f }, { 1.0f, 0.0f, 0.0f } },
    { 1.00f, { 0.34f, 1.58f, -0.16f }, { 0.10f, 0.85f, -0.50f }, { 1.0f, -0.2f, 0.0f } },
};
static int ServeSwingKeys(Vector3 cl, RKey *k)
{
    int n = 0;
    k[n] = SERVE_WIND[4]; k[n].t = 0.0f; n++;   // トロフィーから
    k[n++] = (RKey){ 0.045f, { 0.30f, 1.66f, -0.08f }, { 0.05f, -0.92f, -0.38f }, { 1.0f, 0.0f, -0.2f } };   // ラケットの頭が背中に落ちる
    // 打点：腕を伸ばしきって、ほぼ真上で当てる
    Vector3 p = { Clamp(cl.x, -0.4f, 0.8f), Clamp(cl.y, 1.9f, 3.0f), Clamp(cl.z, -0.2f, 1.0f) };
    Vector3 d = Vector3Normalize(V3(0.08f, 0.95f, 0.30f));
    Vector3 h = Vector3Subtract(p, Vector3Scale(d, RACKET_REACH));
    Vector3 sh = { 0.20f, 1.62f, 0.05f };   // 跳んで伸び上がった肩
    Vector3 sv = Vector3Subtract(h, sh);
    float sl = Vector3Length(sv);
    if (sl > 0.66f) { h = Vector3Add(sh, Vector3Scale(sv, 0.66f / sl)); d = Vector3Normalize(Vector3Subtract(p, h)); }
    k[n++] = (RKey){ SWING_LEAD, h, d, { 0.0f, 0.1f, 1.0f } };
    k[n++] = (RKey){ 0.13f, { 0.22f, 1.80f, 0.62f }, { 0.40f, 0.05f, 0.92f }, { 0.9f, -0.3f, 0.2f } };   // 手首を内側にひねる（プロネーション）
    k[n++] = (RKey){ 0.20f, { -0.05f, 1.25f, 0.58f }, { -0.25f, -0.75f, 0.60f }, { 0.3f, -0.5f, -0.8f } };
    k[n++] = (RKey){ 0.30f, { -0.35f, 0.95f, 0.22f }, { -0.40f, -0.85f, -0.15f }, { 0.0f, -0.2f, -1.0f } };  // 左の腰の横で終わる
    return n;
}

// スマッシュ：振り子はなし。横を向いてラケットを真上へ担ぎ上げ（トロフィー）、左手で球を指す。
//   振るとラケットの頭が背中に落ち、前で高く当てて、上から叩き下ろす
static const RKey SMASH_WIND[] = {
    { 0.00f, { 0.20f, 1.02f, 0.36f }, { 0.05f, 0.50f, 0.86f }, { 1.0f, 0.0f, 0.0f } },
    { 0.50f, { 0.30f, 1.45f, 0.00f }, { 0.10f, 0.80f, -0.50f }, { 1.0f, 0.0f, 0.0f } },
    { 1.00f, { 0.34f, 1.60f, -0.18f }, { 0.10f, 0.85f, -0.50f }, { 1.0f, -0.2f, 0.0f } },
};
static int SmashSwingKeys(Vector3 cl, RKey *k)
{
    int n = 0;
    k[n] = SMASH_WIND[2]; k[n].t = 0.0f; n++;
    k[n++] = (RKey){ 0.04f, { 0.30f, 1.62f, -0.06f }, { 0.05f, -0.85f, -0.50f }, { 1.0f, 0.0f, -0.2f } };
    Vector3 p = { Clamp(cl.x, -0.4f, 0.8f), Clamp(cl.y, 1.9f, 3.0f), Clamp(cl.z, 0.30f, 1.0f) };   // 体の前で当てる
    Vector3 d = Vector3Normalize(V3(0.05f, 0.92f, 0.38f));
    Vector3 h = Vector3Subtract(p, Vector3Scale(d, RACKET_REACH));
    Vector3 sh = { 0.20f, 1.62f, 0.05f };
    Vector3 sv = Vector3Subtract(h, sh);
    float sl = Vector3Length(sv);
    if (sl > 0.66f) { h = Vector3Add(sh, Vector3Scale(sv, 0.66f / sl)); d = Vector3Normalize(Vector3Subtract(p, h)); }
    k[n++] = (RKey){ SWING_LEAD, h, d, { 0.0f, -0.1f, 1.0f } };
    k[n++] = (RKey){ 0.13f, { 0.20f, 1.70f, 0.65f }, { 0.30f, -0.10f, 0.95f }, { 0.4f, -0.8f, 0.4f } };   // 上から叩き下ろす
    k[n++] = (RKey){ 0.20f, { -0.05f, 1.15f, 0.55f }, { -0.20f, -0.85f, 0.50f }, { 0.3f, -0.5f, -0.8f } };
    k[n++] = (RKey){ 0.30f, { -0.32f, 0.95f, 0.20f }, { -0.35f, -0.90f, -0.10f }, { 0.0f, -0.2f, -1.0f } };
    return n;
}

// ---- ボレー ----
static int VolleyKeys(Vector3 cl, float sgn, RKey *k)
{
    float rcl = sqrtf(cl.x * cl.x + cl.z * cl.z), kk = rcl > 1.2f ? 1.2f / rcl : 1.0f;
    Vector3 p = { cl.x * kk, Clamp(cl.y, 0.2f, 2.0f), fmaxf(cl.z * kk, 0.35f) };   // 当てるのは体の前
    float up = Clamp((p.y - 0.85f) * 0.9f, -0.25f, 0.65f);                         // 低い球ほどラケットを寝かせる（頭はなるべく落とさない）
    Vector3 d = Vector3Normalize(V3(sgn * 0.62f, up + 0.15f, 0.55f));
    Vector3 h = Vector3Subtract(p, Vector3Scale(d, RACKET_REACH));
    Vector3 sh = { sgn * 0.18f, 1.42f - Clamp((0.95f - p.y) * 0.6f, 0.0f, 0.32f), 0.10f };   // 低い球は膝を曲げて肩も下がる
    Vector3 sv = Vector3Subtract(h, sh);
    float sl = Vector3Length(sv);
    if (sl > ARM_REACH) { h = Vector3Add(sh, Vector3Scale(sv, ARM_REACH / sl)); d = Vector3Normalize(Vector3Subtract(p, h)); }
    float open = Clamp((1.0f - p.y) * 0.6f, 0.0f, 0.5f);                           // 低い球は面を上に開く
    Vector3 f = { 0.0f, 0.20f + open, 1.0f };
    // 構え：手を少し後ろ・上へ、ラケットの頭を後ろへ倒す（手首を返す）
    Vector3 hp = { h.x - sgn * 0.04f, h.y + 0.08f, h.z - 0.30f };
    Vector3 dp = Vector3Normalize(Vector3Add(d, V3(0.0f, 0.20f, -0.55f)));
    int n = 0;
    k[n++] = (RKey){ 0.00f, hp, dp, f };
    k[n++] = (RKey){ SWING_LEAD, h, d, f };
    k[n++] = (RKey){ 0.16f, { h.x, h.y - 0.06f, h.z + 0.22f }, d, f };                // 短く押し出して止める
    k[n++] = (RKey){ 0.30f, { h.x * 0.9f, h.y - 0.04f, h.z + 0.18f }, d, f };
    return n;
}

// ---- ポイント後のしぐさ ----
// 両手（ラケットを持つ手とその向き、もう片方の手）と体（沈み込み・前傾・跳ぶ・膝上げ・膝つき・顔の向き）を時間で決める。
// 手の高さは立っているとき（腰 0.88m）の値。体が沈んだ分は描くときに下げる
typedef struct { Vector3 rh, rd, lh; float hipDrop, lean, jump, liftL, liftR, kneel, headUp, headShake, k, e; float turn; bool ballOn; Vector3 ball;
                 bool racketGone; Vector3 rkPos, rkDir, rkNrm; } CelebOut;   // racketGone：ラケットを投げた（手から離れて rkPos に）
static float Pulse(float e, float c, float w) { float x = (e - c) / w; return (x > -1.0f && x < 1.0f) ? 0.5f + 0.5f * cosf(x * PI) : 0.0f; }
float Smooth01(float x) { x = Clamp01(x); return x * x * (3.0f - 2.0f * x); }
// ボールをつく：左手を腰の前で上下させ、球は手と地面を往復する。つき終わったら手に持つ
static void BounceBall(float e0, int n, Vector3 *lh, Vector3 *rh, Vector3 *rd, CelebOut *t)
{
    float hb = 0.98f;
    *rh = V3(0.34f, 0.98f, 0.12f); *rd = V3(0.20f, -0.50f, 0.84f);
    t->lean = 0.16f; t->hipDrop = 0.0f; t->turn = 0.55f; t->ballOn = true;
    float u = e0 / RIT_BOUNCE_T;
    if (e0 < 0.0f || u >= (float)n) {   // つく前・つき終わった後は手に持つ
        *lh = V3(-0.02f, hb, 0.38f);
        t->ball = V3(lh->x, lh->y - 0.04f, lh->z + 0.02f);
        return;
    }
    float f = u - floorf(u);
    *lh = V3(-0.02f, hb + 0.05f * cosf(2.0f * PI * f) - 0.03f, 0.38f);   // 押し出して、戻ってくる球を迎える
    float y = (hb - 0.04f) - (hb - 0.04f - BALL_R) * sinf(PI * f);
    t->ball = V3(-0.02f, y, 0.40f);
}

bool CelebPose(const SwingAnim *a, CelebOut *o)
{
    if (a->celebT <= 0.0f || a->celebKind == CELEB_NONE || a->smashT > 0.0f) return false;
    float dur = a->celebDur > 0.0f ? a->celebDur : CELEB_TIME;
    float e = dur - a->celebT;
    if (a->celebKind == CELEB_RANT && a->walkT > 0.0f) {   // 抗議：審判の前に着くまでは、ふつうに歩く
        e -= a->walkT;
        if (e < 0.0f) return false;
    }
    float k = Clamp01(e / 0.18f) * Clamp01(a->celebT / 0.30f);
    Vector3 rh0 = { 0.32f, 0.88f, 0.12f }, rd0 = { 0.15f, -0.55f, 0.82f }, lh0 = { -0.28f, 1.18f, 0.15f };
    Vector3 rh = rh0, rd = rd0, lh = lh0;
    CelebOut t = { 0 };
    switch (a->celebKind) {
        case CELEB_FIST: {   // 前にかがんで、拳を胸の前から腰の後ろへ強く 2 回引き下ろす「カモン！」
            float s = Pulse(e, 0.32f, 0.16f) + Pulse(e, 0.66f, 0.16f);
            //   拳は肩の高さから腰の後ろまで大きく。膝を曲げて体ごと沈む
            lh = Vector3Lerp(V3(-0.08f, 1.55f, 0.42f), V3(-0.36f, 0.92f, -0.08f), s);
            rh = V3(0.45f, 0.98f, 0.00f); rd = V3(0.30f, -0.45f, 0.85f);
            t.hipDrop = 0.08f + 0.10f * s; t.lean = 0.18f + 0.10f * s; t.headUp = 0.3f;
        } break;
        case CELEB_VAMOS: {  // 拳を下から突き上げ、膝を上げる「バモス！」
            float up = 0.5f + 0.5f * sinf(e * 2.0f * PI * 1.6f - PI * 0.5f);
            lh = V3(-0.24f, 1.06f + 0.60f * up, 0.22f + 0.10f * up);
            t.liftL = 0.32f * up; t.hipDrop = 0.08f; t.lean = 0.10f;
        } break;
        case CELEB_ROAR:     // 両腕を広げて天を仰ぎ、吠える
            rh = V3(0.62f, 1.55f, 0.05f); rd = V3(0.55f, 0.75f, -0.25f); lh = V3(-0.62f, 1.56f, 0.05f);
            t.lean = -0.10f; t.headUp = 1.0f;
            break;
        case CELEB_COMEON: { // 深くかがんで、両方の拳を体の前で握りしめて震わせ、ボックスを見上げて吠える
            float sh = 0.025f * sinf(e * 25.0f), p = Pulse(e, 0.22f, 0.14f);
            //   肘を張って拳を腰の前へ引きつける（力こぶ）。ラケットは下を向けて持つ
            rh = V3(0.44f, 1.02f + sh + 0.14f * p, 0.30f); rd = V3(0.35f, -0.55f, 0.75f);
            lh = V3(-0.44f, 1.00f + sh + 0.14f * p, 0.30f);
            t.hipDrop = 0.20f; t.lean = 0.30f; t.headUp = 0.8f;
        } break;
        case CELEB_RANT: {   // 両手を肩の高さに広げて（手のひらを上に）文句 → 最後に太ももを叩く
            float bob = 0.07f * sinf(e * 9.0f), b = Smooth01((e - 1.0f) / 0.15f);
            rh = Vector3Lerp(V3(0.60f, 1.38f + bob, 0.32f), V3(0.30f, 0.92f, 0.08f), b); rd = Vector3Lerp(V3(0.55f, 0.55f, 0.62f), rd0, b);
            lh = Vector3Lerp(V3(-0.60f, 1.38f + bob, 0.32f), V3(-0.30f, 0.92f, 0.08f), b);
            t.lean = 0.12f + 0.08f * b; t.headShake = 1.0f - b;
            t.turn = a->faceYaw;   // 審判の方を向く
        } break;
        case CELEB_HANDS_HEAD:   // 頭を抱える（信じられない）
            rh = V3(0.13f, 1.76f, -0.04f); rd = V3(0.35f, 0.55f, -0.75f); lh = V3(-0.13f, 1.76f, -0.04f);
            t.lean = -0.06f; t.headUp = 0.6f;
            break;
        case CELEB_RACKET_UP:    // ラケットを真上に掲げる。小さく跳ぶ
            rh = V3(0.22f, 2.02f, 0.05f); rd = V3(0.05f, 0.98f, 0.12f); lh = V3(-0.24f, 1.92f, 0.10f);
            t.jump = 0.10f * Pulse(e, 0.25f, 0.20f); t.headUp = 1.0f;
            break;
        case CELEB_RACKET_POINT: // 観客（ボックス）にラケットを向けて掲げる
            rh = V3(0.38f, 1.80f, 0.50f); rd = V3(0.12f, 0.80f, 0.58f); lh = V3(-0.25f, 1.20f, 0.20f);
            t.lean = -0.04f; t.headUp = 0.5f;
            break;
        case CELEB_JUMP_FIST: {  // かがんでから跳び、空中で拳を突き上げる
            float j = Clamp01((e - 0.10f) / 0.50f), air = (j > 0.0f && j < 1.0f) ? sinf(PI * j) : 0.0f;
            t.jump = 0.38f * air; t.liftL = t.liftR = 0.22f * air;
            t.hipDrop = 0.14f * Pulse(e, 0.05f, 0.10f);
            lh = V3(-0.22f, 1.15f + 0.85f * Clamp01(air * 1.3f), 0.20f);
            rh = V3(0.40f, 1.05f, -0.05f); rd = V3(0.30f, -0.30f, -0.90f);
            t.headUp = 0.6f;
        } break;
        case CELEB_TROPHY: {     // 優勝：トロフィーを頭の上に掲げる。ゆっくり上げ下げする。ラケットは足もとに置く
            float bob = 0.06f * sinf(e * 1.6f);
            rh = V3(0.17f, 2.02f + bob, 0.06f); rd = V3(0.0f, 1.0f, 0.0f); lh = V3(-0.17f, 2.02f + bob, 0.06f);
            t.lean = -0.05f; t.headUp = 1.0f;
            t.racketGone = true; t.rkPos = V3(0.45f, 0.03f, 0.35f); t.rkDir = V3(0.2f, 0.0f, 0.98f); t.rkNrm = V3(0.0f, 1.0f, 0.0f);
        } break;
        case CELEB_PRESS:        // 記者会見：手ぶらで、両手を机の上に置いて少し前かがみ
            rh = V3(0.20f, 0.99f, 0.36f); rd = V3(0.0f, 0.0f, 1.0f); lh = V3(-0.20f, 0.99f, 0.36f);
            t.lean = 0.10f; t.headUp = 0.15f;
            t.racketGone = true; t.rkPos = V3(0.0f, -5.0f, 0.0f); t.rkDir = V3(0.0f, 0.0f, 1.0f); t.rkNrm = V3(0.0f, 1.0f, 0.0f);   // ラケットは画面の外
            break;
        case CELEB_ARMS_UP:      // 両手を高く上げる（V 字）
            rh = V3(0.48f, 1.95f, 0.02f); rd = V3(0.35f, 0.88f, -0.15f); lh = V3(-0.48f, 1.95f, 0.02f);
            t.lean = -0.06f; t.headUp = 1.0f;
            break;
        case CELEB_KNEES: {      // 試合に勝って、膝から崩れ落ちて両手を上げる
            float kn = Smooth01((e - 0.15f) / 0.45f), au = Smooth01((e - 0.35f) / 0.40f);
            t.kneel = kn;
            rh = Vector3Lerp(V3(0.35f, 1.00f, 0.20f), V3(0.45f, 1.92f, 0.05f), au); rd = Vector3Lerp(rd0, V3(0.30f, 0.90f, -0.10f), au);
            lh = Vector3Lerp(V3(-0.35f, 1.00f, 0.20f), V3(-0.45f, 1.92f, 0.05f), au);
            t.headUp = au; t.lean = 0.05f - 0.12f * au;
        } break;
        case CELEB_HEART: {      // 胸の前で両手のハート → 観客へ投げる（ジョコビッチ）
            float th = Smooth01((e - 1.05f) / 0.35f);
            rh = Vector3Lerp(V3(0.06f, 1.36f, 0.30f), V3(0.40f, 1.60f, 0.65f), th); rd = Vector3Lerp(V3(0.10f, 0.95f, 0.20f), V3(0.30f, 0.70f, 0.65f), th);
            lh = Vector3Lerp(V3(-0.06f, 1.36f, 0.30f), V3(-0.40f, 1.60f, 0.65f), th);
            t.headUp = 0.3f; t.lean = 0.05f * th;
        } break;
        case CELEB_EAR:          // 耳に手を当てて「もっと聞かせて」と観客をあおる
            lh = V3(-0.17f, 1.62f, -0.02f); rh = V3(0.48f, 1.28f, 0.22f); rd = V3(0.30f, 0.80f, 0.50f);
            t.lean = -0.06f; t.headUp = 0.35f; t.turn = 0.25f * sinf(e * 2.2f);
            break;
        case CELEB_SHRUG:        // 両手を小さく広げるだけ（喜ばない）
            rh = V3(0.40f, 1.02f, 0.28f); rd = V3(0.40f, -0.40f, 0.82f); lh = V3(-0.40f, 1.02f, 0.28f);
            t.headShake = 0.25f;
            break;
        case RIT_BOUNCE:
            BounceBall(e - RitualStart(RIT_BOUNCE), a->ritBounces, &lh, &rh, &rd, &t);
            break;
        case CELEB_THROW: {      // ラケットを頭の上へ振りかぶり、前の地面へ投げつける → 手を腰に当ててうつむく
            const float REL = 0.42f;
            if (e < 0.30f) {      // 振りかぶる
                float u = Smooth01(e / 0.30f);
                rh = Vector3Lerp(rh0, V3(0.22f, 2.00f, -0.18f), u); rd = Vector3Lerp(rd0, V3(0.0f, 0.35f, -0.94f), u);
                lh = V3(-0.30f, 1.20f, 0.20f); t.lean = -0.08f * u;
            } else if (e < REL) { // 投げる
                float u = Smooth01((e - 0.30f) / (REL - 0.30f));
                rh = Vector3Lerp(V3(0.22f, 2.00f, -0.18f), V3(0.32f, 1.30f, 0.55f), u); rd = Vector3Lerp(V3(0.0f, 0.35f, -0.94f), V3(0.0f, -0.4f, 0.92f), u);
                lh = V3(-0.30f, 1.10f, 0.10f); t.lean = 0.20f * u;
            } else {              // 手を腰に、うつむく
                float u = Smooth01((e - REL) / 0.35f);
                rh = Vector3Lerp(V3(0.32f, 1.30f, 0.55f), V3(0.24f, 0.98f, -0.02f), u); rd = rd0;
                lh = Vector3Lerp(V3(-0.30f, 1.10f, 0.10f), V3(-0.24f, 0.98f, -0.02f), u);
                t.lean = 0.20f - 0.08f * u; t.headUp = -0.6f * u; t.headShake = 0.4f * u;
                // 飛んでいくラケット：前へ弧を描いて、回りながら地面へ。落ちたらそのまま
                float tf = e - REL, T = 0.55f, f = Clamp01(tf / T);
                Vector3 p0 = V3(0.32f, 1.30f, 0.60f), p1 = V3(0.55f, 0.03f, 2.70f);
                t.racketGone = true;
                t.rkPos = Vector3Lerp(p0, p1, f); t.rkPos.y = Lerp(p0.y, p1.y, f) + 0.9f * sinf(PI * f) * 0.6f;
                float spin = f < 1.0f ? tf * 16.0f : T * 16.0f;
                t.rkDir = f < 1.0f ? V3(0.0f, sinf(spin), cosf(spin)) : V3(0.35f, 0.0f, 0.94f);
                t.rkNrm = f < 1.0f ? V3(1.0f, 0.0f, 0.0f) : V3(0.0f, 1.0f, 0.0f);   // 落ちたら面を上に寝かせる
            }
        } break;
        case CELEB_SWAT: {       // 左手の球を落として、思い切りフォアで観客席へかっ飛ばす
            const float HIT = 0.68f;
            Vector3 back = V3(0.50f, 1.00f, -0.30f), cont = V3(0.55f, 1.00f, 0.38f), fin = V3(-0.25f, 1.55f, 0.30f);
            if (e < 0.50f) { rh = back; rd = V3(0.35f, 0.25f, -0.90f); lh = V3(0.20f, 1.25f, 0.42f); }
            else if (e < HIT) { float u = Smooth01((e - 0.50f) / (HIT - 0.50f)); rh = Vector3Lerp(back, cont, u); rd = Vector3Lerp(V3(0.35f, 0.25f, -0.90f), V3(0.35f, 0.25f, 0.90f), u); lh = V3(-0.25f, 1.15f, 0.30f); }
            else { float u = Smooth01((e - HIT) / 0.20f); rh = Vector3Lerp(cont, fin, u); rd = Vector3Lerp(V3(0.35f, 0.25f, 0.90f), V3(-0.6f, 0.6f, -0.3f), u); lh = V3(-0.30f, 1.05f, 0.10f); }
            t.turn = e < HIT ? 0.6f * Smooth01(e / 0.4f) : 0.6f * (1.0f - Smooth01((e - HIT) / 0.3f));
            t.ballOn = true;
            if (e < 0.50f) t.ball = V3(lh.x, lh.y - 0.04f, lh.z + 0.03f);                     // 左手に持つ
            else if (e < HIT) { float d = e - 0.50f; t.ball = V3(0.40f, 1.21f - 4.9f * d * d, 0.42f); }   // 落とす
            else {                                                                           // かっ飛ばす（前上へ）
                float d = e - HIT;
                t.ball = V3(0.55f - 3.0f * d, 1.00f + 11.0f * d - 4.9f * d * d, 0.38f + 26.0f * d);
                if (t.ball.y < -1.0f) t.ballOn = false;
            }
        } break;
        case RIT_NADAL: {        // パンツを引っぱる → 肩 → 反対の肩 → 鼻 → 耳 → 鼻 → 反対の耳 → ボールをつく
            static const Vector3 P[6] = { { -0.19f, 1.44f, 0.08f }, { 0.17f, 1.44f, 0.10f }, { 0.0f, 1.60f, 0.15f },
                                          { -0.10f, 1.62f, 0.02f }, { 0.0f, 1.60f, 0.15f }, { 0.10f, 1.62f, 0.02f } };
            if (e < 0.55f) {     // 後ろのパンツを 2 回引っぱる
                float tug = Pulse(e, 0.18f, 0.12f) + Pulse(e, 0.40f, 0.12f);
                lh = V3(-0.10f, 0.84f - 0.05f * tug, -0.17f); t.lean = 0.10f; t.turn = 0.3f;
                rh = V3(0.34f, 0.98f, 0.12f); rd = V3(0.20f, -0.50f, 0.84f);
            } else if (e < RitualStart(RIT_NADAL) - 0.1f) {
                float u = (e - 0.55f) / 0.22f; int i = (int)u; if (i > 5) i = 5;
                float f = Smooth01((u - i) / 0.5f);
                Vector3 from = i == 0 ? V3(-0.10f, 0.84f, -0.17f) : P[i - 1];
                lh = Vector3Lerp(from, P[i], f);
                rh = V3(0.34f, 0.98f, 0.12f); rd = V3(0.20f, -0.50f, 0.84f); t.headUp = -0.2f; t.turn = 0.3f;
            } else BounceBall(e - RitualStart(RIT_NADAL), a->ritBounces, &lh, &rh, &rd, &t);
            if (a->ritBounces == 0 && e >= RitualStart(RIT_NADAL) - 0.1f) { lh = lh0; t.ballOn = false; }
            if (e < RitualStart(RIT_NADAL) - 0.1f) t.ballOn = false;
        } break;
        case RIT_HAIR: {         // 右、左の順に髪を耳にかける → ボールをつく
            if (e < 0.75f) {
                float s1 = Smooth01(e / 0.18f) * (1.0f - Smooth01((e - 0.32f) / 0.10f));
                float s2 = Smooth01((e - 0.38f) / 0.15f) * (1.0f - Smooth01((e - 0.62f) / 0.12f));
                float sw = 0.04f * sinf(e * 18.0f);
                lh = Vector3Lerp(lh0, V3(0.10f, 1.66f, 0.02f + sw), s1);
                lh = Vector3Lerp(lh, V3(-0.10f, 1.66f, 0.02f + sw), s2);
                rh = V3(0.34f, 0.98f, 0.12f); rd = V3(0.20f, -0.50f, 0.84f); t.turn = 0.3f;
                t.ballOn = false;
            } else if (a->ritBounces > 0) BounceBall(e - RitualStart(RIT_HAIR), a->ritBounces, &lh, &rh, &rd, &t);
        } break;
        case RIT_STRINGS: {      // 後ろを向いて、ラケットの面を見ながらガットを直す → 振り向いてボールをつく
            float back = Smooth01(e / 0.35f) * (1.0f - Smooth01((e - 1.65f) / 0.35f));
            if (e < 1.95f) {
                rh = V3(0.06f, 1.12f, 0.30f); rd = Vector3Normalize(V3(0.0f, 0.55f, 0.83f));
                Vector3 hd = Vector3Add(rh, Vector3Scale(rd, 0.42f));
                lh = V3(hd.x + 0.04f * sinf(e * 9.0f), hd.y, hd.z - 0.02f);
                t.headUp = -0.5f; t.turn = PI * back; t.ballOn = false;
            } else if (a->ritBounces > 0) BounceBall(e - RitualStart(RIT_STRINGS), a->ritBounces, &lh, &rh, &rd, &t);
        } break;
        default: return false;
    }
    o->turn = t.turn * k; o->ballOn = t.ballOn; o->ball = t.ball;
    o->racketGone = t.racketGone; o->rkPos = t.rkPos; o->rkDir = Vector3Normalize(t.rkDir); o->rkNrm = Vector3Normalize(t.rkNrm);
    o->rh = Vector3Lerp(rh0, rh, k); o->rd = Vector3Normalize(Vector3Lerp(rd0, rd, k)); o->lh = Vector3Lerp(lh0, lh, k);
    if (o->turn != 0.0f) {   // 体ごと回す：手・ラケット・ボールも肩と同じだけ回す
        float c = cosf(o->turn), s = sinf(o->turn);
        #define ROTY(v) (v) = V3((v).x * c + (v).z * s, (v).y, -(v).x * s + (v).z * c)
        ROTY(o->rh); ROTY(o->rd); ROTY(o->lh); ROTY(o->ball);
        #undef ROTY
    }
    o->hipDrop = t.hipDrop * k; o->lean = t.lean * k; o->jump = t.jump * k; o->liftL = t.liftL * k; o->liftR = t.liftR * k;
    o->kneel = t.kneel * k; o->headUp = t.headUp * k; o->headShake = t.headShake * k; o->k = k; o->e = e;
    return true;
}

// ラケットの姿勢。戻り値：面の中心。hand / dir は手の位置とラケットの向き（hasHand=false ならサーブ・スマッシュで、肩から伸ばして描く）
Vector3 RacketPose(const SwingAnim *a, int *strokeOut, Vector3 *normal, Vector3 *hand, Vector3 *dir, bool *hasHand)
{
    *hasHand = true;
    Vector3 h, d, f;
    if (a->smashT > 0.0f) {
        // ラケットを叩きつける：頭の上まで振りかぶって地面へ、約 1.2 秒おきに 5 回。叩いたら少し止まり、また振りかぶる。最後は曲がったラケットを見下ろす
        const RKey UP   = { 0, { 0.20f, 1.95f, 0.05f }, { 0.05f, 0.55f, -0.83f }, { 1, 0, 0 } };
        const RKey DOWN = { 0, { 0.18f, 0.62f, 0.55f }, { 0.00f, -0.85f, 0.52f }, { 1, 0, 0 } };
        const RKey LOOK = { 0, { 0.25f, 0.95f, 0.32f }, { 0.10f, -0.60f, 0.80f }, { 1, 0, 0 } };
        // 地面に当たる時間は SMASH_HITS（game.h）と同じ
        const float T[] = { 0.0f, 0.45f, 0.60f, 0.95f, 1.62f, 1.80f, 2.15f, 2.82f, 3.00f, 3.35f, 4.02f, 4.20f, 4.55f, 5.22f, 5.40f, 5.90f };
        const RKey *K[] = { &READY, &UP, &DOWN, &DOWN, &UP, &DOWN, &DOWN, &UP, &DOWN, &DOWN, &UP, &DOWN, &DOWN, &UP, &DOWN, &LOOK };
        RKey k[16];
        for (int i = 0; i < 16; i++) { k[i] = *K[i]; k[i].t = T[i]; }
        SampleKeys(k, 16, SMASH_TIME - a->smashT, &h, &d, &f);
        *strokeOut = 0;
    } else if (a->celebT > 0.0f && a->celebKind != CELEB_NONE && a->smashT <= 0.0f) {
        // ポイント後のしぐさ：ラケットを持つ手（体が沈んだ分だけ下げる）
        CelebOut co;
        if (CelebPose(a, &co)) { h = co.rh; h.y -= co.hipDrop + 0.42f * co.kneel; d = co.rd; }
        else { h = READY.h; d = Vector3Normalize(READY.d); }
        f = V3(1, 0, 0);
        *strokeOut = 0;
    } else if (a->swingT >= 0.0f && a->swingT < SWING_TIME) {
        const Contact *c = &a->lastContact;
        Vector3 cl = a->contactLocal;
        float u = EaseOut(a->swingT / SWING_TIME);
        (void)u;
        if (c->overhead) {
            *strokeOut = 2;
            RKey k[8];
            int n = a->smash ? SmashSwingKeys(cl, k) : ServeSwingKeys(cl, k);
            SampleKeys(k, n, a->swingT, &h, &d, &f);
            goto finish;
        }
        if (c->tweener) {
            // 股抜き：体はネットに背中を向けている（体の座標では後ろ＝ -z が前）。ラケットを前（走る先）で下げて、
            //   股の間を後ろ（ネットの方）へ振り抜き、背中の側で上げて終わる。面はネットの方
            *strokeOut = 0;
            Vector3 p = { Clamp(cl.x, -0.30f, 0.30f), Clamp(cl.y, 0.25f, 1.0f), Clamp(cl.z, -1.0f, -0.15f) };
            Vector3 hc = { -0.06f, 0.62f, -0.10f };
            RKey k[5] = {
                { 0.00f, { -0.26f, 0.78f, -0.48f }, { 0.05f, 0.30f, -0.95f }, { 0.0f, 0.3f, 1.0f } },
                { 0.05f, { -0.12f, 0.66f, -0.40f }, { 0.05f, -0.60f, -0.80f }, { 0.0f, 0.3f, 1.0f } },
                { SWING_LEAD, hc, Vector3Normalize(Vector3Subtract(p, hc)), { 0.0f, 0.4f, 1.0f } },
                { 0.16f, { -0.04f, 0.52f, 0.10f }, { 0.00f, -0.35f, 0.94f }, { 0.0f, 0.9f, 0.3f } },
                { 0.30f, { -0.08f, 0.70f, 0.22f }, { 0.00f, 0.55f, 0.83f }, { 0.0f, 0.6f, -0.8f } },
            };
            SampleKeys(k, 5, a->swingT, &h, &d, &f);
            goto finish;
        }
        float sgn = c->forehand ? 1.0f : -1.0f;
        *strokeOut = c->forehand ? 0 : 1;
        if (c->volley) {
            // ボレー：振らない。構えでラケットの頭を立てて肩の横に小さく引き（手首を後ろへ返す）→ 前へ短く押し出して当て →
            //   面を相手に向けたまま止める（パンチ）。低い球は面を開いて、ラケットの頭をなるべく落とさない
            RKey k[4];
            int n = VolleyKeys(cl, sgn, k);
            SampleKeys(k, n, a->swingT, &h, &d, &f);
            goto finish;
        }
        RKey k[8];
        int n = StrokeKeys(a, k, strokeOut);
        SampleKeys(k, n, a->swingT, &h, &d, &f);
    } else if (a->windup > 0.0f) {
        float w = EaseOut(a->windup * 1.6f);
        *strokeOut = a->windStroke;
        if (a->windStroke == 2) {
            if (a->smash) SampleKeys(SMASH_WIND, 3, Clamp01(a->windup), &h, &d, &f);
            else          SampleKeys(SERVE_WIND, 5, Clamp01(a->windup), &h, &d, &f);
            goto finish;
        }
        float sgn = a->windStroke == 0 ? 1.0f : -1.0f;
        if (a->atNet) {
            // ボレーの構え：構えから、ラケットの頭を立てたまま肩の横へ小さく引くだけ（大きく引かない）
            RKey k[4];
            VolleyKeys(V3(sgn * 0.65f, 1.15f, 0.50f), sgn, k);
            h = Vector3Lerp(READY.h, k[0].h, w);
            d = Vector3Normalize(Vector3Lerp(READY.d, k[0].d, w));
            f = Vector3Lerp(READY.f, k[0].f, w);
        } else {
            RKey e = WindupKey(a->windStroke, a->slice, a->oneHanded, a->fhStyle);
            h = Vector3Lerp(READY.h, e.h, w);
            d = Vector3Normalize(Vector3Lerp(READY.d, e.d, w));
            f = Vector3Lerp(READY.f, e.f, w);
        }
    } else if (a->serveStance) {
        *strokeOut = 2;
        h = SERVE_STANCE.h; d = Vector3Normalize(SERVE_STANCE.d); f = SERVE_STANCE.f;
    } else {
        *strokeOut = 0;
        h = READY.h; d = Vector3Normalize(READY.d); f = READY.f;
    }
finish:;
    // 面の向き：ラケットの向きに直交させる
    Vector3 nf = Vector3Subtract(f, Vector3Scale(d, Vector3DotProduct(f, d)));
    if (Vector3Length(nf) < 1e-3f) nf = Vector3CrossProduct(d, V3(0, 1, 0));
    if (Vector3Length(nf) < 1e-3f) nf = V3(1, 0, 0);
    *normal = Vector3Normalize(nf);
    *hand = h; *dir = d;
    return Vector3Add(h, Vector3Scale(d, RACKET_REACH));
}

void DrawRacket(Vector3 hand, Vector3 dir, Vector3 normal, Color frame) { DrawRacketBent(hand, dir, normal, frame, 0.0f); }

Vector3 RacketLocal(const SwingAnim *a, int *strokeOut, Vector3 *tangent)
{
    Vector3 h, d; bool hh;
    return RacketPose(a, strokeOut, tangent, &h, &d, &hh);
}

// ラケット：グリップ、のど（V 字）、楕円の枠、ガット。hand から dir の向き、normal が面の向き
void DrawRacketBent(Vector3 hand, Vector3 dir, Vector3 normal, Color frame, float bend)
{
    if (gOutline) return;   // ラケットは細いので輪郭線なし
    dir = Vector3Normalize(dir);
    Vector3 side = Vector3Normalize(Vector3CrossProduct(normal, dir));
    Vector3 butt = Vector3Subtract(hand, Vector3Scale(dir, 0.07f));
    Vector3 throat = Vector3Add(hand, Vector3Scale(dir, 0.20f));
    // 曲がったラケット：のどから先が面の裏側へ折れ、枠がつぶれる
    if (bend > 0.0f) {
        Vector3 nd = Vector3Normalize(Vector3CrossProduct(dir, side));
        dir = Vector3Normalize(Vector3RotateByAxisAngle(dir, side, 0.75f * bend));
        normal = Vector3Normalize(Vector3RotateByAxisAngle(nd, side, 0.75f * bend));
        side = Vector3Normalize(Vector3CrossProduct(normal, dir));
    }
    Vector3 center = Vector3Add(throat, Vector3Scale(dir, RACKET_REACH - 0.20f));
    const float A = 0.165f * (1.0f - 0.15f * bend), B = 0.125f * (1.0f + 0.10f * bend);   // 楕円の半径（長さ方向、幅方向）
    DrawCylinderEx(butt, hand, 0.017f, 0.016f, 6, frame);                   // グリップ
    DrawCylinderEx(hand, throat, 0.014f, 0.011f, 6, frame);                 // シャフト
    Vector3 bottom = Vector3Subtract(center, Vector3Scale(dir, A));
    for (int s = -1; s <= 1; s += 2)                                       // のど（V 字）
        DrawCylinderEx(throat, Vector3Add(Vector3Add(bottom, Vector3Scale(side, s * 0.045f)), Vector3Scale(dir, 0.02f)), 0.008f, 0.008f, 4, frame);
    Vector3 prev = { 0 };
    Vector3 pts[24];
    for (int i = 0; i <= 24; i++) {
        float t = (float)i / 24.0f * 2.0f * PI;
        float dent = 1.0f - bend * 0.30f * fmaxf(cosf(t), 0.0f) * (0.6f + 0.4f * sinf(5.0f * t));   // 先がへこむ
        Vector3 p = Vector3Add(center, Vector3Add(Vector3Scale(dir, A * cosf(t) * dent), Vector3Scale(side, B * sinf(t))));
        if (i < 24) pts[i] = p;
        if (i > 0) DrawCylinderEx(prev, p, 0.009f, 0.009f, 4, frame);
        prev = p;
    }
    Color str = Fade(RAYWHITE, 0.30f * (1.0f - 0.7f * bend));   // 折れたらガットも緩む
    for (int i = 0; i < 24; i++) {
        Vector3 p0 = pts[i], p1 = pts[(i + 1) % 24];
        DrawTriangle3D(center, p0, p1, str);
        DrawTriangle3D(center, p1, p0, str);
    }
}

// ラケットの面（円）を描く。normal: 面の向き
void DrawRacketHead(Vector3 center, Vector3 normal, Color frame)
{
    if (gOutline) return;
    normal = Vector3Normalize(normal);
    Vector3 z = { 0, 0, 1 };
    Vector3 axis = Vector3CrossProduct(z, normal);
    float ang = acosf(Clamp(Vector3DotProduct(z, normal), -1.0f, 1.0f)) * RAD2DEG;
    if (Vector3Length(axis) < 1e-4f) axis = (Vector3){ 1, 0, 0 };
    DrawCircle3D(center, 0.14f, Vector3Normalize(axis), ang, frame);
    DrawCircle3D(center, 0.135f, Vector3Normalize(axis), ang, frame);
    DrawCylinderEx(Vector3Subtract(center, Vector3Scale(normal, 0.004f)), Vector3Add(center, Vector3Scale(normal, 0.004f)),
                   0.13f, 0.13f, 14, Fade(RAYWHITE, 0.35f));
}

// 2 本の骨（太もも・すね、上腕・前腕）の関節の位置。届かないときは骨を伸ばして届かせる
//   hint：関節が曲がる向き
Vector3 TwoBone(Vector3 root, Vector3 end, float l1, float l2, Vector3 hint)
{
    Vector3 d = Vector3Subtract(end, root);
    float L = Vector3Length(d);
    if (L < 1e-4f) return root;
    if (L >= l1 + l2) { float k = L / (l1 + l2) * 1.0001f; l1 *= k; l2 *= k; }
    Vector3 u = Vector3Scale(d, 1.0f / L);
    float a = (l1 * l1 - l2 * l2 + L * L) / (2.0f * L);
    float h = sqrtf(fmaxf(l1 * l1 - a * a, 0.0f));
    Vector3 perp = Vector3Subtract(hint, Vector3Scale(u, Vector3DotProduct(hint, u)));
    float pl = Vector3Length(perp);
    perp = pl > 1e-4f ? Vector3Scale(perp, 1.0f / pl) : (Vector3){ 0, 0, 1 };
    return Vector3Add(Vector3Add(root, Vector3Scale(u, a)), Vector3Scale(perp, h));
}

// 肘：1 軸のヒンジ。曲がりは 0°（伸びきる）〜 ELBOW_MAX_FLEX° に制限し、曲がる向きは pole（体の下後方）の側だけ。
//   逆に曲がる・横に曲がることはない（肘は肩と手を結ぶ線と pole を含む面の上で、pole の側にしか出ない）。
//   手が肩に近すぎる（曲がりが上限を超える）ときは、手を肩から離す（*hand を直す）。
//   pole が肩と手を結ぶ線とほぼ同じ向きのときは、alt（体の外側）を混ぜて向きを決める
#define ELBOW_MAX_FLEX 150.0f
// 届かないとき、骨を伸ばしてよいのはここまで（それ以上は手・足の方を寄せる）。前は際限なく伸ばしていて、
//   試合の 15% ほどのフレームで腕が 1.1〜1.5 倍に伸びていた（ゴムのような腕）。腕は少しだけ許す（ラケットの位置がずれすぎないように）
#define ARM_MAX_STRETCH 1.10f
#define LEG_MAX_STRETCH 1.05f
PoseStats gPoseStats;
static float sArmMaxK = ARM_MAX_STRETCH;   // この腕で許す伸び（ラケットを持たない腕は伸ばさない）
static Vector3 ElbowIK(Vector3 s, Vector3 *hand, float l1, float l2, Vector3 pole, Vector3 alt)
{
    Vector3 d = Vector3Subtract(*hand, s);
    float L = Vector3Length(d);
    gPoseStats.limbs++;
    float maxK = l1 > 0.4f ? LEG_MAX_STRETCH : sArmMaxK;
    if (L > (l1 + l2) * maxK) {
        float k = L / (l1 + l2);
        gPoseStats.stretched++; if (k > gPoseStats.maxStretch) gPoseStats.maxStretch = k;
        if (l1 <= 0.4f) gPoseStats.armHist[k < 1.1f ? 0 : k < 1.2f ? 1 : k < 1.3f ? 2 : 3]++;
        if (l1 > 0.4f) { gPoseStats.legStretch++; if (k > gPoseStats.maxLeg) gPoseStats.maxLeg = k; }
        *hand = Vector3Add(s, Vector3Scale(d, (l1 + l2) * maxK / L));
        d = Vector3Subtract(*hand, s); L = Vector3Length(d);
    }
    float inner = (180.0f - ELBOW_MAX_FLEX) * DEG2RAD;   // 腕の内側の角度の下限
    float dmin = sqrtf(l1 * l1 + l2 * l2 - 2.0f * l1 * l2 * cosf(inner));
    Vector3 u = L > 1e-4f ? Vector3Scale(d, 1.0f / L) : (Vector3){ 0, -1, 0 };
    if (L < dmin) *hand = Vector3Add(s, Vector3Scale(u, dmin));
    Vector3 pn = Vector3Normalize(pole);
    Vector3 perp = Vector3Subtract(pn, Vector3Scale(u, Vector3DotProduct(pn, u)));
    float pl = Vector3Length(perp);
    if (pl < 0.35f) {   // pole が腕の線に近い：外側の向きを混ぜる
        Vector3 an = Vector3Normalize(alt);
        Vector3 ap = Vector3Subtract(an, Vector3Scale(u, Vector3DotProduct(an, u)));
        perp = Vector3Add(Vector3Scale(perp, pl / 0.35f), Vector3Scale(ap, 1.0f - pl / 0.35f));
    }
    return TwoBone(s, *hand, l1, l2, perp);
}

// 太さの変わる棒（体の部品）
static void Limb(Vector3 a, Vector3 b, float ra, float rb, Color c)
{
    DrawCylinderEx(a, b, ra, rb, 8, c);
    DrawSphere(a, ra, c);
    DrawSphere(b, rb, c);
}

static void DrawFigureBody(Vector3 pos, bool facingNegZ, Color shirt, const SwingAnim *a, float speed);
// 人を描く。アニメ調のときは、先に輪郭線（太らせた形の裏側）を描いてから、ふつうに描く
void DrawFigure(Vector3 pos, bool facingNegZ, Color shirt, const SwingAnim *a, float speed)
{
    // 輪郭線（背面法）：アニメ調・ドット風はいつも。パーツモデルは設定で付けられる
    if (gLook >= 1 || (gBodyModel == 1 && gModelOutline && PartsModelReady())) {
        rlDrawRenderBatchActive(); rlSetCullFace(RL_CULL_FACE_FRONT); gOutline = true;
        DrawFigureBody(pos, facingNegZ, shirt, a, speed);
        rlDrawRenderBatchActive(); rlSetCullFace(RL_CULL_FACE_BACK); gOutline = false;
    }
    DrawFigureBody(pos, facingNegZ, shirt, a, speed);
}
// 伸びて取る姿勢：取った球の位置（contactLocal。左利きは x を反転済み）から、腰を球の方へ出す量など（体の単位）。
//   描く（DrawFigureBody）とネットタッチの判定（LungeRootWorld）で同じ式を使う
typedef struct { float s, deep, lean, hipY, yaw; Vector2 dir; Vector3 ball; } LungePose;
static LungePose LungePoseOf(const SwingAnim *a, float sc)
{
    LungePose p = { .lean = 0.28f, .hipY = 0.76f, .dir = { a->lungeSide >= 0.0f ? 1.0f : -1.0f, 0.0f } };
    p.ball = (Vector3){ a->contactLocal.x / sc, Clamp(a->contactLocal.y / sc, 0.15f, 2.0f), a->contactLocal.z / sc };
    float rc = sqrtf(p.ball.x * p.ball.x + p.ball.z * p.ball.z);
    if (rc > 0.3f) p.dir = (Vector2){ p.ball.x / rc, p.ball.z / rc };
    p.deep = Clamp01((rc - LUNGE_R) / (REACH_SIDE + STRETCH_GROUND - LUNGE_R));   // 0 = 少し遠い、1 = 伸びきる（2.6m）
    p.lean = 0.28f + 0.14f * p.deep;          // 上体を球の方へ倒す
    p.hipY = 0.76f - 0.20f * p.deep;          // 深く踏み込むほど腰が落ちる
    // 打つ方の肩を球へ向ける（バックは背中を半分ネットに向けて、片手を伸ばす）
    p.yaw = Clamp(atan2f(-p.dir.y, p.dir.x), -115.0f * DEG2RAD, 60.0f * DEG2RAD);
    float shw0 = 0.20f, shY = p.hipY + 0.55f;
    float shAlong = p.lean + shw0 * (cosf(p.yaw) * p.dir.x - sinf(p.yaw) * p.dir.y);   // 肩が球の方へどれだけ出ているか
    float dy = shY - p.ball.y, armR = 1.06f;                                             // 腕 0.60 ＋ ラケットの面の中心まで 0.50（少し曲げた分を引く）
    float hr = sqrtf(fmaxf(armR * armR - dy * dy, 0.09f));
    p.s = Clamp(rc - (shAlong + hr), 0.0f, 1.20f);
    return p;
}
// 伸びきったときの腰（体の中心）の位置（世界）。伸びて取っていなければ pos のまま
Vector3 LungeRootWorld(Vector3 pos, bool facingNegZ, const SwingAnim *a)
{
    if (!(a->lungeT > 0.0f && a->downT <= 0.0f && !a->lastContact.overhead)) return pos;
    SwingAnim m = *a;
    if (a->lefty) { m.contactLocal.x = -a->contactLocal.x; m.lungeSide = -a->lungeSide; }
    float sc = a->scale > 0.0f ? a->scale : 1.0f, MX = a->lefty ? -1.0f : 1.0f;
    LungePose p = LungePoseOf(&m, sc);
    return LocalToWorld(pos, facingNegZ, (Vector3){ MX * p.dir.x * p.s * sc, 0.0f, p.dir.y * p.s * sc });
}

static void DrawFigureBody(Vector3 pos, bool facingNegZ, Color shirt, const SwingAnim *a, float speed)
{
    Color skin = a->skin.a ? a->skin : (Color){ 236, 196, 158, 255 }, frame = { 35, 35, 40, 255 };
    float sc = a->scale > 0.0f ? a->scale : 1.0f;   // 体の大きさ（身長）
    // 体つき（選手ごと）
    float bSh = a->bShoulder > 0.0f ? a->bShoulder : 1.0f, bBu = a->bBulk > 0.0f ? a->bBulk : 1.0f;
    float bAr = a->bArm > 0.0f ? a->bArm : 1.0f, bLg = a->bLeg > 0.0f ? a->bLeg : 1.0f, bWa = a->bWaist > 0.0f ? a->bWaist : 1.0f;
    Color shorts = a->shorts.a ? a->shorts : (Color){ 245, 245, 248, 255 };
    Color shoe = a->shoe.a ? a->shoe : (Color){ 250, 250, 252, 255 }, sole = { 120, 120, 130, 255 }, sock = { 250, 250, 250, 255 };
    Color hair = a->hair.a ? a->hair : (Color){ 70, 50, 35, 255 };
    // 体をモデルで描く：図形は描かずに、関節の位置だけ集める。パーツモデルは頭（顔・髪）も、スキンの試作は首から下だけ
    bool partsM = gBodyModel == 1 && PartsModelReady();
    bool skinM = gBodyModel == 2 && BodyModelReady();   // スキニングのモデル（models/players/pNN.glb）：頭・顔・髪もモデル
    bool useM = partsM || skinM;
    BodyPose bp = { 0 };
    // 左利き：右利きの動きで計算して、最後に左右を反転して描く（体の左右の値も反転しておく）
    SwingAnim mir;
    if (a->lefty) {
        mir = *a;
        mir.contactLocal.x = -a->contactLocal.x;
        mir.slideSide = -a->slideSide; mir.lungeSide = -a->lungeSide; mir.velX = -a->velX;
        a = &mir;
    }
    float MX = a->lefty ? -1.0f : 1.0f;
    #define W(x, y, z) LocalToWorld(pos, facingNegZ, (Vector3){ MX * (x) * sc, (y) * sc, (z) * sc })
    #define WV(v) W((v).x, (v).y, (v).z)

    // ---- 伸びて取る：ぎりぎり届く球へ、足を大きく踏み出して体ごと球の方へ出て、腕とラケットを伸ばしきる ----
    //   取った球の位置（contactLocal）から、腕とラケットを伸ばしても届かない分だけ、体（腰）を球の方へ出す（stS）。
    //   体の大きさ（sc）の単位で計算するので、背の高い選手ほど遠くまで届いて見える（判定の届く範囲も身長で変わる）。
    //   stE：取った瞬間に伸びきり、少し止まってから戻る。stDir：球の向き（体から見て x = 右、z = 前）
    float stS = 0.0f, stE = 0.0f, stDeep = 0.0f, stLean = 0.28f, stHipY = 0.76f, stYaw = 0.0f;
    Vector2 stDir = { a->lungeSide >= 0.0f ? 1.0f : -1.0f, 0.0f };
    Vector3 stBall = { 0 };   // 球の位置（体の単位。腰を出す前の体から見て）
    bool stOn = a->lungeT > 0.0f && a->downT <= 0.0f && !a->lastContact.overhead;
    if (stOn) {
        float dur = a->lungeDur > 0.0f ? a->lungeDur : LUNGE_TIME, el = dur - a->lungeT;
        stE = el < 0.07f ? Smooth01(el / 0.07f) : 1.0f - Smooth01((el - 0.24f) / fmaxf(dur - 0.24f, 0.05f));
        LungePose lp = LungePoseOf(a, sc);
        stBall = lp.ball; stDir = lp.dir; stDeep = lp.deep; stLean = lp.lean; stHipY = lp.hipY; stYaw = lp.yaw; stS = lp.s;
    }
    Vector3 stRoot = { stDir.x * stS * stE, 0.0f, stDir.y * stS * stE };   // 腰を出す量（体の単位）
    Vector3 pos0 = pos;                                                    // 腰を出す前の位置（後ろ足が残る所）
    pos = LocalToWorld(pos, facingNegZ, (Vector3){ MX * stRoot.x * sc, 0.0f, stRoot.z * sc });
    if (stOn && fabsf(pos.x) < NET_POST_X + 0.5f) {   // 伸びても、体はネットを越えない（ネットに触れた所で止める。めり込んで見えないように。触れたら失点かはルールの設定）
        float sd = pos0.z >= 0.0f ? 1.0f : -1.0f, lim = fminf(sd * pos0.z, NET_BODY_R);
        if (sd * pos.z < lim) pos.z = sd * lim;
    }
    // 足元の影（光と反対の向きへ少しずらす）。地面に立っている感じを出す。伸びて取るときは体について動く
    if (!gOutline) {
        rlDrawRenderBatchActive(); rlDisableDepthMask();   // たまっている図形を先に描いてから切り替える（後で描かれると奥が透ける）
        if (FX_SOFT_SHADOW && gLook == 0) FigureShadow(pos, sc);   // 柔らかい影（ふつうの見た目だけ。アニメ調・ドット風は下の今までの影）
        else
        for (int k = 0; k < 3; k++)
            DrawCylinder((Vector3){ pos.x - 0.10f - 0.06f * k, 0.006f, pos.z - 0.12f - 0.07f * k }, 0.34f - 0.06f * k, 0.34f - 0.06f * k, 0.001f, 18, Fade(BLACK, 0.12f));
        rlDrawRenderBatchActive(); rlEnableDepthMask();
    }

    if (a->downT > 0.0f) {
        // 飛びついて倒れている
        float s = a->lastContact.forehand ? 1.0f : -1.0f;
        Limb(W(s * 0.15f, 0.18f, 0.0f), W(s * 0.80f, 0.22f, 0.15f), 0.15f, 0.16f, shirt);
        DrawSphere(W(s * 1.12f, 0.22f, 0.2f), 0.11f, skin);
        Limb(W(s * 0.1f, 0.14f, 0.0f), W(-s * 0.25f, 0.12f, -0.08f), 0.10f, 0.09f, shorts);
        Limb(W(-s * 0.25f, 0.12f, -0.08f), W(-s * 0.7f, 0.08f, -0.15f), 0.06f, 0.05f, skin);
        Limb(W(-s * 0.25f, 0.12f, 0.12f), W(-s * 0.65f, 0.08f, 0.2f), 0.06f, 0.05f, skin);
        Limb(W(s * 0.9f, 0.25f, 0.2f), W(s * 1.40f, 0.08f, 0.35f), 0.045f, 0.04f, skin);
        DrawRacket(W(s * 1.45f, 0.06f, 0.36f), Vector3Subtract(W(s * 1.0f, 0.0f, 0.3f), W(0, 0, 0)), (Vector3){ 0, 1, 0 }, frame);
        return;
    }

    (void)speed;
    // ---- 動きの量：走る向き（体から見て）と速さ ----
    float vx = a->velX, vz = a->velZ;
    float spd = sqrtf(vx * vx + vz * vz);
    float move = Clamp(spd / 6.0f, 0.0f, 1.0f);
    float mdx = spd > 0.05f ? vx / spd : 0.0f, mdz = spd > 0.05f ? vz / spd : 0.0f;
    float ph = a->runPhase;

    // ---- 体のひねり：構えで横を向き、振りながら前へ戻る ----
    int stroke; Vector3 nrm, hand, rdir; bool hasHand;
    SwingAnim stA;
    if (stOn) {   // 伸びて取る：球の位置を、腰を出した後の体から見た位置に（振りの「当たる点」が実際の球の所に来る）
        stA = *a;
        stA.contactLocal = (Vector3){ stBall.x - stRoot.x, stBall.y, stBall.z - stRoot.z };
        a = &stA;
    }
    Vector3 rl = RacketPose(a, &stroke, &nrm, &hand, &rdir, &hasHand);
    float sgnK = (stroke == 1) ? -1.0f : 1.0f;
    float yaw = 0.0f;
    bool swinging = a->swingT >= 0.0f && a->swingT < SWING_TIME;
    // 構えでは横を向く（ストロークは 75°、片手バックは 95°、サーブ・スマッシュはほぼ真横の 90°）。腰は肩の 6 割回る
    bool volleyPose = swinging ? (a->lastContact.volley && !a->lastContact.overhead) : a->atNet;
    bool oneHandBack = stroke == 1 && (a->oneHanded || a->slice);
    float turn = (stroke == 2) ? 90.0f : (volleyPose ? (stroke == 1 ? 45.0f : 30.0f) : (oneHandBack ? 95.0f : 75.0f));   // ボレーは肩をあまり回さない
    float endTurn = volleyPose ? 10.0f : (oneHandBack ? 20.0f : -35.0f);   // 片手バックは肩を開ききらない（横向きのまま振り抜く）
    if (swinging)            yaw = sgnK * Lerp(turn, endTurn, EaseOut(a->swingT / SWING_TIME));
    else if (a->windup > 0)  yaw = sgnK * turn * Clamp01(a->windup * 1.4f);
    else if (a->serveStance) yaw = 80.0f;                     // サーブの構え：横を向く
    yaw *= DEG2RAD;
    float stW = stOn ? stE * Smooth01((stDeep - 0.10f) / 0.25f) : 0.0f;   // 伸びた形の効き具合（少し遠いだけの球は今までどおり）
    yaw = Lerp(yaw, stYaw, stW);
    float hipYaw = yaw * 0.6f;
    // 走り方：横へゆっくりなら、足を交差させずに横へ跳ねる（サイドステップ。体はネットを向いたまま）。
    //   横へ速く長く走るときは、体を走る向きへ回して走る。打つ準備（溜め）に入ったら正面へ戻す
    bool freeBody = !swinging && a->smashT <= 0.0f && a->celebT <= 0.0f && !a->serveStance;
    float lat = fabsf(mdx);
    float shuffle = freeBody ? Smooth01((lat - 0.70f) / 0.15f) * (1.0f - Smooth01((spd - 3.6f) / 0.8f)) * Smooth01(spd / 0.8f) : 0.0f;
    float runTurn = freeBody ? Smooth01((spd - 3.5f) / 1.5f) * (1.0f - Clamp01(a->windup * 2.0f)) : 0.0f;
    float runYaw = (spd > 0.05f && mdz > -0.3f) ? Clamp(atan2f(mdx, fmaxf(mdz, 0.0f)), -1.2f, 1.2f) * runTurn : 0.0f;
    // 後ろへ速く下がるとき（ロブを追う・深い球から下がる）：前を向いたまま後ろ歩きせず、体を横〜後ろへ回して走る。
    //   顔は肩越しにネット（ボール）の方を見る。真後ろなら 110° ほど回す（フォア側へ）。ゆっくり下がるときは前を向いたまま
    {
        float backK = freeBody ? Smooth01((-mdz - 0.30f) / 0.40f) * Smooth01((spd - 2.2f) / 1.5f) * (1.0f - Clamp01(a->windup * 2.0f)) : 0.0f;
        if (backK > 0.0f) {
            float sgnB = mdx >= -0.05f ? 1.0f : -1.0f;
            float th = sgnB * fabsf(atan2f(mdx, mdz));             // 走る向き（右後ろ＝プラス）
            float by = Clamp(th * 0.62f, -1.95f, 1.95f);
            runYaw = Lerp(runYaw, by, backK);
        }
    }
    yaw += runYaw; hipYaw += runYaw;
    // 股抜き：体ごと後ろ（走る先）を向いて、深く前に屈む
    bool tweenerSw = swinging && a->lastContact.tweener;
    float twK = tweenerSw ? Smooth01(a->swingT / 0.05f) * (1.0f - Smooth01((a->swingT - 0.22f) / 0.08f)) : 0.0f;
    if (tweenerSw) { yaw = PI; hipYaw = PI; }
    float stanceK = swinging ? 1.0f - Clamp01(a->swingT / SWING_TIME) : Clamp01(a->windup * 1.4f);   // 足を前後に開く量
    // ボレー：当てるのに合わせて、球と反対の足（フォアなら左）を球の方へ踏み込む。低い球は膝を曲げて沈む
    bool volleySwing = swinging && a->lastContact.volley && !a->lastContact.overhead;
    float volStep = volleySwing ? Smooth01(a->swingT / SWING_LEAD) : 0.0f;
    float volLow = volleySwing ? Clamp((0.95f - a->contactLocal.y) * 0.6f, 0.0f, 0.32f) * Smooth01(a->swingT / 0.06f) : 0.0f;

    // ---- 腰の高さ：構えでは膝を曲げて低く、走ると上下に弾む ----
    // 膝はいつも曲げておく（構え・走り）。引くときにさらに沈み（ため）、振りながら脚で押し上げる
    float load = 0.0f;
    if (swinging && !a->lastContact.volley && !a->lastContact.overhead)
        load = KNEE_LOAD * (1.0f - Smooth01((a->swingT - 0.03f) / 0.14f));
    else if (!swinging) load = KNEE_LOAD * Clamp01(a->windup);
    float hipY = 0.88f - KNEE_BEND * (1.0f - 0.3f * move) - load - 0.03f * move * fabsf(sinf(ph));
    Vector3 leanV = { mdx * 0.14f * move, 0.0f, 0.05f + mdz * 0.14f * move };   // 前傾（走る向きへ）
    hipY -= 0.30f * a->crouch;                 // しゃがむ（Q）：腰を落として前に屈む
    if (tweenerSw) { hipY -= 0.14f * twK; leanV.z = -0.05f - 0.34f * twK; leanV.x = 0.0f; }   // 股抜き：後ろ（体の向いた方）へ屈む
    hipY -= 0.05f * shuffle;                   // サイドステップは低い姿勢で
    hipY -= volLow; leanV.z += 0.5f * volLow + 0.06f * volStep;
    leanV.z += 0.10f * a->crouch;
    // ナダルのフォア：オープンスタンスで沈み込み、振り上げと一緒に体ごと跳び上がる
    bool lasso = a->fhStyle == 1 && stroke == 0 && !volleyPose && !a->slice && (swinging || a->windup > 0.0f);
    if (lasso) {
        if (swinging) {
            float u2 = Clamp01((a->swingT - 0.03f) / 0.22f);
            pos.y += 0.12f * sinf(PI * u2);
            hipY += 0.04f * sinf(PI * u2) - 0.06f * (1.0f - Clamp01(a->swingT / 0.06f));
        } else hipY -= 0.06f * Clamp01(a->windup);
        stanceK *= 0.25f;   // 足は前後に開かない（オープンスタンス）
    }
    // 肩より高い球をストロークで打つとき：跳びながら打つ（高い打点に合わせる。ジャンピングフォア・バック）
    if (swinging && stroke != 2 && !a->lastContact.volley && !lasso && a->contactLocal.y > 1.45f) {
        float hk2 = Clamp01((a->contactLocal.y - 1.45f) / 0.35f);
        float u3 = Clamp01((a->swingT + 0.02f) / 0.26f);
        pos.y += 0.20f * hk2 * sinf(PI * u3);
    }
    // スプリットステップ：相手が打つのに合わせて小さく跳び、足を広げて膝を曲げて着地する
    float splitWide = 0.0f;
    if (a->splitT > 0.0f && !swinging && stroke != 2 && !a->serveStance && a->downT <= 0.0f) {
        float u = 1.0f - a->splitT / SPLIT_TIME, kk = 1.0f - 0.6f * move;
        if (u < 0.5f) pos.y += 0.09f * sinf(PI * u / 0.5f) * kk;
        else          hipY -= 0.08f * sinf(PI * (u - 0.5f) / 0.5f) * kk;
        splitWide = Clamp01(u / 0.4f) * Clamp01((1.0f - u) / 0.25f) * kk;
    }
    // ポイント後のしぐさ
    CelebOut co = { 0 };
    bool celeb = CelebPose(a, &co);
    if (celeb) { hipY += KNEE_BEND * co.k; hipY -= co.hipDrop + 0.42f * co.kneel; leanV.z += co.lean; pos.y += co.jump; }   // しぐさの間は膝を伸ばす
    if (celeb) { yaw += co.turn; hipYaw += co.turn * 0.8f; }   // 横を向く・後ろを向く（シャラポワ）
    leanV.z += 0.12f * a->slouch;              // 背中を丸める
    // よろめき：打った方へ体が流れて傾き、腰が落ちる（立て直すにつれて戻る）
    float stg = (!swinging || a->swingT > 0.12f) ? a->staggerK : 0.0f;
    if (stg > 0.0f) { leanV.x += a->staggerSide * 0.18f * stg; leanV.z -= 0.05f * stg; hipY -= 0.05f * stg; }
    if (a->smashT > 0.0f) {                    // 叩きつけるたびに前へかがむ
        float down = Clamp01((1.9f - hand.y) / 1.3f);
        leanV.z += 0.28f * down; hipY -= 0.10f * down;
    }

    // ---- サーブ・スマッシュ：トスで膝を深く曲げて反り、振るときに伸び上がって跳ぶ ----
    bool overheadPose = (stroke == 2) && (swinging || a->windup > 0.0f || a->serveStance) && move < 0.5f;
    float jump = 0.0f, ohU = 0.0f;
    float ohAir = 0.0f;
    if (overheadPose && a->smash) {
        // スマッシュ：後ろ足で踏み切って跳び、空中で脚を入れ替える（シザースキック）。高い球ほど高く跳ぶ
        if (swinging) {
            ohU = Clamp01(a->swingT / SWING_TIME);
            ohAir = sinf(PI * Clamp01(ohU * 1.6f));
            // 高い球ほど高く跳ぶ。届かない高さ（3.05m 超）は思い切り跳ぶ（最大 0.6m）
            float jh = a->contactLocal.y > OVERHEAD_MAX_H ? Clamp(0.30f + (a->contactLocal.y - OVERHEAD_MAX_H) * 0.8f, 0.30f, 0.62f)
                     : (a->contactLocal.y > 2.55f ? 0.30f : 0.14f);
            jump = jh * ohAir;
            hipY = 0.90f;
            leanV = (Vector3){ 0.0f, 0.0f, -0.08f + 0.25f * ohU };
        } else {
            float w = Clamp01(a->windup);
            hipY = 0.88f - 0.07f * w;                                    // 膝は軽く曲げるだけ
            leanV = (Vector3){ 0.03f * w, 0.0f, -0.06f * w };            // 後ろ足に体重を乗せる
        }
        pos.y += jump;
    } else if (overheadPose) {
        if (swinging) {
            ohU = Clamp01(a->swingT / SWING_TIME);
            jump = 0.20f * sinf(PI * Clamp01(ohU * 1.5f));
            hipY = 0.93f;
            leanV = (Vector3){ 0.0f, 0.0f, -0.04f + 0.22f * ohU };     // 打ちながら前へ倒れ込む
        } else {
            float w = Clamp01(a->windup);
            hipY = 0.88f - 0.17f * w;                                    // トロフィー：膝を深く曲げる
            leanV = (Vector3){ 0.06f * w, 0.0f, -0.10f * w };            // 後ろに反る
        }
        pos.y += jump;
    }

    // ---- 跳んで伸びて取る（リターンなどで遠い球）：球の方へ跳び、体を倒して足を大きく開く ----
    bool lunging = a->lungeT > 0.0f && !overheadPose;
    float stHop = 0.0f;
    if (lunging) {
        float pr = 1.0f - a->lungeT / (a->lungeDur > 0.0f ? a->lungeDur : LUNGE_TIME);
        stHop = 0.22f * sinf(PI * Clamp01(pr * 1.3f)) * (1.0f - 0.75f * stW);   // 深く踏み込むときは跳ばない（足を地面に残して伸びる）
        pos.y += stHop;
        leanV = (Vector3){ stDir.x * Lerp(0.28f, stLean, stW), 0.0f, 0.10f + stDir.y * stLean * stW };
        hipY = Lerp(0.76f, stHipY, stW);
        hipYaw = stYaw * 0.5f * stW;
    }

    // ---- 脚：ショーツ（太ももの半分まで）、脚、白いソックス、シューズ ----
    Vector3 hips[2], feet[2], knees[2]; float toes[2];
    if (a->sliding || lunging) {
        // スライド・飛びつき：腰を落として足を大きく開く。スライドは足元に滑った跡
        float sd = lunging ? a->lungeSide : (a->slideSide >= 0.0f ? 1.0f : -1.0f);
        if (!lunging) hipY = 0.70f;
        float lift = lunging ? 0.10f * (1.0f - stW) : 0.0f;
        hips[0] = (Vector3){ sd * 0.10f + leanV.x * 0.3f, hipY, 0.0f };  feet[0] = (Vector3){ sd * 0.85f, 0.07f, 0.10f };
        hips[1] = (Vector3){ -sd * 0.10f + leanV.x * 0.3f, hipY, 0.0f }; feet[1] = (Vector3){ -sd * 0.40f, 0.07f + lift, -0.20f };
        if (lunging && stW > 0.0f) {
            // 伸びて取る：前の足は球の方へ大きく踏み出し、後ろの足は元の場所に残す（届かなくなったら、つま先を引きずってついてくる）。
            //   脚の長さ（0.90）を超えないように、足を置く所を腰から届く範囲に収める
            float legH = sqrtf(fmaxf(0.88f * 0.88f - (hipY - 0.07f) * (hipY - 0.07f), 0.04f));   // 腰の高さから、足が横へ届く距離
            Vector3 lead = { hips[0].x + stDir.x * legH * 0.92f, 0.07f, hips[0].z + stDir.y * legH * 0.92f + 0.06f };
            Vector3 trail = { -stRoot.x - sd * 0.22f, 0.07f, -stRoot.z - 0.14f };                 // 元の立ち位置のあたり
            float tx = trail.x - hips[1].x, tz = trail.z - hips[1].z, tl = sqrtf(tx * tx + tz * tz);
            if (tl > legH) { trail.x = hips[1].x + tx * legH / tl; trail.z = hips[1].z + tz * legH / tl; }
            feet[0] = Vector3Lerp(feet[0], lead, stW);
            feet[1] = Vector3Lerp(feet[1], trail, stW);
        }
        // 膝：1 軸のヒンジ（0〜150°）。前に曲がる
        knees[0] = ElbowIK(hips[0], &feet[0], 0.45f, 0.45f, (Vector3){ sd * 0.3f, 0.6f, 0.4f }, (Vector3){ sd, 0.0f, 0.0f });
        knees[1] = ElbowIK(hips[1], &feet[1], 0.45f, 0.45f, (Vector3){ 0.0f, 0.2f, 1.0f }, (Vector3){ -sd, 0.0f, 0.0f });
        toes[0] = sd * 1.0f; toes[1] = sd * 0.6f;
        if (!lunging) DrawCylinderEx(W(sd * 0.80f, 0.01f, 0.05f), W(sd * 1.40f, 0.01f, 0.05f), 0.05f, 0.02f, 6, Fade(RAYWHITE, 0.5f));
    } else {
        for (int i = 0; i < 2; i++) {
            float sd = i == 0 ? 1.0f : -1.0f;
            float p = ph + (i == 0 ? 0.0f : PI);
            float width = 0.14f + 0.10f * (1.0f - move) + 0.10f * splitWide + 0.10f * twK;   // 股抜き：足を開く
            float stride = 0.52f * move * (1.0f - shuffle);
            // 構え・振り：前足（フォアなら左）を踏み出し、後ろ足を引く。足と腰は横を向く
            float hc = cosf(hipYaw), hs = sinf(hipYaw);
            float bx = sd * width, bz = (sd == -sgnK ? 0.20f : -0.10f) * stanceK;
            if (volleySwing) {   // 踏み込む足は前へ大きく、少し球の側へ
                bz = (sd == -sgnK ? 0.36f : -0.06f) * volStep;
                if (sd == -sgnK) bx += sgnK * 0.10f * volStep;
            }
            Vector3 hip  = { sd * 0.10f * hc + leanV.x * 0.3f, hipY, -sd * 0.10f * hs + leanV.z * 0.3f };
            // 走り：振り出す足（cos>0）は膝を上げ、後ろへ蹴った足はかかとを上げる
            float sw = fmaxf(cosf(p), 0.0f);
            float lift = (0.20f * powf(sw, 0.7f) + 0.10f * fmaxf(-sinf(p), 0.0f) * sw) * move * (1.0f - shuffle);
            Vector3 foot = { bx * hc + bz * hs + mdx * sinf(p) * stride, 0.07f + lift,
                             -bx * hs + bz * hc + mdz * sinf(p) * stride };
            if (shuffle > 0.0f) {
                // サイドステップ：両足の間が開いて閉じるのを繰り返す（足は交差しない）。小さく跳ねる
                float open = 0.5f + 0.5f * sinf(ph);
                foot.x += sd * (0.08f + 0.14f * open) * shuffle;
                foot.y += 0.05f * fabsf(cosf(ph)) * shuffle;
            }
            float toe = hipYaw + sd * 0.30f;                             // つま先の向き（少し外向き）
            if (overheadPose) {
                // 横向きに構える：左足を前（つま先は右前のポストの方）、右足は後ろでベースラインと平行。
                //   跳んだら右足を後ろに蹴り上げる
                if (a->smash && swinging) {
                    // シザースキック：後ろ（右）足が前へ、前（左）足が後ろへ蹴り上がって入れ替わる
                    float sc = Smooth01(ohU * 2.2f), base = 0.07f - jump + jump * 0.85f;
                    foot = (sd < 0) ? Vector3Lerp((Vector3){ -0.10f, base, 0.26f }, (Vector3){ -0.18f, base + 0.25f * ohAir, -0.35f }, sc)
                                    : Vector3Lerp((Vector3){ 0.26f, base, -0.24f }, (Vector3){ 0.12f, base + 0.08f * ohAir, 0.30f }, sc);
                } else {
                    foot = (sd < 0) ? (Vector3){ -0.10f, 0.07f - jump, 0.26f }
                                    : (Vector3){ 0.26f, 0.07f - jump + 0.25f * ohU, -0.24f - 0.20f * ohU };
                    if (jump > 0.0f) foot.y += jump * 0.6f;   // 跳んでいる間は足も浮く
                }
                toe = (sd < 0) ? 0.75f : 1.50f;
                hip.x = sd * 0.10f * cosf(0.9f); hip.z = -sd * 0.10f * sinf(0.9f) + leanV.z * 0.3f;
            }
            if (celeb) {   // 膝を上げる（バモス・ジャンプ）、膝をつく（足を後ろへ）
                float lift = sd < 0 ? co.liftL : co.liftR;
                foot.y += lift; foot.z += 0.55f * lift;
                foot.z -= 0.50f * co.kneel; foot.y = fmaxf(foot.y, 0.07f);
            }
            Vector3 hint = { sd * 0.25f * cosf(hipYaw) + sinf(hipYaw), 0.0f, -sd * 0.25f * sinf(hipYaw) + cosf(hipYaw) };
            hips[i] = hip; feet[i] = foot; toes[i] = toe;
            knees[i] = ElbowIK(hip, &foot, 0.44f, 0.44f, hint, (Vector3){ sd, 0.0f, 0.0f });   // 膝：1 軸のヒンジ（0〜150°）。前（少し外）に曲がる
            feet[i] = foot;
        }
    }
    Vector3 toePs[2];
    for (int i = 0; i < 2; i++) {
        Vector3 hp = hips[i], kn = knees[i], ft = feet[i];
        Vector3 mid = Vector3Lerp(hp, kn, 0.55f);                                // ショーツの裾
        Vector3 sockTop = Vector3Lerp(kn, ft, 0.78f);
        if (useM) { float tx = sinf(toes[i]), tz = cosf(toes[i]); toePs[i] = (Vector3){ ft.x + tx * 0.16f, ft.y - 0.045f, ft.z + tz * 0.16f }; continue; }
        Limb(WV(kn), WV(ft), 0.050f * bLg, 0.040f * bLg, skin);                    // すね
        Limb(WV(hp), WV(kn), 0.068f * bLg, 0.052f * bLg, skin);                    // 太もも
        // ショーツの脚の部分：股関節より少し下から始める（太ももが前に傾くと、上の端がシャツの裾から飛び出すので）
        if (!a->female) DrawCylinderEx(WV(Vector3Lerp(hp, mid, 0.22f)), WV(mid), 0.092f * fmaxf(bLg, 1.0f), 0.088f * fmaxf(bLg, 1.0f), 10, shorts);
        DrawCylinderEx(WV(sockTop), WV(ft), 0.046f, 0.044f, 8, sock);              // ソックス
        float tx = sinf(toes[i]), tz = cosf(toes[i]);
        Vector3 heel = { ft.x - tx * 0.06f, ft.y - 0.035f, ft.z - tz * 0.06f };
        Vector3 toeP = { ft.x + tx * 0.16f, ft.y - 0.045f, ft.z + tz * 0.16f };
        Limb(WV(heel), WV(toeP), 0.047f, 0.040f, shoe);                            // シューズ
        DrawCylinderEx(W(heel.x, heel.y - 0.035f, heel.z), W(toeP.x, toeP.y - 0.03f, toeP.z), 0.035f, 0.030f, 6, sole);
    }

    // ---- 胴：腰（ショーツ）→ ウエスト → 胸。胸は横に広く、肩の線はひねりに合わせて回る ----
    {   // 確かめる用：肩と腰のねじれ
        float tw = fabsf(atan2f(sinf(yaw - hipYaw), cosf(yaw - hipYaw))) * RAD2DEG;
        gPoseStats.frames++; if (tw > gPoseStats.maxTwist) gPoseStats.maxTwist = tw; if (tw > 75.0f) gPoseStats.twisted++;
    }
    float cy = cosf(yaw), sy = sinf(yaw), hcy = cosf(hipYaw), hsy = sinf(hipYaw);
    Vector3 pelvis = { leanV.x * 0.3f, hipY + 0.02f, leanV.z * 0.3f };
    Vector3 waist  = { leanV.x * 0.55f, hipY + 0.20f, leanV.z * 0.55f };
    float twBend = 0.20f * twK;   // 股抜き：上体を前へ倒した分だけ胸と肩が下がる
    Vector3 chest  = { leanV.x, hipY + 0.42f - twBend, leanV.z };
    float shw = (a->female ? 0.18f : 0.20f) * bSh;   // 肩幅
    Vector3 rShoulder = { chest.x + shw * cy, hipY + 0.55f - 1.2f * twBend, chest.z - shw * sy };
    Vector3 lShoulder = { chest.x - shw * cy, hipY + 0.55f - 1.2f * twBend, chest.z + shw * sy };
    // ショーツの腰：左右の股関節を包む（丸くしない）
    {
        Vector3 hl = { pelvis.x - 0.085f * hcy, pelvis.y, pelvis.z + 0.085f * hsy };
        Vector3 hr = { pelvis.x + 0.085f * hcy, pelvis.y, pelvis.z - 0.085f * hsy };
        if (useM && !a->female) { }   // モデルのショーツ
        else if (a->female) {
            // スカート：腰から広がる（走ると裾が揺れる）
            float fl = 0.27f + 0.03f * move * fabsf(sinf(ph * 2.0f));
            DrawCylinderEx(W(pelvis.x, pelvis.y + 0.13f, pelvis.z), W(pelvis.x * 1.2f, pelvis.y - 0.20f, pelvis.z * 1.2f), 0.15f, fl, 14, shorts);
        } else {
            DrawCylinderEx(W(hl.x, hl.y - 0.05f, hl.z), W(hl.x, hl.y + 0.01f, hl.z), 0.098f * bWa, 0.096f * bWa, 10, shorts);
            DrawCylinderEx(W(hr.x, hr.y - 0.05f, hr.z), W(hr.x, hr.y + 0.01f, hr.z), 0.098f * bWa, 0.096f * bWa, 10, shorts);
            // 腰まわりを 1 つのだ円の筒で包む（左右の筒だけだと前と後ろにすき間ができて、シャツの裾が見えていた）。下はふさぐ（股）
            Vector3 hipSideS = Vector3Subtract(W(hcy, 0, -hsy), W(0, 0, 0));
            Vector3 pb = { pelvis.x, pelvis.y - 0.140f, pelvis.z }, pt = { pelvis.x, pelvis.y + 0.020f, pelvis.z };   // 上はシャツの下に隠れる。下は股まで
            LitEllipseTube(WV(pb), WV(pt), hipSideS, hipSideS, 0.165f * bWa, 0.108f * bBu, 0.168f * bWa, 0.108f * bBu, 16, shorts, true, true);
        }
    }
    // シャツ：1 つの胴。横に広く前後に薄い楕円の断面で、腰 → 胸 → 肩となめらかにつなぐ。腰と肩の向きの違いでねじれる
    if (!useM) {
        float fs = a->female ? 0.90f : 1.0f;
        Vector3 hipSide = Vector3Subtract(W(hcy, 0, -hsy), W(0, 0, 0)), shSide = Vector3Subtract(W(cy, 0, -sy), W(0, 0, 0));
        // シャツは出して着る（ショーツに入れない）：裾は腰より下まで垂れ、ショーツより少し大きい
        bool untucked = !a->female;
        Vector3 c0 = { pelvis.x, hipY + (untucked ? -0.035f : 0.07f), pelvis.z };
        Vector3 c1 = { waist.x, hipY + 0.22f, waist.z };
        Vector3 c2 = { chest.x, hipY + 0.47f - twBend, chest.z };
        Vector3 c3 = { chest.x, hipY + 0.57f - 1.2f * twBend, chest.z };
        if (untucked) LitEllipseTube(WV(c0), WV(((Vector3){ c1.x, c1.y + 0.015f, c1.z })), hipSide, hipSide, 0.198f * bWa, 0.132f * bBu, 0.150f * bWa, 0.100f * bBu, 14, shirt, false, false);   // 裾は開いている（上は次の筒とぴったり合わせる）
        else LitEllipseTube(WV(c0), WV(c1), hipSide, hipSide, 0.160f * fs * bWa, 0.110f * bBu, 0.150f * fs * bWa, 0.100f * bBu, 14, shirt, false, true);
        LitEllipseTube(WV(c1), WV(c2), hipSide, shSide, 0.150f * fs * bWa, 0.100f * bBu, 0.190f * fs * bSh, 0.118f * bBu, 14, shirt, false, false);
        LitEllipseTube(WV(c2), WV(c3), shSide, shSide, 0.190f * fs * bSh, 0.118f * bBu, 0.120f * fs * bSh, 0.075f * bBu, 14, shirt, true, false);
    }
    if (!useM) Limb(WV(lShoulder), WV(rShoulder), 0.062f * bBu, 0.062f * bBu, shirt);
    // 首と頭。髪（後ろと上を覆う）、選手によってはヘッドバンド
    Vector3 neckB = { chest.x * 1.05f, hipY + 0.58f - 1.25f * twBend, chest.z * 1.05f };
    Vector3 head  = { chest.x * 1.12f, hipY + 0.79f - 1.5f * twBend, chest.z * 1.12f + 0.01f };
    head.y -= 0.04f * a->slouch; head.z += 0.05f * a->slouch;                   // うつむく
    if (celeb) {
        head.x += 0.03f * sinf(co.e * 12.0f) * co.headShake;                   // 首を振る
        head.z -= 0.03f * co.headUp; head.y += 0.02f * co.headUp;              // 天を仰ぐ
    }
    if (!useM) DrawCylinderEx(WV(neckB), WV(head), 0.050f * bBu, 0.045f * bBu, 8, skin);
    // 顔の向き：肩の向きの 3 割（構え・サーブでもネットの方を見る）。体ごと回るしぐさ（後ろを向く）ではそのまま回る。天を仰ぐ・うつむく
    float turnC = celeb ? co.turn : 0.0f;
    float headYaw = (yaw - turnC) * 0.30f + turnC;
    float pitchH = (celeb ? -0.45f * co.headUp : 0.0f) + 0.35f * a->slouch;   // プラス＝うつむく
    if (tweenerSw) { headYaw = yaw; pitchH += 0.60f * twK; }   // 股抜き：体と同じ向きで、足元の球を見る
    Vector3 fF = { sinf(headYaw) * cosf(pitchH), -sinf(pitchH), cosf(headYaw) * cosf(pitchH) };   // 顔の前
    Vector3 rR = { cosf(headYaw), 0.0f, -sinf(headYaw) };                                       // 顔の右
    Vector3 uU = Vector3CrossProduct(fF, rR);                                                    // 顔の上
    if (uU.y < 0.0f) uU = Vector3Negate(uU);
    // 顔の形：縦長さ・横幅・あごの張り（下半分の横幅）。顔の部品も髪も、この形に合わせて置く
    // 人の頭は横幅が縦の長さより狭い：みんな縦 1.06 倍・横 0.86 倍を基本に、選手ごとの差をかける。あごの張りは控えめに効かせる
    float kH = 1.06f * (a->faceH > 0.0f ? a->faceH : 1.0f), kW = 0.86f * (a->faceW > 0.0f ? a->faceW : 1.0f);
    float kJ = 1.0f + 0.55f * ((a->jaw > 0.0f ? a->jaw : 1.0f) - 1.0f);
    #define JAWK(upv) (1.0f + (kJ - 1.0f) * Clamp01(-(upv) / 0.105f * 1.6f))
    #define HP(fw, rt, upv) Vector3Add(head, Vector3Add(Vector3Scale(fF, (fw)), Vector3Add(Vector3Scale(rR, (rt) * kW * JAWK(upv)), Vector3Scale(uU, (upv) * kH))))
    // 髪の塊も顔の形に合わせて横を細く・縦を長く（丸い球のままだと横にはみ出してヘルメットのようになる）
    Vector3 hW0 = WV(head), fW = Vector3Subtract(WV(Vector3Add(head, fF)), hW0), rW = Vector3Subtract(WV(Vector3Add(head, rR)), hW0), uW = Vector3Subtract(WV(Vector3Add(head, uU)), hW0);
    #define HAIRBLOB(lc, r, col) LitBlob(WV(lc), fW, rW, uW, (r), (r) * kW, (r) * kH, (col))
    // だ円の帯（ヘッドバンド・サンバイザー）：頭の形に合わせて、高さ u0〜u1 に巻く
    #define HEADBAND(u0, u1, rr, col) do { \
        rlCheckRenderBatchLimit(24 * 12); rlBegin(RL_TRIANGLES); \
        for (int qi = 0; qi < 24; qi++) { \
            float q0 = 2 * PI * qi / 24, q1 = 2 * PI * (qi + 1) / 24; \
            Vector3 o0 = Vector3Add(Vector3Scale(fF, (rr) * cosf(q0)), Vector3Scale(rR, (rr) * kW * sinf(q0))); \
            Vector3 o1 = Vector3Add(Vector3Scale(fF, (rr) * cosf(q1)), Vector3Scale(rR, (rr) * kW * sinf(q1))); \
            Vector3 a0 = WV(Vector3Add(Vector3Add(head, o0), Vector3Scale(uU, (u0) * kH))), a1 = WV(Vector3Add(Vector3Add(head, o1), Vector3Scale(uU, (u0) * kH))); \
            Vector3 b0 = WV(Vector3Add(Vector3Add(head, o0), Vector3Scale(uU, (u1) * kH))), b1 = WV(Vector3Add(Vector3Add(head, o1), Vector3Scale(uU, (u1) * kH))); \
            Vector3 n0 = Vector3Normalize(Vector3Subtract(WV(Vector3Add(head, o0)), hW0)), n1 = Vector3Normalize(Vector3Subtract(WV(Vector3Add(head, o1)), hW0)); \
            LitVertex(a0, n0, col); LitVertex(b1, n1, col); LitVertex(b0, n0, col); LitVertex(a0, n0, col); LitVertex(a1, n1, col); LitVertex(b1, n1, col); \
            LitVertex(a0, n0, col); LitVertex(b0, n0, col); LitVertex(b1, n1, col); LitVertex(a0, n0, col); LitVertex(b1, n1, col); LitVertex(a1, n1, col); \
        } rlEnd(); } while (0)
    if (!partsM && !skinM) {   // パーツモデル・スキニングのモデルでは、頭・顔・髪・帽子もモデルが描く
    {   // 頭：だ円の球（顔の形）
        const int RG = 10, SL = 14;
        rlCheckRenderBatchLimit(RG * SL * 6);
        rlBegin(RL_TRIANGLES);
        for (int i = 0; i < RG; i++) for (int j = 0; j < SL; j++) {
            Vector3 P[4], N[4];
            for (int c = 0; c < 4; c++) {
                float th = PI * (i + (c >> 1)) / RG, q = 2 * PI * (j + (c & 1)) / SL;
                float nu = cosf(th), nf = sinf(th) * cosf(q), nr = sinf(th) * sinf(q);
                Vector3 lp = HP(0.105f * nf, 0.105f * nr, 0.105f * nu);
                Vector3 ln = Vector3Normalize(Vector3Add(Vector3Scale(fF, nf), Vector3Add(Vector3Scale(rR, nr / (kW * JAWK(0.105f * nu))), Vector3Scale(uU, nu / kH))));
                P[c] = WV(lp); N[c] = Vector3Normalize(Vector3Subtract(WV(Vector3Add(head, ln)), WV(head)));
            }
            if (gOutline) { OutlineTri(P[0], N[0], P[3], N[3], P[2], N[2]); OutlineTri(P[0], N[0], P[1], N[1], P[3], N[3]); continue; }
            LitVertex(P[0], N[0], skin); LitVertex(P[3], N[3], skin); LitVertex(P[2], N[2], skin);
            LitVertex(P[0], N[0], skin); LitVertex(P[1], N[1], skin); LitVertex(P[3], N[3], skin);
            LitVertex(P[0], N[0], skin); LitVertex(P[2], N[2], skin); LitVertex(P[3], N[3], skin);   // 裏も（向きで消えないように）
            LitVertex(P[0], N[0], skin); LitVertex(P[3], N[3], skin); LitVertex(P[1], N[1], skin);
        }
        rlEnd();
    }
    {   // ---- 髪型 ----
        Color hd = { (unsigned char)(hair.r * 0.85f), (unsigned char)(hair.g * 0.85f), (unsigned char)(hair.b * 0.85f), 255 };   // 影になる房
        switch (a->hairStyle) {
            case HS_SWEPT:        // 横に流した髪（フェデラー、ズベレフ）：ボリュームがあり、前髪が片側へ流れ、耳の上とえり足を覆う
                HAIRBLOB(HP(-0.020f, 0.0f, 0.030f), 0.110f, hair);
                HAIRBLOB(HP(0.050f, 0.030f, 0.072f), 0.064f, hair);
                HAIRBLOB(HP(0.040f, -0.045f, 0.078f), 0.050f, hd);
                for (int sd = -1; sd <= 1; sd += 2) HAIRBLOB(HP(-0.010f, sd * 0.086f, 0.030f), 0.050f, hair);
                HAIRBLOB(HP(-0.075f, 0.0f, -0.030f), 0.075f, hair);
                break;
            case HS_CURLY:        // もじゃもじゃの巻き毛（シナー）：頭より大きく、房が盛り上がる
            case HS_CURLY_SHORT:  // 短い巻き毛（アルカラス、マレー）：前が高い
            {
                bool big = a->hairStyle == HS_CURLY;
                HAIRBLOB(HP(-0.020f, 0.0f, 0.030f), big ? 0.112f : 0.106f, hair);
                for (int i = 0; i < (big ? 14 : 9); i++) {
                    float t = i * 2.39996f, rr = sqrtf((i + 0.5f) / (big ? 14.0f : 9.0f));   // 頭のてっぺんに散らす
                    float fx = 0.065f * rr * cosf(t) + (big ? 0.0f : 0.02f), sx = 0.072f * rr * sinf(t);
                    float up = (big ? 0.098f : 0.088f) - 0.03f * rr * rr + (!big && fx > 0.03f ? 0.012f : 0.0f);
                    HAIRBLOB(HP(fx - 0.01f, sx, up), big ? 0.046f : 0.036f, (i % 3 == 0) ? hd : hair);
                }
                if (big) for (int sd = -1; sd <= 1; sd += 2) HAIRBLOB(HP(-0.005f, sd * 0.088f, 0.035f), 0.052f, hair);   // 耳の上の房
            } break;
            case HS_NADAL:        // バンダナの上と、後ろ・横にはみ出す髪
                HAIRBLOB(HP(-0.015f, 0.0f, 0.035f), 0.106f, hair);
                HAIRBLOB(HP(-0.085f, 0.0f, -0.035f), 0.080f, hair);
                for (int sd = -1; sd <= 1; sd += 2) HAIRBLOB(HP(-0.030f, sd * 0.088f, -0.010f), 0.055f, hair);
                break;
            case HS_FADE:         // 横を刈り上げ（肌が透ける暗い色）、上だけ長い（キルギオス）
            {
                Color fade = { (unsigned char)((hair.r + skin.r) / 2), (unsigned char)((hair.g + skin.g) / 2), (unsigned char)((hair.b + skin.b) / 2), 255 };
                HAIRBLOB(HP(-0.034f, 0.0f, 0.020f), 0.1000f, fade);   // 顔にかからないよう後ろ寄り
                HAIRBLOB(HP(0.005f, 0.0f, 0.072f), 0.080f, hair);
                HAIRBLOB(HP(0.055f, 0.0f, 0.078f), 0.055f, hair);
            } break;
            case HS_SPIKY:        // 短く立てた髪（錦織）
                HAIRBLOB(HP(-0.020f, 0.0f, 0.028f), 0.106f, hair);
                for (int i = 0; i < 9; i++) {
                    float t = i * 2.39996f, rr = sqrtf((i + 0.5f) / 9.0f);
                    Vector3 b = HP(0.055f * rr * cosf(t) + 0.01f, 0.065f * rr * sinf(t), 0.100f - 0.035f * rr * rr);
                    Vector3 tip = Vector3Add(b, Vector3Scale(Vector3Normalize(Vector3Subtract(b, head)), 0.040f));
                    DrawCylinderEx(WV(b), WV(tip), 0.020f, 0.002f, 5, hair);
                }
                break;
            case HS_BUN:          // まとめ髪（ウィリアムズ、ガウフ）：頭の上の後ろにお団子
                HAIRBLOB(HP(-0.020f, 0.0f, 0.028f), 0.107f, hair);
                HAIRBLOB(HP(-0.060f, 0.0f, 0.110f), 0.062f, hair);
                HAIRBLOB(HP(-0.045f, 0.030f, 0.118f), 0.040f, hd);
                break;
            case HS_PONY:         // ポニーテール（下で描く）：頭は後ろにまとめる。キャップのときは帽子からはみ出す後ろ髪だけ
                if (a->hat == 1) HAIRBLOB(HP(-0.045f, 0.0f, 0.010f), 0.088f, hair);
                else HAIRBLOB(HP(-0.022f, 0.0f, 0.025f), 0.106f, hair);
                break;
            default:              // 短髪：前髪が少しある
                HAIRBLOB(HP(-0.022f, 0.0f, 0.027f), 0.106f, hair);
                HAIRBLOB(HP(0.045f, 0.0f, 0.070f), 0.055f, hair);
                break;
        }
    }
    if (a->headband.a && a->hat != 1) {   // ヘッドバンド（フェデラー）・バンダナ（ナダル。後ろに結び目の端が垂れる）
        HEADBAND(0.050f, 0.084f, 0.108f, a->headband);   // 眉の上のおでこ
        if (a->hairStyle == HS_NADAL) {
            float fl = 0.03f * sinf(ph) * move;
            DrawCylinderEx(WV(HP(-0.110f, 0.0f, 0.045f)), WV(Vector3Add(HP(-0.17f, 0.015f, -0.03f), (Vector3){ fl, 0, 0 })), 0.018f, 0.010f, 5, a->headband);
            DrawCylinderEx(WV(HP(-0.110f, 0.0f, 0.045f)), WV(Vector3Add(HP(-0.16f, -0.020f, -0.05f), (Vector3){ fl, 0, 0 })), 0.016f, 0.008f, 5, a->headband);
        }
    }
    if (a->hat) {
        // つば：おでこから前へ出る半月形。先が少し下がる。頭の形（横幅）に沿う
        #define BRIM(ub, rin, ext, col) do { \
            Color bcol = (col), under = { (unsigned char)(bcol.r * 0.80f), (unsigned char)(bcol.g * 0.80f), (unsigned char)(bcol.b * 0.80f), 255 }; \
            rlCheckRenderBatchLimit(16 * 12); rlBegin(RL_TRIANGLES); \
            for (int bi = 0; bi < 16; bi++) { \
                float q0 = -1.10f + 2.2f * bi / 16, q1 = -1.10f + 2.2f * (bi + 1) / 16; \
                Vector3 i0 = Vector3Add(Vector3Scale(fF, (rin) * cosf(q0)), Vector3Scale(rR, (rin) * kW * sinf(q0))); \
                Vector3 i1 = Vector3Add(Vector3Scale(fF, (rin) * cosf(q1)), Vector3Scale(rR, (rin) * kW * sinf(q1))); \
                float e0 = (ext) * powf(cosf(q0), 1.4f), e1 = (ext) * powf(cosf(q1), 1.4f); \
                Vector3 o0 = Vector3Add(i0, Vector3Add(Vector3Scale(Vector3Normalize(i0), e0), Vector3Scale(uU, -0.30f * e0))); \
                Vector3 o1 = Vector3Add(i1, Vector3Add(Vector3Scale(Vector3Normalize(i1), e1), Vector3Scale(uU, -0.30f * e1))); \
                Vector3 bU = Vector3Scale(uU, (ub) * kH); \
                Vector3 I0 = WV(Vector3Add(Vector3Add(head, i0), bU)), I1 = WV(Vector3Add(Vector3Add(head, i1), bU)); \
                Vector3 O0 = WV(Vector3Add(Vector3Add(head, o0), bU)), O1 = WV(Vector3Add(Vector3Add(head, o1), bU)); \
                Vector3 up = uW, dn = Vector3Negate(uW); \
                LitVertex(I0, up, bcol); LitVertex(O1, up, bcol); LitVertex(O0, up, bcol); LitVertex(I0, up, bcol); LitVertex(I1, up, bcol); LitVertex(O1, up, bcol); \
                LitVertex(I0, dn, under); LitVertex(O0, dn, under); LitVertex(O1, dn, under); LitVertex(I0, dn, under); LitVertex(O1, dn, under); LitVertex(I1, dn, under); \
            } rlEnd(); } while (0)
        if (a->hat == 1) {     // キャップ（シフィオンテク）：頭の上半分だけを覆う丸い山（おでこの高さで切れる）＋つば
            const int RG = 6, SL = 16;
            float rf = 0.100f, rr = 0.100f * kW, ru = 0.072f * kH;   // 山は低め（ヘルメットに見えないように）
            Vector3 cb = HP(-0.008f, 0.0f, 0.058f);   // 山のふち（眉のすぐ上）
            rlCheckRenderBatchLimit(RG * SL * 12);
            rlBegin(RL_TRIANGLES);
            for (int i = 0; i < RG; i++) for (int j = 0; j < SL; j++) {
                Vector3 Pp[4], Nn[4];
                for (int c = 0; c < 4; c++) {
                    float th = 0.5f * PI * (i + (c >> 1)) / RG, q = 2 * PI * (j + (c & 1)) / SL;   // 上半分だけ
                    float nu = cosf(th), nf = sinf(th) * cosf(q), nr = sinf(th) * sinf(q);
                    Vector3 lp = Vector3Add(cb, Vector3Add(Vector3Scale(fF, rf * nf), Vector3Add(Vector3Scale(rR, rr * nr), Vector3Scale(uU, ru * nu))));
                    Pp[c] = WV(lp);
                    Nn[c] = Vector3Normalize(Vector3Add(Vector3Scale(fW, nf / rf), Vector3Add(Vector3Scale(rW, nr / rr), Vector3Scale(uW, nu / ru))));
                }
                LitVertex(Pp[0], Nn[0], a->hatCol); LitVertex(Pp[3], Nn[3], a->hatCol); LitVertex(Pp[2], Nn[2], a->hatCol);
                LitVertex(Pp[0], Nn[0], a->hatCol); LitVertex(Pp[1], Nn[1], a->hatCol); LitVertex(Pp[3], Nn[3], a->hatCol);
                LitVertex(Pp[0], Nn[0], a->hatCol); LitVertex(Pp[2], Nn[2], a->hatCol); LitVertex(Pp[3], Nn[3], a->hatCol);
                LitVertex(Pp[0], Nn[0], a->hatCol); LitVertex(Pp[3], Nn[3], a->hatCol); LitVertex(Pp[1], Nn[1], a->hatCol);
            }
            rlEnd();
            BRIM(0.058f, 0.094f, 0.068f, a->hatCol);
        } else {               // サンバイザー（シャラポワ）：おでこのバンド＋つば（頭の上は開いている）
            HEADBAND(0.056f, 0.080f, 0.094f, a->hatCol);
            BRIM(0.058f, 0.094f, 0.056f, a->hatCol);
        }
        #undef BRIM
    }
    if (!gOutline) {   // ---- 顔の部品は輪郭線の回では描かない ----
    {   // ---- 顔：耳・目・眉・鼻・口。しぐさで表情が変わる（吠える＝口を大きく開ける、怒る＝眉を寄せる、喜ぶ＝笑う） ----
        Color white = { 245, 245, 240, 255 };
        Color lip = { (unsigned char)(skin.r * 0.62f), (unsigned char)(skin.g * 0.38f), (unsigned char)(skin.b * 0.38f), 255 };
        Color nose = { (unsigned char)(skin.r * 0.93f), (unsigned char)(skin.g * 0.88f), (unsigned char)(skin.b * 0.86f), 255 };
        Color brow = { (unsigned char)(hair.r * 0.8f), (unsigned char)(hair.g * 0.8f), (unsigned char)(hair.b * 0.8f), 255 };
        int ck = celeb ? a->celebKind : CELEB_NONE;
        // 口の開き（0〜1）と笑い（0〜1）、眉の怒り（0〜1）
        float open = 0.0f, smile = 0.0f, angry = 0.0f;
        switch (ck) {
            case CELEB_ROAR: case CELEB_COMEON: open = 1.0f; angry = 0.4f; break;
            case CELEB_VAMOS: case CELEB_JUMP_FIST: open = 0.8f; angry = 0.3f; break;
            case CELEB_FIST: open = 0.5f + 0.4f * sinf(co.e * 9.0f); angry = 0.3f; break;
            case CELEB_RANT: open = 0.35f + 0.35f * fabsf(sinf(co.e * 11.0f)); angry = 1.0f; break;
            case CELEB_THROW: case CELEB_SWAT: open = 0.55f; angry = 1.0f; break;
            case CELEB_HANDS_HEAD: open = 0.4f; angry = 0.6f; break;
            case CELEB_ARMS_UP: case CELEB_RACKET_UP: case CELEB_KNEES: case CELEB_TROPHY: open = 0.5f; smile = 1.0f; break;
            case CELEB_HEART: case CELEB_EAR: case CELEB_RACKET_POINT: smile = 1.0f; break;
            case CELEB_SHRUG: smile = 0.2f; break;
            default: break;
        }
        if (celeb) { open *= co.k; smile *= co.k; angry *= co.k; }
        if (a->smashT > 0.0f) { open = 0.6f; angry = 1.0f; }
        if (swinging && a->swingT < 0.18f) open = fmaxf(open, 0.5f * (1.0f - a->swingT / 0.18f));   // 打つときの声
        for (int sd = -1; sd <= 1; sd += 2) {
            DrawSphere(WV(HP(-0.005f, sd * 0.102f, 0.000f)), 0.022f, skin);                         // 耳
            Vector3 eye = HP(0.088f, sd * 0.036f, 0.018f);
            {   // 目：顔に貼りつけた横長のアーモンド形。黒目は上下いっぱい（白目は左右だけ見える）、上にまぶたの線。ときどき瞬きする
                Vector3 edir = Vector3Normalize(Vector3Subtract(eye, head));
                Vector3 exL = Vector3Normalize(Vector3Subtract(rR, Vector3Scale(edir, Vector3DotProduct(rR, edir))));
                Vector3 eyL = Vector3CrossProduct(exL, edir);
                if (Vector3DotProduct(eyL, uU) < 0.0f) eyL = Vector3Negate(eyL);
                // 瞬き：選手ごとにずらして、4 秒ほどに 1 回、0.12 秒だけ閉じる
                float tb = (float)GetTime() + 0.37f * skin.r + 0.11f * hair.g;
                float open2 = fmodf(tb, 4.1f) < 0.12f ? 0.12f : 1.0f;
                if (ck == CELEB_RANT || a->smashT > 0.0f) open2 *= 0.75f;   // 怒ると目を細める
                if (smile > 0.5f) open2 *= 0.70f;                            // 笑うと目が細くなる
                float ea = 0.0128f, eb = 0.0080f * open2;
                Vector3 eyeL = Vector3Subtract(eye, head);   // 顔の形に合わせて、頭の表面のすぐ上に置く
                Vector3 c0 = Vector3Add(head, Vector3Scale(Vector3Normalize(eyeL), Vector3Length(eyeL) + 0.0072f));
                Vector3 nW = Vector3Subtract(WV(Vector3Add(head, edir)), WV(head));
                #define TW(v) Vector3Subtract(WV(Vector3Add(head, (v))), WV(head))   // 向きを世界へ
                Vector3 exW = TW(exL), eyW = TW(eyL);
                LitEllipseDisc(WV(c0), nW, exW, eyW, ea, eb, 14, white);
                Vector3 c1 = Vector3Add(c0, Vector3Scale(edir, 0.0008f));
                Color iris = a->eyeCol.a ? a->eyeCol : (Color){ 95, 62, 38, 255 };
                Vector3 ci = Vector3Add(c1, Vector3Scale(eyL, eb * 0.06f));
                LitEllipseDisc(WV(ci), nW, exW, eyW, 0.0062f, fminf(0.0062f, eb * 0.92f), 14, iris);   // 虹彩（目の色）
                Vector3 cp = Vector3Add(ci, Vector3Scale(edir, 0.0005f));
                LitEllipseDisc(WV(cp), nW, exW, eyW, 0.0029f, fminf(0.0029f, eb * 0.5f), 10, (Color){ 15, 12, 12, 255 });   // 瞳
                if (open2 > 0.5f) {   // 光の点（目が生きて見える）
                    Vector3 ch = Vector3Add(Vector3Add(cp, Vector3Scale(edir, 0.0004f)), Vector3Add(Vector3Scale(exL, 0.0018f), Vector3Scale(eyL, 0.0020f)));
                    LitEllipseDisc(WV(ch), nW, exW, eyW, 0.0012f, 0.0012f, 6, (Color){ 255, 255, 255, 255 });
                }
                Vector3 c2 = Vector3Add(Vector3Add(c0, Vector3Scale(edir, 0.0016f)), Vector3Scale(eyL, eb * 0.97f));
                LitEllipseDisc(WV(c2), nW, exW, eyW, ea * 1.0f, 0.0010f, 12, (Color){ 45, 32, 28, 255 });   // 上のまぶたの線（細く）
                #undef TW
            }
            float inY = 0.040f - 0.012f * angry + 0.006f * smile, outY = 0.046f + 0.006f * angry;  // 眉：怒ると内側が下がる
            DrawCylinderEx(WV(HP(0.096f, sd * 0.014f, inY)), WV(HP(0.090f, sd * 0.056f, outY)), 0.0060f, 0.0050f, 5, brow);
        }
        {   // 鼻：選手ごとの長さ（高い鼻は前へ長く出る）
            float nk = a->noseK > 0.0f ? a->noseK : 1.0f;
            DrawCylinderEx(WV(HP(0.098f, 0.0f, 0.012f)), WV(HP(0.098f + 0.024f * nk, 0.0f, 0.010f - 0.030f * nk)), 0.010f, 0.012f + 0.003f * nk, 6, nose);
        }
        if (a->beard > 0.0f) {   // ひげ：あごの線に沿って（無精ひげは肌に近い色、濃いほど髪の色）
            float bk = Clamp01(a->beard);
            Color bc = { (unsigned char)((skin.r + (hair.r - skin.r) * bk) * 0.92f), (unsigned char)((skin.g + (hair.g - skin.g) * bk) * 0.92f), (unsigned char)((skin.b + (hair.b - skin.b) * bk) * 0.92f), 255 };
            // 頭の表面にぴったり沿う薄い膜（下あご・ほお・あご先）。粒にしない。口のまわりは空ける
            const float R = 0.1062f;
            #define BP(v, p) WV(HP(R * cosf(v) * cosf(p), R * cosf(v) * sinf(p), R * sinf(v)))
            Vector3 hW = WV(head);
            #define BN(q) Vector3Normalize(Vector3Subtract((q), hW))
            rlCheckRenderBatchLimit(5 * 18 * 12);   // 描く前に、まとめて描く入れ物に空きを作る（途中であふれると三角がずれる）
            rlBegin(RL_TRIANGLES);
            for (int iv = 0; iv < 5; iv++) for (int ip = -9; ip < 9; ip++) {
                float v0 = -0.40f - 0.16f * iv, v1 = v0 - 0.16f;
                float p0 = ip * 0.16f, p1 = p0 + 0.16f;
                if (iv == 0 && p1 > -0.48f && p0 < 0.48f) continue;   // 口
                if (iv == 0 && (p0 < -1.30f || p1 > 1.30f)) continue;   // もみあげの上は細く
                Vector3 a0 = BP(v0, p0), a1 = BP(v0, p1), b0 = BP(v1, p0), b1 = BP(v1, p1);
                // 頭と同じ陰影をつけて、両面に描く（向きで消えないように）
                LitVertex(a0, BN(a0), bc); LitVertex(b0, BN(b0), bc); LitVertex(a1, BN(a1), bc);
                LitVertex(a1, BN(a1), bc); LitVertex(b0, BN(b0), bc); LitVertex(b1, BN(b1), bc);
                LitVertex(a0, BN(a0), bc); LitVertex(a1, BN(a1), bc); LitVertex(b0, BN(b0), bc);
                LitVertex(a1, BN(a1), bc); LitVertex(b1, BN(b1), bc); LitVertex(b0, BN(b0), bc);
            }
            rlEnd();
            #undef BN
            #undef BP
            if (bk > 0.5f) for (int sd = -1; sd <= 1; sd += 2)   // 口ひげ
                DrawCylinderEx(WV(HP(0.100f, sd * 0.004f, -0.030f)), WV(HP(0.094f, sd * 0.026f, -0.036f)), 0.006f, 0.005f, 5, bc);
        }
        Vector3 mc = HP(0.094f, 0.0f, -0.046f);
        if (open > 0.15f) {   // 開いた口：縦に長い暗い楕円（球を 2 つ重ねる）
            float h = 0.006f + 0.016f * open;
            DrawCylinderEx(WV(HP(0.094f, 0.0f, -0.046f + h)), WV(HP(0.094f, 0.0f, -0.046f - h)), 0.013f + 0.004f * smile, 0.011f, 8, (Color){ 70, 20, 25, 255 });
        } else {              // 閉じた口：横線。笑うと両端が上がる
            float lift = 0.010f * smile;
            DrawCylinderEx(WV(mc), WV(HP(0.090f, 0.024f, -0.046f + lift)), 0.0045f, 0.0040f, 5, lip);
            DrawCylinderEx(WV(mc), WV(HP(0.090f, -0.024f, -0.046f + lift)), 0.0045f, 0.0040f, 5, lip);
        }
    }
    }
    if (a->hairStyle == HS_PONY) {
        // ポニーテール：頭の後ろから下へ。走ると左右に揺れ、振るとなびく
        float sway = 0.07f * sinf(ph) * move + (swinging ? 0.06f * sinf(a->swingT * 20.0f) : 0.0f);
        Vector3 pb = HP(-0.10f, 0.0f, 0.05f);
        Vector3 pt = Vector3Add(HP(-0.17f - 0.05f * move, 0.0f, -0.20f), (Vector3){ sway, 0.0f, 0.0f });
        DrawSphere(WV(pb), 0.04f, hair);
        DrawCylinderEx(WV(pb), WV(pt), 0.04f, 0.015f, 8, hair);
    }
    }   // !partsM
    #undef HP
    #undef HAIRBLOB
    #undef HEADBAND

    // ---- ラケットと腕 ----
    // 右利き：ラケットはいつも右手。両手バックは左手を添える。片手バック・スライスは左手を離す
    bool twoHands = (stroke == 1) && !a->slice && !a->oneHanded;
    if (!hasHand) {
        // サーブ・スマッシュ：肩から伸ばした腕の先にラケット
        Vector3 dd = Vector3Normalize(Vector3Subtract(rl, rShoulder));
        hand = Vector3Subtract(rl, Vector3Scale(dd, 0.55f));
        if (swinging) {
            SwingAnim pa = *a; pa.swingT = fmaxf(a->swingT - 0.01f, 0.0f);
            int sk2; Vector3 tg2;
            Vector3 rp = RacketLocal(&pa, &sk2, &tg2);
            Vector3 v = Vector3Subtract(rl, rp);
            if (Vector3Length(v) > 1e-4f) {
                float lag = a->swingT < SWING_LEAD ? 0.18f * (1.0f - a->swingT / SWING_LEAD) : -0.08f * Clamp01((a->swingT - SWING_LEAD) / 0.08f);
                hand = Vector3Add(hand, Vector3Scale(Vector3Normalize(v), lag));
            }
        }
        rdir = Vector3Normalize(Vector3Subtract(rl, hand));
    }
    // 走るとき：ラケットを立てて持ち、腕を振る（右腕は左足と一緒に前へ）。サイドステップでは体の前で構えたまま
    if (freeBody && a->windup <= 0.0f && hasHand) {
        float runA = Smooth01((move - 0.25f) / 0.30f) * (1.0f - shuffle);
        if (runA > 0.0f) {
            Vector3 hr = { 0.26f, hipY + 0.38f + 0.05f * cosf(ph), 0.10f - 0.24f * sinf(ph) * move };
            hand = Vector3Lerp(hand, hr, runA);
            rdir = Vector3Normalize(Vector3Lerp(rdir, (Vector3){ 0.15f, 0.75f, 0.60f }, runA));
            Vector3 nf = Vector3CrossProduct(rdir, (Vector3){ 0, 1, 0 });
            if (Vector3Length(nf) > 1e-3f) nrm = Vector3Normalize(nf);
        }
    }
    // 伸びて取る：肩から球へ、腕とラケットをまっすぐ伸ばす（面の中心が球の所に来る）。面はネットの方へ向けて合わせるだけ
    float stArm = (stOn && hasHand && stroke != 2) ? stW : 0.0f;
    if (stArm > 0.0f) {
        Vector3 bl = { stBall.x - stRoot.x, stBall.y - stHop / sc, stBall.z - stRoot.z };   // 球（今の体から見て）
        Vector3 u = Vector3Subtract(bl, rShoulder);
        float D = Vector3Length(u);
        if (D > 1e-3f) {
            u = Vector3Scale(u, 1.0f / D);
            Vector3 hs = Vector3Add(rShoulder, Vector3Scale(u, Clamp(D - RACKET_REACH, 0.25f, 0.61f)));
            hand = Vector3Lerp(hand, hs, stArm);
            Vector3 dmix = Vector3Lerp(rdir, u, stArm);
            if (Vector3Length(dmix) > 1e-3f) rdir = Vector3Normalize(dmix);
            Vector3 nmix = Vector3Lerp(nrm, (Vector3){ 0.0f, 0.30f, 1.0f }, stArm);
            Vector3 nf = Vector3Subtract(nmix, Vector3Scale(rdir, Vector3DotProduct(nmix, rdir)));
            if (Vector3Length(nf) > 1e-3f) nrm = Vector3Normalize(nf);
        }
        if (stArm > 0.4f) twoHands = false;   // 両手バックでも、伸びきるときは片手で届かせる（左手はバランス）
    }
    Vector3 neck = Vector3Add(hand, Vector3Scale(rdir, 0.28f));       // ラケットの首（のど）
    Vector3 shoulder = rShoulder, other = lShoulder;
    Vector3 otherHand;
    bool idle = !swinging && a->windup <= 0.0f;
    float su = swinging ? a->swingT : 0.0f;
    if (a->smashT > 0.0f)            otherHand = (Vector3){ -0.32f, hipY + 0.32f, 0.12f };            // 叩きつけ：片手で
    else if (stg > 0.25f && !swinging && a->windup <= 0.0f) otherHand = Vector3Lerp(neck, (Vector3){ -0.58f, hipY + 0.42f, -0.05f }, Clamp01(stg * 1.5f));   // よろめき：左手を広げてバランスを取る
    else if (celeb) { otherHand = co.lh; otherHand.y -= co.hipDrop + 0.42f * co.kneel; }
    else if (tweenerSw) otherHand = (Vector3){ lShoulder.x + 0.20f, lShoulder.y - 0.45f, lShoulder.z - 0.12f };   // 股抜き：左手は横に下ろしてバランスを取る
    else if (swinging && volleyPose) {
        // ボレー：構えでは左手でラケットを支え、当てるときに離してバランスを取る（フォアは前へ、バックは後ろへ）
        float r = Smooth01((a->swingT - 0.02f) / 0.06f);
        Vector3 bal = stroke == 1 ? (Vector3){ -0.45f, hipY + 0.42f, -0.22f } : (Vector3){ -0.38f, hipY + 0.46f, 0.32f };
        otherHand = Vector3Lerp(neck, bal, r);
    }
    else if (!swinging && a->windup > 0.0f && a->atNet) otherHand = neck;                           // ボレーの構え：両手で
    else if (twoHands)               otherHand = Vector3Add(hand, Vector3Scale(rdir, 0.10f));          // グリップの少し上
    else if (stroke == 1 && !swinging && a->windup > 0.0f && !a->atNet) otherHand = neck;          // 片手バックの構え：左手で首を支える
    else if (stroke == 1 && swinging && !volleyPose) {
        // 片手バック・スライス：振り出しで左手を離し、後ろへ伸ばしてバランスを取る（両腕を広げる）
        float r = Clamp01((su - 0.03f) / 0.12f);
        Vector3 back = { -0.55f, hipY + 0.38f + 0.06f * a->grace, -0.42f };
        otherHand = Vector3Lerp(su < 0.03f ? neck : Vector3Add(hand, Vector3Scale(rdir, 0.28f)), back, EaseOut(r));
    }
    else if (idle && (move < 0.3f || shuffle > 0.5f)) otherHand = neck;                          // 構え・サイドステップ：左手をラケットの首に                                                  // 構え：左手をラケットの首に
    else if (stroke == 2 && !swinging) {
        // サーブ：ボールを持った左手をラケットののどに添え → トスで腕を伸ばしたまま真上へ上げ、ボールを指したまま待つ
        Vector3 hold = a->serveStance && a->windup <= 0.0f ? neck : (Vector3){ -0.02f, hipY + 0.20f, 0.45f };
        float up = Smooth01((a->windup - 0.30f) / 0.40f);
        otherHand = Vector3Lerp(hold, (Vector3){ -0.10f, hipY + 1.17f, 0.28f }, up);
        if (a->smash) otherHand = Vector3Lerp(neck, (Vector3){ -0.12f, hipY + 1.12f, 0.42f }, Smooth01(a->windup / 0.4f));   // スマッシュ：左手で球を指す
    }
    else if (stroke == 2 && swinging) {
        // 打つときは左手を胸に引きつける
        float r = Smooth01(a->swingT / 0.10f);
        otherHand = Vector3Lerp((Vector3){ -0.10f, hipY + 1.17f, 0.28f }, (Vector3){ -0.22f, hipY + 0.40f, 0.18f }, r);
    }
    else if (!swinging && a->windup > 0.0f) otherHand = (Vector3){ 0.32f * sgnK, hipY + 0.45f, 0.50f }; // 構え：左手を伸ばして球を指す
    else if (swinging) {
        // フォア：伸ばしていた左手を、振るのに合わせて胸に引きつける（体の回転を止める）
        float r = EaseOut(Clamp01(su / 0.14f));
        otherHand = Vector3Lerp((Vector3){ 0.30f, hipY + 0.45f, 0.48f }, (Vector3){ -0.22f, hipY + 0.40f, 0.18f }, r);
    }
    else otherHand = (Vector3){ lShoulder.x + 0.04f, hipY + 0.32f + 0.05f * cosf(ph), lShoulder.z + 0.10f + sinf(ph) * 0.26f * move };   // 走り：肘を曲げて、右足と一緒に前へ振る

    // スイングの軌跡（振った直後だけ）
    if (a->swingT >= 0.0f && a->swingT < SWING_TIME * 0.8f) {
        SwingAnim tmp = *a;
        Vector3 prev = { 0 };
        for (int i = 0; i <= 14; i++) {
            float t = -0.12f + (a->swingT + 0.12f) * (float)i / 14.0f;   // 少し前から今まで
            Vector3 p, tg; int sk;
            if (t < 0.0f) {
                tmp.swingT = -1.0f; tmp.windup = 1.0f + t / 0.12f;
                tmp.windStroke = a->lastContact.overhead ? 2 : (a->lastContact.forehand ? 0 : 1);
            } else {
                tmp.swingT = t; tmp.windup = 0.0f;
            }
            p = RacketLocal(&tmp, &sk, &tg);
            if (i > 0) DrawLine3D(WV(prev), WV(p), Fade(RAYWHITE, 0.25f + 0.05f * i));
            prev = p;
        }
    }

    // 腕：肩・肘・手首。半袖。肘は下外側に曲がる
    for (int arm = 0; arm < 2; arm++) {
        Vector3 s0 = arm == 0 ? shoulder : other, hd = arm == 0 ? hand : otherHand;
        // 肘の向き：体（肩の向き）の下後方、少し外へ。どの動きでも同じ（逆関節・横向きの曲がりが出ないように）
        Vector3 shR = { cy, 0.0f, -sy }, shF = { sy, 0.0f, cy };   // 肩の右・前
        float out = arm == 0 ? 1.0f : -1.0f;
        Vector3 pole = Vector3Add(Vector3Add(Vector3Scale(shR, 0.30f * out), (Vector3){ 0.0f, -1.0f, 0.0f }), Vector3Scale(shF, -0.80f));
        Vector3 alt = Vector3Add(Vector3Scale(shR, out), Vector3Scale(shF, -0.5f));
        sArmMaxK = arm == 0 ? ARM_MAX_STRETCH : 1.0f;
        Vector3 el = ElbowIK(s0, &hd, 0.31f, 0.30f, pole, alt);
        if (arm == 0) hand = hd; else otherHand = hd;   // 曲がりの上限で手を離した分（ラケットも手について行く）
        Vector3 sleeve = Vector3Lerp(s0, el, 0.45f);
        if (useM) {   // モデル：腕の関節。手の先は、前腕の向きとラケットの向きの間（打つ方の手）
            Vector3 fa = Vector3Normalize(Vector3Subtract(hd, el));
            Vector3 hsum = Vector3Add(fa, Vector3Normalize(rdir));
            Vector3 hdir = arm == 0 && Vector3Length(hsum) > 0.6f ? Vector3Normalize(hsum) : fa;   // 手首：ラケットが前腕と逆を向くほど折れるときは、前腕の向きのまま（手首が裏返って見えていた）
            if (arm == 0 && Vector3Length(hsum) <= 0.6f) gPoseStats.wristFold++;
            bp.j[arm == 0 ? BJ_SH_R : BJ_SH_L] = s0; bp.j[arm == 0 ? BJ_EL_R : BJ_EL_L] = el; bp.j[arm == 0 ? BJ_HD_R : BJ_HD_L] = hd;
            bp.j[arm == 0 ? BJ_TIP_R : BJ_TIP_L] = Vector3Add(hd, Vector3Scale(hdir, 0.09f));
            bp.ref[arm == 0 ? BREF_ARM_R : BREF_ARM_L] = Vector3Negate(Vector3Normalize(pole));   // 腕の骨のねじれ：肘が曲がる側（前腕が来る側）
        } else {
        Limb(WV(s0), WV(el), 0.050f * bAr, 0.043f * bAr, skin);                   // 上腕（ナダルは太い）
        Limb(WV(el), WV(hd), 0.042f * bAr, 0.034f * bAr, skin);
        DrawCylinderEx(WV(s0), WV(sleeve), 0.072f * fmaxf(bAr, 1.0f), 0.066f * fmaxf(bAr, 1.0f), 8, shirt);   // 袖
        DrawSphere(WV(hd), 0.042f, skin);
        }
        if (a->headband.a && arm == 0)   // ヘッドバンドの選手はリストバンドも
            DrawCylinderEx(WV(Vector3Lerp(el, hd, 0.78f)), WV(Vector3Lerp(el, hd, 0.92f)), 0.046f, 0.044f, 8, a->headband);
    }
    if (useM) {   // 体のモデルを描く（関節はここまでに集めた）
        bp.j[BJ_PELVIS] = pelvis; bp.j[BJ_WAIST] = waist; bp.j[BJ_CHEST] = chest; bp.j[BJ_NECK] = neckB;
        bp.j[BJ_HEAD] = head; bp.j[BJ_HEADTOP] = Vector3Add(head, Vector3Scale(uU, 0.12f));
        if (partsM || skinM) {   // パーツモデル・スキニング：首を短く（首の付け根から頭の中心までの 3 割で頭のパーツ）。頭の向きは顔の上
            bp.j[BJ_HEADBASE] = Vector3Lerp(neckB, head, skinM ? SKIN_NECK_K : 0.30f);   // スキニング：実測から決めた位置（あご〜肩線＝頭の高さの 0.4 倍）
            bp.j[BJ_HEADTOP] = Vector3Add(bp.j[BJ_HEADBASE], Vector3Scale(uU, 0.30f));
        }
        Vector3 hipR = { hcy, 0.0f, -hsy };
        int ri = Vector3DotProduct(Vector3Subtract(hips[0], hips[1]), hipR) >= 0.0f ? 0 : 1, li = 1 - ri;   // どちらが右脚か（滑り込みは逆のことがある）
        bp.j[BJ_HIP_R] = hips[ri]; bp.j[BJ_KN_R] = knees[ri]; bp.j[BJ_AN_R] = feet[ri]; bp.j[BJ_TOE_R] = toePs[ri];
        bp.j[BJ_HIP_L] = hips[li]; bp.j[BJ_KN_L] = knees[li]; bp.j[BJ_AN_L] = feet[li]; bp.j[BJ_TOE_L] = toePs[li];
        bp.side[0] = hipR; bp.side[1] = (Vector3){ cy, 0.0f, -sy }; bp.side[2] = rR;
        bp.side[3] = (Vector3){ cosf(toes[ri]), 0.0f, -sinf(toes[ri]) }; bp.side[4] = (Vector3){ cosf(toes[li]), 0.0f, -sinf(toes[li]) };
        bp.fwd = (Vector3){ hsy, 0.0f, hcy };
        bp.j[BJ_SPINE] = Vector3Lerp(waist, chest, 0.5f);
        bp.j[BJ_CLAV] = Vector3Lerp(chest, neckB, 0.75f);
        for (int s2 = 0; s2 < 2; s2++) {   // 足の付け根（つま先の曲がる所）と、つま先の先
            int an = s2 == 0 ? BJ_AN_R : BJ_AN_L, to = s2 == 0 ? BJ_TOE_R : BJ_TOE_L;
            Vector3 d = Vector3Subtract(bp.j[to], bp.j[an]);
            bp.j[s2 == 0 ? BJ_BALL_R : BJ_BALL_L] = Vector3Add(bp.j[an], Vector3Scale(d, 0.60f));
            bp.j[s2 == 0 ? BJ_TOETIP_R : BJ_TOETIP_L] = Vector3Add(bp.j[an], Vector3Scale(d, 1.25f));
        }
        {
            Vector3 hf = { hsy, 0.0f, hcy }, cf = { sy, 0.0f, cy };   // 腰の前・肩（胸）の前
            bp.ref[BREF_HIPF] = hf; bp.ref[BREF_CHESTF] = cf;
            bp.ref[BREF_SP1] = Vector3Normalize(Vector3Lerp(hf, cf, 0.33f)); bp.ref[BREF_SP2] = Vector3Normalize(Vector3Lerp(hf, cf, 0.66f));
            bp.ref[BREF_FACEF] = fF; bp.ref[BREF_UP] = (Vector3){ 0, 1, 0 }; bp.ref[BREF_BACK] = Vector3Negate(hf);
        }
        bp.col[BR_SKIN] = skin; bp.col[BR_SHIRT] = shirt; bp.col[BR_SHORTS] = shorts; bp.col[BR_SOCKS] = sock;
        bp.col[BR_SHOES] = shoe; bp.col[BR_SOLE] = sole; bp.col[BR_HAIR] = hair;
        {   // シャツの差し色：明るいシャツは濃く、暗いシャツは明るく。リストバンドはヘッドバンドの色（なければ差し色）
            float lum = 0.30f * shirt.r + 0.59f * shirt.g + 0.11f * shirt.b;
            bp.col[BR_ACCENT] = lum > 150.0f ? (Color){ (unsigned char)(shirt.r * 0.45f), (unsigned char)(shirt.g * 0.45f), (unsigned char)(shirt.b * 0.55f), 255 }
                                             : (Color){ (unsigned char)(shirt.r + (255 - shirt.r) * 0.6f), (unsigned char)(shirt.g + (255 - shirt.g) * 0.6f), (unsigned char)(shirt.b + (255 - shirt.b) * 0.6f), 255 };
            if (shorts.r + shorts.g + shorts.b < 3 * 200 && lum > 150.0f) bp.col[BR_ACCENT] = shorts;   // 白いシャツ：パンツの色を差す
            bp.col[BR_WRIST] = a->headband.a ? a->headband : bp.col[BR_ACCENT];
            bp.col[BR_EYE] = (Color){ 30, 25, 25, 255 };
        }
        bp.lookId = a->lookId; bp.hairStyle = a->hairStyle; bp.female = a->female;
        bp.eyeCol = a->eyeCol.a ? a->eyeCol : (Color){ 95, 62, 38, 255 }; bp.beard = a->beard;
        bp.thickArm = bAr; bp.thickLeg = bLg; bp.thickBody = bBu;
        bp.pos = pos; bp.facingNegZ = facingNegZ; bp.mx = MX; bp.sc = sc;
        if (partsM) DrawPartsModel(&bp); else DrawBodyModel(&bp);
        if (skinM && a->headband.a && a->hat != 1) {   // スキニングのモデル：ヘッドバンド・バンダナはモデルにないので描き足す（頭の付け根から上へ、おでこの高さの輪）
            Vector3 hc = Vector3Add(bp.j[BJ_HEADBASE], Vector3Scale(uU, gHbUp));   // 輪の中心（おでこの高さ）
            Vector3 hcF = Vector3Add(hc, Vector3Scale(fF, gHbFwd));
            float hk = a->hairStyle == HS_NADAL ? 1.0f : gHbK;   // 髪が頭に沿う選手は小さく（ナダルの髪はボリュームがある）
            float rf = gHbRF * hk, rs = gHbRS * hk, hh = gHbH;
            rlCheckRenderBatchLimit(24 * 12); rlBegin(RL_TRIANGLES);
            for (int qi = 0; qi < 24; qi++) {
                float q0 = 2 * PI * qi / 24, q1 = 2 * PI * (qi + 1) / 24;
                Vector3 o0 = Vector3Add(Vector3Scale(fF, rf * cosf(q0)), Vector3Scale(rR, rs * sinf(q0)));
                Vector3 o1 = Vector3Add(Vector3Scale(fF, rf * cosf(q1)), Vector3Scale(rR, rs * sinf(q1)));
                Vector3 a0 = WV(Vector3Add(hcF, o0)), a1 = WV(Vector3Add(hcF, o1));
                Vector3 b0 = WV(Vector3Add(Vector3Add(hcF, o0), Vector3Scale(uU, hh))), b1 = WV(Vector3Add(Vector3Add(hcF, o1), Vector3Scale(uU, hh)));
                Vector3 n0 = Vector3Normalize(Vector3Subtract(WV(Vector3Add(hcF, o0)), WV(hcF))), n1 = Vector3Normalize(Vector3Subtract(WV(Vector3Add(hcF, o1)), WV(hcF)));
                LitVertex(a0, n0, a->headband); LitVertex(b0, n0, a->headband); LitVertex(b1, n1, a->headband);
                LitVertex(a0, n0, a->headband); LitVertex(b1, n1, a->headband); LitVertex(a1, n1, a->headband);
            }
            rlEnd();
            if (a->hairStyle == HS_NADAL) {   // バンダナの結び目の端（後ろに 2 本垂れる）
                float fl = 0.03f * sinf(ph) * move;
                Vector3 knot = Vector3Add(Vector3Add(hcF, Vector3Scale(fF, -rf)), Vector3Scale(uU, hh * 0.5f));
                DrawCylinderEx(WV(knot), WV(Vector3Add(Vector3Add(knot, Vector3Add(Vector3Scale(fF, -0.06f), Vector3Add(Vector3Scale(rR, 0.015f), Vector3Scale(uU, -0.075f)))), (Vector3){ fl, 0, 0 })), 0.018f * sc, 0.010f * sc, 5, a->headband);
                DrawCylinderEx(WV(knot), WV(Vector3Add(Vector3Add(knot, Vector3Add(Vector3Scale(fF, -0.05f), Vector3Add(Vector3Scale(rR, -0.020f), Vector3Scale(uU, -0.095f)))), (Vector3){ fl, 0, 0 })), 0.016f * sc, 0.008f * sc, 5, a->headband);
            }
        }
    }
    Vector3 nW = Vector3Subtract(W(nrm.x, nrm.y, nrm.z), W(0, 0, 0));
    Vector3 dW = Vector3Subtract(WV(rdir), W(0, 0, 0));
    if (celeb && co.racketGone) {   // 投げたラケット：飛んでいる・地面に落ちている
        Vector3 rp = co.rkPos;
        DrawRacketBent(WV(rp), Vector3Subtract(WV(co.rkDir), W(0, 0, 0)), Vector3Subtract(WV(co.rkNrm), W(0, 0, 0)), frame, a->broken);
    } else DrawRacketBent(WV(hand), dW, nW, frame, a->broken);
    if (celeb && co.ballOn) DrawSphere(W(co.ball.x, co.ball.y, co.ball.z), BALL_R * 1.2f, (Color){ 220, 255, 60, 255 });   // 儀式：ボールをつく
    if (a->holdBall) DrawSphere(W(otherHand.x, otherHand.y + 0.02f, otherHand.z + 0.03f), BALL_R * 1.2f, (Color){ 220, 255, 60, 255 });   // サーブ前：左手にボール
    #undef W
    #undef WV
}

const char *ResultText(ShotResult r)
{
    switch (r) {
        case RESULT_IN:  return "IN";
        case RESULT_OUT: return "OUT";
        case RESULT_NET: return "NET";
        default:         return "-";
    }
}

const char *MissText(MissReason m)
{
    switch (m) {
        case MISS_EARLY:   return TR("WHIFF: too early", "空振り：早すぎ");
        case MISS_LATE:    return TR("WHIFF: too late", "空振り：遅すぎ");
        case MISS_FAR:     return TR("WHIFF: too far", "空振り：遠すぎ");
        case MISS_HIGH:    return TR("WHIFF: too high", "空振り：高すぎ");
        case MISS_LOW:     return TR("WHIFF: too low", "空振り：低すぎ");
        case MISS_NO_BALL: return TR("no ball to hit", "打てる球がない");
        default:           return "";
    }
}

Color QualityColor(float q)
{
    if (q >= 0.75f) return GREEN;
    if (q >= 0.45f) return YELLOW;
    return RED;
}


// 中心から外へ色が変わる円（光のにじみ）。raylib の円のグラデーション関数は版によって引数の形が違うので、自前で描く
static void GlowCircle(float cx, float cy, float r, Color inner, Color outer)
{
    const int seg = 36;
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < seg; i++) {
        float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
        rlColor4ub(inner.r, inner.g, inner.b, inner.a); rlVertex2f(cx, cy);
        rlColor4ub(outer.r, outer.g, outer.b, outer.a); rlVertex2f(cx + cosf(a1) * r, cy + sinf(a1) * r);
        rlColor4ub(outer.r, outer.g, outer.b, outer.a); rlVertex2f(cx + cosf(a0) * r, cy + sinf(a0) * r);
    }
    rlEnd();
}

// ================= 時間帯と天気 =================
// 空の色、全体の色合い（3D を描いた後に画面全体へ掛ける）、光の向きと強さ、ナイターの照明。
//   gTimeSetting / gWeatherSetting は設定（0 = おまかせ）。試合ごとに AtmosNewMatch で決まる
int gTimeSetting = 0, gWeatherSetting = 0;
int gTod = TOD_DAY, gWx = WX_SUNNY;
typedef struct {
    Color skyTop, skyBot;          // 空（上・地平線）
    Color gradeTop, gradeBot;      // 全体に掛ける色（画面の上・下）。白なら変えない
    Vector3 light; float amb, diff;
    Vector3 sunDir; float sunSize; Color sunCol;   // 太陽（sunSize 0 なら描かない）
} Atmos;
static Atmos AtmosFor(int tod, int wx)
{
    bool cloud = wx == WX_CLOUDY;
    switch (tod) {
        case TOD_EVENING:
            if (cloud) return (Atmos){ { 105, 100, 125, 255 }, { 205, 165, 150, 255 }, { 220, 202, 196, 255 }, { 240, 220, 205, 255 },
                                       { 0.62f, 0.55f, 0.56f }, 0.72f, 0.22f, { 0 }, 0.0f, { 0 } };
            return (Atmos){ { 70, 70, 140, 255 }, { 255, 160, 95, 255 }, { 255, 210, 178, 255 }, { 255, 232, 205, 255 },
                            { 0.62f, 0.35f, 0.70f }, 0.48f, 0.62f, { -0.35f, 0.10f, -0.94f }, 70.0f, { 255, 190, 110, 255 } };
        case TOD_NIGHT:
            return (Atmos){ { 6, 9, 24, 255 }, { cloud ? 40 : 22, cloud ? 42 : 30, cloud ? 55 : 62, 255 }, { 205, 208, 225, 255 }, { 250, 250, 252, 255 },   // 夜は空で出す。コートは照らされて明るい（暗いと言われたので明るめに）
                            { 0.10f, 0.97f, 0.20f }, 0.76f, 0.38f, { 0 }, 0.0f, { 0 } };
        default:
            if (cloud) return (Atmos){ { 150, 158, 170, 255 }, { 215, 218, 222, 255 }, { 222, 225, 230, 255 }, { 232, 234, 238, 255 },
                                       { 0.348f, 0.846f, 0.403f }, 0.78f, 0.22f, { 0 }, 0.0f, { 0 } };
            return (Atmos){ { 80, 135, 210, 255 }, { 200, 222, 242, 255 }, { 255, 255, 255, 255 }, { 255, 255, 255, 255 },
                            { 0.348f, 0.846f, 0.403f }, 0.55f, 0.50f, { 0.30f, 0.55f, -0.78f }, 40.0f, { 255, 250, 225, 255 } };
    }
}
static Atmos gAtm;
static bool  gAtmOk = false;
static void AtmosApply(void)
{
    gAtm = AtmosFor(gTod, gWx);
    gLightL = Vector3Normalize(gAtm.light); gLightAmb = gAtm.amb; gLightDiff = gAtm.diff;
    gAtmOk = true;
}
// 試合ごとに決める（おまかせは、昼 5・夕方 2・ナイト 3 の割合。晴れ 7・くもり 3）
void AtmosNewMatch(void)
{
    if (gTimeSetting > 0) gTod = gTimeSetting - 1;
    else { int r = GetRandomValue(0, 9); gTod = r < 5 ? TOD_DAY : (r < 7 ? TOD_EVENING : TOD_NIGHT); }
    if (gWeatherSetting > 0) gWx = gWeatherSetting - 1;
    else gWx = GetRandomValue(0, 9) < 7 ? WX_SUNNY : WX_CLOUDY;
    AtmosApply();
}
const char *AtmosName(void)
{
    static const char *T[TOD_COUNT][2] = { { "DAY", "昼" }, { "EVENING", "夕方" }, { "NIGHT", "ナイト" } };
    static const char *W[WX_COUNT][2] = { { "SUNNY", "晴れ" }, { "CLOUDY", "くもり" } };
    int j = gLang == LANG_JA;
    return TextFormat("%s / %s", T[gTod][j], W[gWx][j]);
}
// 空：BeginMode3D の前に呼ぶ（奥行きも消す）。太陽は地平線の近くに光のかたまりとして
void DrawSky(Camera3D cam)
{
    if (!gAtmOk) AtmosApply();
    int W = GetScreenWidth(), H = GetScreenHeight();
    ClearBackground(gAtm.skyBot);
    DrawRectangleGradientV(0, 0, W, H, gAtm.skyTop, gAtm.skyBot);
    if (gTod == TOD_NIGHT && gWx == WX_SUNNY) {   // 星
        for (int i = 0; i < 140; i++) {
            unsigned int h = (unsigned int)i * 2654435761u;
            float x = (float)(h % 10007) / 10007.0f * W, y = (float)((h / 10007) % 9973) / 9973.0f * H * 0.55f;
            float tw = 0.5f + 0.5f * sinf((float)GetTime() * (1.0f + (i % 5)) + i);
            DrawPixelV((Vector2){ x, y }, Fade(RAYWHITE, 0.35f + 0.5f * tw * ((i % 3) ? 0.6f : 1.0f)));
        }
    }
    if (gAtm.sunSize > 0.0f) {
        Vector3 sp = Vector3Add(cam.position, Vector3Scale(Vector3Normalize(gAtm.sunDir), 400.0f));
        Vector3 fwd = Vector3Subtract(cam.target, cam.position);
        if (Vector3DotProduct(fwd, Vector3Subtract(sp, cam.position)) > 0.0f) {
            Vector2 s = GetWorldToScreen(sp, cam);
            float r = gAtm.sunSize * H / 720.0f;
            BeginBlendMode(BLEND_ADDITIVE);
            GlowCircle(s.x, s.y, r * 4.0f, Fade(gAtm.sunCol, 0.35f), Fade(gAtm.sunCol, 0.0f));
            GlowCircle(s.x, s.y, r, Fade(gAtm.sunCol, 0.9f), Fade(gAtm.sunCol, 0.0f));
            EndBlendMode();
        }
    }
}

// 照明：観客席のいちばん上の壁に、コートを向いたライトを並べる（屋根のふちの照明）。ナイターでは光る
#define LAMP_MAX 24
static int LampList(Vector3 camPos, Vector3 *pos, Vector3 *face)
{
    int n = 0;
    float H = STAND_ROWS * STAND_RISE, D = STAND_ROWS * STAND_STEP, y = H + 2.35f;
    bool showL = camPos.x > -gStandX0, showR = camPos.x < gStandX0, showB = camPos.z > -gStandZ0;   // 描いている席だけ
    if (showB)
        for (float x = -gStandX0 + 2.5f; x <= gStandX0 - 2.4f && n < LAMP_MAX; x += 3.3f) {
            pos[n] = (Vector3){ x, y, -(gStandZ0 + 0.5f + D) + 0.2f }; face[n++] = (Vector3){ 0, -0.35f, 1 };
        }
    for (int sd = -1; sd <= 1; sd += 2) {
        if ((sd < 0 && !showL) || (sd > 0 && !showR)) continue;
        for (float z = -15.0f; z <= 15.01f && n < LAMP_MAX; z += 6.0f) {
            pos[n] = (Vector3){ sd * (gStandX0 + 0.5f + D - 0.2f), y, z }; face[n++] = (Vector3){ -sd * 1.0f, -0.35f, 0 };
        }
    }
    return n;
}
static void DrawLightTowers(Vector3 camPos)
{
    Vector3 P[LAMP_MAX], F[LAMP_MAX];
    int n = LampList(camPos, P, F);
    Color lamp = gTod == TOD_NIGHT ? (Color){ 255, 252, 235, 255 } : (Color){ 175, 180, 188, 255 };
    for (int i = 0; i < n; i++) {
        Vector3 f = Vector3Normalize(F[i]);
        DrawCube(P[i], fabsf(f.x) > 0.5f ? 0.5f : 1.3f, 0.7f, fabsf(f.x) > 0.5f ? 1.3f : 0.5f, (Color){ 55, 58, 64, 255 });   // 枠
        Vector3 lp = Vector3Add(P[i], Vector3Scale(f, 0.27f));
        DrawCube(lp, fabsf(f.x) > 0.5f ? 0.06f : 1.1f, 0.5f, fabsf(f.x) > 0.5f ? 1.1f : 0.06f, lamp);                            // 光る面
    }
}

// ---- ドット風：空・3D・色合いを画面と同じ大きさの絵に描き、縦 240 ドットに縮めて、ぼかさずに拡大する。色の数も減らす ----
//   PixelBegin は DrawSky の前、PixelEnd は AtmosOverlay の後に呼ぶ（ドット風でなければ何もしない）
#define PIX_H 360   // 縦のドット数（240 だと粗すぎた）
static RenderTexture2D gPixFull, gPixLow;
static int gPixW = 0, gPixH = 0;
static Shader gPixShader; static bool gPixShaderOk = false;
static bool gPixOn = false;
#if defined(PLATFORM_WEB)
static const char *PIX_FS =
    "#version 100\nprecision mediump float;\nvarying vec2 fragTexCoord;\nvarying vec4 fragColor;\nuniform sampler2D texture0;\n"
    "void main(){ vec3 c = texture2D(texture0, fragTexCoord).rgb; c = floor(c * 9.0 + 0.5) / 9.0; gl_FragColor = vec4(c, 1.0); }\n";
#else
static const char *PIX_FS =
    "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nuniform sampler2D texture0;\nout vec4 finalColor;\n"
    "void main(){ vec3 c = texture(texture0, fragTexCoord).rgb; c = floor(c * 9.0 + 0.5) / 9.0; finalColor = vec4(c, 1.0); }\n";
#endif
void PixelBegin(void)
{
    gPixOn = gLook == 2;
    if (!gPixOn) return;
    int W = GetScreenWidth(), H = GetScreenHeight();
    if (W != gPixW || H != gPixH) {   // 画面の大きさが変わったら作り直す
        if (gPixW) { UnloadRenderTexture(gPixFull); UnloadRenderTexture(gPixLow); }
        gPixFull = LoadRenderTexture(W, H);
        gPixLow = LoadRenderTexture(PIX_H * W / H, PIX_H);
        SetTextureFilter(gPixFull.texture, TEXTURE_FILTER_BILINEAR);   // 縮めるときは、まわりの色を混ぜる
        SetTextureFilter(gPixLow.texture, TEXTURE_FILTER_POINT);       // 広げるときは、ドットのまま
        gPixW = W; gPixH = H;
    }
    if (!gPixShaderOk) { gPixShader = LoadShaderFromMemory(0, PIX_FS); gPixShaderOk = true; }
    BeginTextureMode(gPixFull);
}
// ---- ポスト処理（FX_POST）：描き終えた 3D の画面に、色調補正・軽いビネット・軽いブルームをかける。文字（HUD）より前 ----
//   「ふつう」の見た目のときだけ（アニメ調・ドット風には掛けない）。PixelEnd から呼ぶ。
//   3D はこれまでどおり画面にそのまま描く（画面のなめらかさ＝アンチエイリアスを保つため。別の絵に描くとギザギザになる）。
//   描き終えた画面を 1 枚の絵に写し取り（glCopyTexSubImage2D）、シェーダーを通して画面全体に描き戻す。
//   ブルームは 1/4 → 1/8 の小さな絵でぼかすので軽い（全画面で読む絵は 2 枚だけ）。
//   シェーダーが作れない・画面と描く大きさが違うなどのときは、何もしない（今までどおりの絵になる）
#if FX_POST
#if defined(PLATFORM_WEB)
#include <GLES2/gl2.h>
// 画面と同じ大きさの絵を 1 ドットずつ読むので、使える機種では精度を上げる（mediump のままだと、スマホによっては絵がわずかにずれてぼける）
#define FX_HEAD "#version 100\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\nvarying vec2 fragTexCoord;\nvarying vec4 fragColor;\nuniform sampler2D texture0;\n#define TEX texture2D\n#define OUT gl_FragColor\n"
#else
// raylib のヘッダーには OpenGL の関数が出ていないので、使う 1 つだけ自分で宣言する（OpenGL 1.1 からある関数。Makefile がつないでいる OpenGL のライブラリに入っている）
#if defined(_WIN32)
__declspec(dllimport) void __stdcall glCopyTexSubImage2D(unsigned int target, int level, int xoffset, int yoffset, int x, int y, int width, int height);
#else
void glCopyTexSubImage2D(unsigned int target, int level, int xoffset, int yoffset, int x, int y, int width, int height);
#endif
#define FX_HEAD "#version 330\nin vec2 fragTexCoord;\nin vec4 fragColor;\nuniform sampler2D texture0;\nout vec4 finalColor;\n#define TEX texture\n#define OUT finalColor\n"
#endif
#define FX_GL_TEXTURE_2D 0x0DE1
// 明るい所だけを取り出して 1/4 に縮める（4 か所を混ぜて読む＝元の 4×4 ドットの平均）
static const char *FX_BRIGHT_FS = FX_HEAD
    "uniform vec4 fxp;\n"   // xy = 元の絵の 1 ドットの大きさ、z = しきい値
    "void main(){ vec2 d = fxp.xy;\n"
    "  vec3 c = 0.25 * (TEX(texture0, fragTexCoord + vec2(-d.x, -d.y)).rgb + TEX(texture0, fragTexCoord + vec2(d.x, -d.y)).rgb\n"
    "                 + TEX(texture0, fragTexCoord + vec2(-d.x, d.y)).rgb + TEX(texture0, fragTexCoord + vec2(d.x, d.y)).rgb);\n"
    "  float l = dot(c, vec3(0.299, 0.587, 0.114));\n"
    "  OUT = vec4(c * smoothstep(fxp.z, 1.0, l), 1.0); }\n";
// ぼかし（真ん中と斜め 4 か所）
static const char *FX_BLUR_FS = FX_HEAD
    "uniform vec4 fxp;\n"   // xy = ずらす量
    "void main(){ vec2 d = fxp.xy;\n"
    "  vec3 c = 0.28 * TEX(texture0, fragTexCoord).rgb + 0.18 * (TEX(texture0, fragTexCoord + vec2(-d.x, -d.y)).rgb + TEX(texture0, fragTexCoord + vec2(d.x, -d.y)).rgb\n"
    "                 + TEX(texture0, fragTexCoord + vec2(-d.x, d.y)).rgb + TEX(texture0, fragTexCoord + vec2(d.x, d.y)).rgb);\n"
    "  OUT = vec4(c, 1.0); }\n";
// 仕上げ：ブルームを足す → 色の濃さ → 明暗のめりはり（S 字）→ ビネット
static const char *FX_FINAL_FS = FX_HEAD
    "uniform sampler2D fxBloom;\n"
    "uniform vec4 fxp;\n"   // x = ブルームの強さ、y = 色の濃さ、z = めりはり、w = ビネット
    "void main(){\n"
    "  vec3 c = TEX(texture0, fragTexCoord).rgb;\n"
    "  c = clamp(c + TEX(fxBloom, fragTexCoord).rgb * fxp.x, 0.0, 1.0);\n"
    "  float l = dot(c, vec3(0.299, 0.587, 0.114));\n"
    "  c = clamp(mix(vec3(l), c, fxp.y), 0.0, 1.0);\n"
    "  c = mix(c, c * c * (3.0 - 2.0 * c), fxp.z);\n"
    "  vec2 q = (fragTexCoord - 0.5) * vec2(1.0, 0.82);\n"
    "  c *= 1.0 - fxp.w * smoothstep(0.30, 0.78, length(q));\n"
    "  OUT = vec4(c, 1.0); }\n";
static Texture2D gFxCopy; static RenderTexture2D gFxA, gFxB, gFxC;
static int gFxW = 0, gFxH = 0;
static Shader gFxBright, gFxBlur, gFxFinal;
static int gFxBrightP, gFxBlurP, gFxFinalP, gFxFinalBloom;
static int gFxState = 0;   // 0 = まだ、1 = 使える、-1 = 使えない（シェーダーが作れなかった）
static void PostFxApply(void)
{
    if (gLook != 0 || gFxState < 0) return;
    int W = GetRenderWidth(), H = GetRenderHeight();
    if (W < 16 || H < 16 || W != GetScreenWidth() || H != GetScreenHeight()) return;   // 画面と描く大きさが違うとき（引きのばした全画面など）は掛けない
    if (gFxState == 0) {
        unsigned int def = rlGetShaderIdDefault();
        gFxFinal = LoadShaderFromMemory(0, FX_FINAL_FS);
        gFxBright = LoadShaderFromMemory(0, FX_BRIGHT_FS);
        gFxBlur = LoadShaderFromMemory(0, FX_BLUR_FS);
        if (!gFxFinal.id || gFxFinal.id == def || !gFxBright.id || gFxBright.id == def || !gFxBlur.id || gFxBlur.id == def) { gFxState = -1; return; }
        gFxFinalP = GetShaderLocation(gFxFinal, "fxp"); gFxFinalBloom = GetShaderLocation(gFxFinal, "fxBloom");
        gFxBrightP = GetShaderLocation(gFxBright, "fxp"); gFxBlurP = GetShaderLocation(gFxBlur, "fxp");
        gFxState = 1;
    }
    if (W != gFxW || H != gFxH) {   // 画面の大きさが変わったら作り直す
        if (gFxW) { UnloadTexture(gFxCopy); UnloadRenderTexture(gFxA); UnloadRenderTexture(gFxB); UnloadRenderTexture(gFxC); }
        Image im = GenImageColor(W, H, BLACK);
        gFxCopy = LoadTextureFromImage(im); UnloadImage(im);
        gFxA = LoadRenderTexture(W / 4, H / 4); gFxB = LoadRenderTexture(W / 8, H / 8); gFxC = LoadRenderTexture(W / 8, H / 8);
        Texture2D *t[4] = { &gFxCopy, &gFxA.texture, &gFxB.texture, &gFxC.texture };
        for (int i = 0; i < 4; i++) { SetTextureFilter(*t[i], TEXTURE_FILTER_BILINEAR); SetTextureWrap(*t[i], TEXTURE_WRAP_CLAMP); }
        gFxW = W; gFxH = H;
    }
    if (!gFxCopy.id || !gFxA.id || !gFxB.id || !gFxC.id) return;
    // 描き終えた画面を写し取る
    rlDrawRenderBatchActive();
    rlActiveTextureSlot(0); rlEnableTexture(gFxCopy.id);
    glCopyTexSubImage2D(FX_GL_TEXTURE_2D, 0, 0, 0, 0, 0, W, H);
    rlDisableTexture();
    Rectangle full = { 0, 0, (float)W, (float)-H };   // 写し取った絵は上下が逆なので、逆さに読む（描く先の絵も同じ）
    if (FX_BLOOM) {
        float p[4];
        int aw = gFxA.texture.width, ah = gFxA.texture.height, bw = gFxB.texture.width, bh = gFxB.texture.height;
        BeginTextureMode(gFxA);   // 明るい所だけを 1/4 に
        BeginShaderMode(gFxBright);
        p[0] = 1.0f / W; p[1] = 1.0f / H; p[2] = FX_BLOOM_THRESH; p[3] = 0.0f; SetShaderValue(gFxBright, gFxBrightP, p, SHADER_UNIFORM_VEC4);
        DrawTexturePro(gFxCopy, full, (Rectangle){ 0, 0, (float)aw, (float)ah }, (Vector2){ 0 }, 0.0f, WHITE);
        EndShaderMode();
        EndTextureMode();
        BeginTextureMode(gFxB);   // 1/8 に縮めながらぼかす
        BeginShaderMode(gFxBlur);
        p[0] = 1.0f / aw; p[1] = 1.0f / ah; SetShaderValue(gFxBlur, gFxBlurP, p, SHADER_UNIFORM_VEC4);
        DrawTexturePro(gFxA.texture, (Rectangle){ 0, 0, (float)aw, (float)-ah }, (Rectangle){ 0, 0, (float)bw, (float)bh }, (Vector2){ 0 }, 0.0f, WHITE);
        EndShaderMode();
        EndTextureMode();
        BeginTextureMode(gFxC);   // もう一度、広めにぼかす
        BeginShaderMode(gFxBlur);
        p[0] = 1.6f / bw; p[1] = 1.6f / bh; SetShaderValue(gFxBlur, gFxBlurP, p, SHADER_UNIFORM_VEC4);
        DrawTexturePro(gFxB.texture, (Rectangle){ 0, 0, (float)bw, (float)-bh }, (Rectangle){ 0, 0, (float)bw, (float)bh }, (Vector2){ 0 }, 0.0f, WHITE);
        EndShaderMode();
        EndTextureMode();
    }
    // 仕上げを画面全体に描き戻す
    float fp[4] = { FX_BLOOM ? FX_BLOOM_K : 0.0f, FX_SATURATION, FX_CONTRAST, FX_VIGNETTE };
    BeginShaderMode(gFxFinal);
    SetShaderValue(gFxFinal, gFxFinalP, fp, SHADER_UNIFORM_VEC4);
    SetShaderValueTexture(gFxFinal, gFxFinalBloom, gFxC.texture);
    DrawTexturePro(gFxCopy, full, (Rectangle){ 0, 0, (float)W, (float)H }, (Vector2){ 0 }, 0.0f, WHITE);
    EndShaderMode();
}
#else
static void PostFxApply(void) { }
#endif
void PixelEnd(void)
{
    if (!gPixOn) { PostFxApply(); return; }
    gPixOn = false;
    EndTextureMode();
    int lw = gPixLow.texture.width, lh = gPixLow.texture.height;
    BeginTextureMode(gPixLow);
    DrawTexturePro(gPixFull.texture, (Rectangle){ 0, 0, (float)gPixW, (float)-gPixH }, (Rectangle){ 0, 0, (float)lw, (float)lh }, (Vector2){ 0 }, 0.0f, WHITE);
    EndTextureMode();
    if (gPixShader.id) BeginShaderMode(gPixShader);
    DrawTexturePro(gPixLow.texture, (Rectangle){ 0, 0, (float)lw, (float)-lh }, (Rectangle){ 0, 0, (float)gPixW, (float)gPixH }, (Vector2){ 0 }, 0.0f, WHITE);
    if (gPixShader.id) EndShaderMode();
}

// 3D を描き終えたら（EndMode3D の直後、文字より前に）呼ぶ：全体の色合いと、ナイターのライトの光
void AtmosOverlay(Camera3D cam)
{
    if (!gAtmOk) AtmosApply();
    int W = GetScreenWidth(), H = GetScreenHeight();
    if (gAtm.gradeTop.r < 255 || gAtm.gradeTop.g < 255 || gAtm.gradeTop.b < 255 || gAtm.gradeBot.r < 255 || gAtm.gradeBot.g < 255 || gAtm.gradeBot.b < 255) {
        BeginBlendMode(BLEND_MULTIPLIED);
        DrawRectangleGradientV(0, 0, W, H, gAtm.gradeTop, gAtm.gradeBot);
        EndBlendMode();
    }
    if (gTod == TOD_NIGHT && gStandX0 > 0.0f) {   // ライトのまぶしさ（加算）
        Vector3 P[LAMP_MAX], F[LAMP_MAX];
        int n = LampList(cam.position, P, F);
        Vector3 fwd = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
        BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 0; i < n; i++) {
            Vector3 lp = Vector3Add(P[i], Vector3Scale(Vector3Normalize(F[i]), 0.3f));
            Vector3 toL = Vector3Subtract(lp, cam.position);
            if (Vector3DotProduct(fwd, toL) <= 0.0f) continue;
            float facing = Clamp01(-Vector3DotProduct(Vector3Normalize(F[i]), Vector3Normalize(toL)) * 1.3f);   // 正面から見るほどまぶしい
            if (facing <= 0.02f) continue;
            Vector2 sc = GetWorldToScreen(lp, cam);
            float d = Vector3Length(toL), r = Clamp(900.0f / d, 10.0f, 70.0f) * H / 720.0f;
            GlowCircle(sc.x, sc.y, r * 2.4f, Fade((Color){ 255, 240, 200, 255 }, 0.16f * facing), Fade(BLACK, 0.0f));
            GlowCircle(sc.x, sc.y, r * 0.7f, Fade((Color){ 255, 255, 240, 255 }, 0.8f * facing), Fade(BLACK, 0.0f));
        }
        EndBlendMode();
    }
}

// ================= トロフィー（実在のものを参考にした形） =================
// 回転体（ろくろで作るような形）を、高さごとの半径の表から作る。金属らしく、回ると光の筋が動くように陰をつける
static Vector3 gTrophyLight = { 0.5f, 0.6f, 0.62f };
static Color MetalShade(Color c, Vector3 n)
{
    float l = 0.45f + 0.35f * fmaxf(Vector3DotProduct(n, Vector3Normalize(gTrophyLight)), 0.0f) + 0.45f * powf(fabsf(n.x), 6.0f) + 0.15f * fmaxf(n.y, 0.0f);
    return (Color){ (unsigned char)fminf(c.r * l, 255), (unsigned char)fminf(c.g * l, 255), (unsigned char)fminf(c.b * l, 255), 255 };
}
static void MV(Vector3 p, Vector3 n, Color c) { Color s = MetalShade(c, n); rlColor4ub(s.r, s.g, s.b, s.a); rlVertex3f(p.x, p.y, p.z); }
// r[i], y[i]：下から順の半径と高さ（m）。spin：回す角度
static void Lathe(Vector3 o, const float *r, const float *y, int n, float spin, Color c)
{
    const int seg = 28;
    for (int i = 0; i + 1 < n; i++) {
        rlCheckRenderBatchLimit(seg * 6);
        rlBegin(RL_TRIANGLES);
        float dr = r[i + 1] - r[i], dy = y[i + 1] - y[i], L = sqrtf(dr * dr + dy * dy) + 1e-6f;
        float ny = -dr / L, nr = dy / L;   // 面の向き（外向き）
        for (int k = 0; k < seg; k++) {
            float a0 = spin + 2.0f * PI * k / seg, a1 = spin + 2.0f * PI * (k + 1) / seg;
            Vector3 n0 = { cosf(a0) * nr, ny, sinf(a0) * nr }, n1 = { cosf(a1) * nr, ny, sinf(a1) * nr };
            Vector3 p00 = { o.x + cosf(a0) * r[i], o.y + y[i], o.z + sinf(a0) * r[i] }, p01 = { o.x + cosf(a1) * r[i], o.y + y[i], o.z + sinf(a1) * r[i] };
            Vector3 p10 = { o.x + cosf(a0) * r[i + 1], o.y + y[i + 1], o.z + sinf(a0) * r[i + 1] }, p11 = { o.x + cosf(a1) * r[i + 1], o.y + y[i + 1], o.z + sinf(a1) * r[i + 1] };
            MV(p00, n0, c); MV(p11, n1, c); MV(p01, n1, c);
            MV(p00, n0, c); MV(p10, n0, c); MV(p11, n1, c);
            MV(p00, n0, c); MV(p01, n1, c); MV(p11, n1, c);   // 裏も（杯の内側が見えるように）
            MV(p00, n0, c); MV(p11, n1, c); MV(p10, n0, c);
        }
        rlEnd();
    }
}
// 取っ手：杯の横に、縦の半円（または輪）を細い筒でつなぐ
static void Handle(Vector3 o, float spin, float side, float x0, float y0, float x1, float y1, float bulge, float thick, Color c)
{
    const int N = 14;
    Vector3 prev = { 0 };
    float ca = cosf(spin), sa = sinf(spin);
    for (int i = 0; i <= N; i++) {
        float u = (float)i / N;
        float x = x0 + (x1 - x0) * u + bulge * sinf(PI * u), yy = y0 + (y1 - y0) * u;
        Vector3 p = { o.x + ca * x * side, o.y + yy, o.z + sa * x * side };
        if (i > 0) DrawCylinderEx(prev, p, thick, thick, 8, MetalShade(c, (Vector3){ ca * side, 0.3f, sa * side }));
        prev = p;
    }
}
// 大皿か（売る版は芝の女子も杯）
bool TrophyIsDish(int slam, bool women) { return !SALE_ONLY && ((slam % 4) + 4) % 4 == 2 && women; }
float TrophyHeight(int slam, bool women)
{
    if (TrophyIsDish(slam, women)) return 0.48f;   // 大皿は直径
    static const float H[4] = { 0.62f, 0.58f, 0.50f, 0.56f };
    return H[((slam % 4) + 4) % 4] * (women && slam != 3 ? 0.88f : 1.0f);
}
void DrawTrophy3D(int slam, bool women, Vector3 o, float spin)
{
    Color silver = { 222, 226, 232, 255 }, gold = { 236, 196, 92, 255 }, black = { 40, 38, 42, 255 }, wood = { 70, 45, 30, 255 };
    slam = ((slam % 4) + 4) % 4;
    if (slam == 0) {
        if (!women) {   // 全豪・男子：銀の大きな壺形の杯、大きな取っ手 2 つ、黒い台座
            const float r[] = { 0.13f, 0.13f, 0.11f, 0.05f, 0.03f, 0.045f, 0.10f, 0.14f, 0.15f, 0.135f, 0.12f, 0.14f };
            const float y[] = { 0.00f, 0.08f, 0.10f, 0.12f, 0.20f, 0.24f, 0.30f, 0.38f, 0.46f, 0.53f, 0.57f, 0.62f };
            Lathe(o, r, y, 2, spin, black); Lathe(o, r + 1, y + 1, 11, spin, silver);
            for (int sd = -1; sd <= 1; sd += 2) Handle(o, spin, (float)sd, 0.14f, 0.52f, 0.13f, 0.32f, 0.11f, 0.018f, silver);
        } else {        // 全豪・女子：銀の花瓶形
            const float r[] = { 0.09f, 0.09f, 0.04f, 0.03f, 0.08f, 0.11f, 0.08f, 0.06f, 0.09f };
            const float y[] = { 0.00f, 0.03f, 0.06f, 0.14f, 0.24f, 0.34f, 0.44f, 0.50f, 0.55f };
            Lathe(o, r, y, 9, spin, silver);
            for (int sd = -1; sd <= 1; sd += 2) Handle(o, spin, (float)sd, 0.07f, 0.48f, 0.10f, 0.30f, 0.06f, 0.015f, silver);
        }
    } else if (slam == 1) {   // 全仏：銀の背の高い杯、口が大きく開き、取っ手 2 つ、台座つき（女子は少し小さい）
        float k = women ? 0.88f : 1.0f;
        float r[] = { 0.11f, 0.11f, 0.06f, 0.035f, 0.03f, 0.05f, 0.09f, 0.12f, 0.15f, 0.16f };
        float y[] = { 0.00f, 0.05f, 0.08f, 0.12f, 0.22f, 0.27f, 0.34f, 0.44f, 0.54f, 0.58f };
        for (int i = 0; i < 10; i++) { r[i] *= k; y[i] *= k; }
        Lathe(o, r, y, 2, spin, black); Lathe(o, r + 1, y + 1, 9, spin, silver);
        for (int sd = -1; sd <= 1; sd += 2) Handle(o, spin, (float)sd, 0.15f * k, 0.55f * k, 0.07f * k, 0.30f * k, 0.12f * k, 0.017f, silver);
    } else if (slam == 2) {
        if (SALE_ONLY) {   // 売る版：芝の大会は金色の杯（ふたと飾りなし）。女子は少し小さい
            float k = women ? 0.88f : 1.0f;
            float r[] = { 0.08f, 0.075f, 0.035f, 0.025f, 0.06f, 0.11f, 0.13f, 0.135f };
            float y[] = { 0.00f, 0.03f,  0.06f,  0.14f,  0.20f, 0.30f, 0.40f, 0.46f };
            for (int i = 0; i < 8; i++) { r[i] *= k; y[i] *= k; }
            Lathe(o, r, y, 8, spin, gold);
            for (int sd = -1; sd <= 1; sd += 2) Handle(o, spin, (float)sd, 0.13f * k, 0.42f * k, 0.07f * k, 0.20f * k, 0.09f * k, 0.016f, gold);
        } else if (!women) {   // ウィンブルドン・男子：金色の杯、ふたと頂上のパイナップル飾り、取っ手 2 つ
            const float r[] = { 0.075f, 0.07f, 0.03f, 0.025f, 0.06f, 0.10f, 0.105f, 0.10f, 0.105f, 0.09f, 0.05f, 0.02f };
            const float y[] = { 0.00f,  0.02f, 0.05f, 0.12f,  0.17f, 0.24f, 0.31f,  0.35f, 0.37f,  0.40f, 0.43f, 0.45f };
            Lathe(o, r, y, 12, spin, gold);
            DrawSphere(Vector3Add(o, (Vector3){ 0, 0.48f, 0 }), 0.03f, gold);           // パイナップル
            DrawCylinderEx(Vector3Add(o, (Vector3){ 0, 0.50f, 0 }), Vector3Add(o, (Vector3){ 0, 0.53f, 0 }), 0.012f, 0.004f, 6, (Color){ 120, 160, 70, 255 });   // 葉
            for (int sd = -1; sd <= 1; sd += 2) Handle(o, spin, (float)sd, 0.10f, 0.33f, 0.07f, 0.17f, 0.08f, 0.016f, gold);
        } else {        // ウィンブルドン・女子：銀の大皿（金の模様）。縦に持って見せる
            float R = 0.24f;
            Vector3 c = Vector3Add(o, (Vector3){ 0, R, 0 });
            Vector3 n = { sinf(spin * 0.4f) * 0.4f, 0.0f, 1.0f };
            n = Vector3Normalize(n);
            Vector3 ax = Vector3Normalize(Vector3CrossProduct((Vector3){ 0, 1, 0 }, n)), ay = { 0, 1, 0 };
            for (int ring = 0; ring < 5; ring++) {   // 外から：銀のふち、金の帯、銀、金の模様、真ん中の金のふくらみ
                float r0 = R * (1.0f - ring * 0.2f), r1 = R * (1.0f - (ring + 1) * 0.2f);
                Color col = (ring % 2) ? gold : silver;
                rlCheckRenderBatchLimit(36 * 6);
                rlBegin(RL_TRIANGLES);
                for (int k = 0; k < 36; k++) {
                    float a0 = 2 * PI * k / 36, a1 = 2 * PI * (k + 1) / 36;
                    Vector3 p0 = Vector3Add(c, Vector3Add(Vector3Scale(ax, cosf(a0) * r0), Vector3Scale(ay, sinf(a0) * r0)));
                    Vector3 p1 = Vector3Add(c, Vector3Add(Vector3Scale(ax, cosf(a1) * r0), Vector3Scale(ay, sinf(a1) * r0)));
                    Vector3 q0 = Vector3Add(c, Vector3Add(Vector3Scale(ax, cosf(a0) * r1), Vector3Scale(ay, sinf(a0) * r1)));
                    Vector3 q1 = Vector3Add(c, Vector3Add(Vector3Scale(ax, cosf(a1) * r1), Vector3Scale(ay, sinf(a1) * r1)));
                    q0 = Vector3Add(q0, Vector3Scale(n, 0.004f * ring)); q1 = Vector3Add(q1, Vector3Scale(n, 0.004f * ring));
                    Vector3 nn = Vector3Normalize(Vector3Add(n, Vector3Scale(ax, 0.6f * cosf(a0))));   // 光が回る
                    MV(p0, nn, col); MV(q0, nn, col); MV(q1, nn, col); MV(p0, nn, col); MV(q1, nn, col); MV(p1, nn, col);
                    MV(p0, nn, col); MV(q1, nn, col); MV(q0, nn, col); MV(p0, nn, col); MV(p1, nn, col); MV(q1, nn, col);
                }
                rlEnd();
            }
        }
    } else {   // 全米：銀の背の高い杯、細長い取っ手 2 つ、木の台座
        const float r[] = { 0.10f, 0.10f, 0.05f, 0.03f, 0.025f, 0.05f, 0.10f, 0.12f, 0.125f, 0.12f };
        const float y[] = { 0.00f, 0.05f, 0.07f, 0.10f, 0.20f,  0.25f, 0.34f, 0.44f, 0.52f,  0.56f };
        Lathe(o, r, y, 2, spin, wood); Lathe(o, r + 1, y + 1, 9, spin, silver);
        for (int sd = -1; sd <= 1; sd += 2) Handle(o, spin, (float)sd, 0.12f, 0.52f, 0.06f, 0.26f, 0.10f, 0.016f, silver);
    }
}

// ================= シーズンの大会のトロフィー：大会のモチーフをかたどったオブジェ =================
//   グランドスラムは上の 4 つの杯。ほかの大会は街・コートの名前にちなんだ形（波、塔、花、翼、果物、動物、建物…）
//   すべて台座の上に立てる。o は台座の一番下。spin で縦の軸まわりに回す
static Color OB_SILVER = { 222, 226, 232, 255 }, OB_GOLD = { 236, 196, 92, 255 }, OB_BRONZE = { 186, 128, 74, 255 },
             OB_BLACK = { 44, 42, 46, 255 }, OB_WOOD = { 92, 60, 38, 255 }, OB_MARBLE = { 236, 233, 226, 255 };
// 多角柱・角すい・回転体（seg 角）。spin0 で角の向きを変える。原点は今の行列の原点
static void ObLathe(const float *r, const float *y, int n, int seg, float spin0, Color c)
{
    for (int i = 0; i + 1 < n; i++) {
        rlCheckRenderBatchLimit(seg * 12);
        rlBegin(RL_TRIANGLES);
        float dr = r[i + 1] - r[i], dy = y[i + 1] - y[i], L = sqrtf(dr * dr + dy * dy) + 1e-6f;
        float ny = -dr / L, nr = dy / L;
        for (int k = 0; k < seg; k++) {
            float a0 = spin0 + 2.0f * PI * k / seg, a1 = spin0 + 2.0f * PI * (k + 1) / seg, am = 0.5f * (a0 + a1);
            Vector3 n0 = seg <= 8 ? (Vector3){ cosf(am) * nr, ny, sinf(am) * nr } : (Vector3){ cosf(a0) * nr, ny, sinf(a0) * nr };
            Vector3 n1 = seg <= 8 ? n0 : (Vector3){ cosf(a1) * nr, ny, sinf(a1) * nr };   // 角のある形は面ごとに同じ向き
            Vector3 p00 = { cosf(a0) * r[i], y[i], sinf(a0) * r[i] }, p01 = { cosf(a1) * r[i], y[i], sinf(a1) * r[i] };
            Vector3 p10 = { cosf(a0) * r[i + 1], y[i + 1], sinf(a0) * r[i + 1] }, p11 = { cosf(a1) * r[i + 1], y[i + 1], sinf(a1) * r[i + 1] };
            MV(p00, n0, c); MV(p11, n1, c); MV(p01, n1, c); MV(p00, n0, c); MV(p10, n0, c); MV(p11, n1, c);
            MV(p00, n0, c); MV(p01, n1, c); MV(p11, n1, c); MV(p00, n0, c); MV(p11, n1, c); MV(p10, n0, c);
        }
        rlEnd();
    }
}
static void ObCyl(float r0, float r1, float y0, float y1, int seg, float spin0, Color c) { float r[2] = { r0, r1 }, y[2] = { y0, y1 }; ObLathe(r, y, 2, seg, spin0, c); }
// 箱（中心 x,z、下 y0 から高さ h、幅 w・奥行き d）：4 角柱で作る（光の当たり方が金属らしくなる）
static void ObBox(float x, float z, float y0, float h, float w, float d, Color c)
{
    rlPushMatrix(); rlTranslatef(x, 0, z); rlScalef(w / 1.41421f, 1.0f, d / 1.41421f);
    ObCyl(1.0f, 1.0f, y0, y0 + h, 4, PI / 4, c);
    float r0[2] = { 0.0f, 1.0f }, yy0[2] = { y0, y0 }, r1[2] = { 1.0f, 0.0f }, yy1[2] = { y0 + h, y0 + h };
    ObLathe(r0, yy0, 2, 4, PI / 4, c); ObLathe(r1, yy1, 2, 4, PI / 4, c);   // 下と上のふた
    rlPopMatrix();
}
// だ円体（中心 c、半径 rx ry rz、z 軸まわりに rot 度、y 軸まわりに yaw 度）
static void ObEllip(Vector3 c, float rx, float ry, float rz, float rot, float yaw, Color col)
{
    rlPushMatrix(); rlTranslatef(c.x, c.y, c.z); rlRotatef(yaw, 0, 1, 0); rlRotatef(rot, 0, 0, 1); rlScalef(rx, ry, rz);
    const int LA = 10, LO = 16;
    for (int i = 0; i < LA; i++) {
        rlCheckRenderBatchLimit(LO * 6);
        rlBegin(RL_TRIANGLES);
        float t0 = PI * i / LA - PI / 2, t1 = PI * (i + 1) / LA - PI / 2;
        for (int k = 0; k < LO; k++) {
            float a0 = 2 * PI * k / LO, a1 = 2 * PI * (k + 1) / LO;
            Vector3 p[4] = { { cosf(t0) * cosf(a0), sinf(t0), cosf(t0) * sinf(a0) }, { cosf(t0) * cosf(a1), sinf(t0), cosf(t0) * sinf(a1) },
                             { cosf(t1) * cosf(a0), sinf(t1), cosf(t1) * sinf(a0) }, { cosf(t1) * cosf(a1), sinf(t1), cosf(t1) * sinf(a1) } };
            MV(p[0], p[0], col); MV(p[3], p[3], col); MV(p[1], p[1], col);
            MV(p[0], p[0], col); MV(p[2], p[2], col); MV(p[3], p[3], col);
        }
        rlEnd();
    }
    rlPopMatrix();
}
static void ObTube(Vector3 a, Vector3 b, float r, Color c) { DrawCylinderEx(a, b, r, r, 8, MetalShade(c, Vector3Normalize(Vector3Subtract(b, a)))); }
// 平らな多角形（両面）：pts は xy 平面の点（中心は原点）。z 方向の厚みなし
static void ObFlat(const Vector2 *pts, int n, float sx, float sy, Vector3 at, float yaw, Color c)
{
    rlPushMatrix(); rlTranslatef(at.x, at.y, at.z); rlRotatef(yaw, 0, 1, 0);
    rlCheckRenderBatchLimit(n * 6);
    rlBegin(RL_TRIANGLES);
    Vector3 nf = { 0, 0.2f, 1 }, nb = { 0, 0.2f, -1 };
    for (int i = 0; i < n; i++) {
        Vector2 p = pts[i], q = pts[(i + 1) % n];
        Vector3 o = { 0, 0, 0 }, P = { p.x * sx, p.y * sy, 0 }, Q = { q.x * sx, q.y * sy, 0 };
        MV(o, nf, c); MV(P, nf, c); MV(Q, nf, c);
        MV(o, nb, c); MV(Q, nb, c); MV(P, nb, c);
    }
    rlEnd();
    rlPopMatrix();
}
// 台座（丸い 2 段）。高さを返す
static float ObPedestal(float r, float h, Color c)
{
    float rr[5] = { r, r, r * 0.86f, r * 0.80f, r * 0.80f }, yy[5] = { 0, h * 0.55f, h * 0.62f, h * 0.62f, h };
    ObLathe(rr, yy, 5, 28, 0, c);
    return h;
}
static int EventSlam(int ev) { int s = 0; for (int e = 0; e < ev; e++) if (SeasonEventTier(e) == 0) s++; return s; }
static const float EV_TROPHY_H[SEASON_EVENTS] = {
    0.50f, 0.62f, 0.58f, 0.50f, 0.52f, 0.50f, 0.42f, 0.60f, 0.52f, 0.58f, 0.62f,
    0.44f, 0.50f, 0.50f, 0.60f, 0.56f, 0.40f, 0.56f, 0.52f, 0.50f, 0.66f };
float EventTrophyHeight(int ev, bool women)
{
    ev = ((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS;
    if (SeasonEventTier(ev) == 0) return TrophyHeight(EventSlam(ev), women);
    return EV_TROPHY_H[ev];
}
bool EventTrophyDish(int ev, bool women) { ev = ((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS; return SeasonEventTier(ev) == 0 && TrophyIsDish(EventSlam(ev), women); }
void DrawEventTrophy(int ev, bool women, Vector3 o, float spin)
{
    ev = ((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS;
    if (SeasonEventTier(ev) == 0) { DrawTrophy3D(EventSlam(ev), women, o, spin); return; }
    rlPushMatrix(); rlTranslatef(o.x, o.y, o.z); rlRotatef(spin * RAD2DEG, 0, 1, 0);
    switch (ev) {
    case 0: {   // ゴールドコースト（Surfside）：巻く波と、立てたサーフボード
        float b = ObPedestal(0.10f, 0.07f, OB_WOOD);
        for (int k = 0; k < 10; k++) {   // 波：内側へ巻く曲線を何本も重ねて面に見せる
            float z = -0.06f + k * 0.013f; Vector3 prev = { 0 };
            for (int i = 0; i <= 16; i++) {
                float u = (float)i / 16, ang = u * 1.6f * PI, rad = 0.13f * (1.0f - 0.55f * u);
                Vector3 p = { -0.02f + sinf(ang) * rad * 0.9f, b + 0.02f + (1.0f - cosf(ang)) * rad * 1.15f, z };
                if (i > 0) ObTube(prev, p, 0.014f, OB_SILVER);
                prev = p;
            }
        }
        ObEllip((Vector3){ 0.08f, b + 0.22f, 0.04f }, 0.035f, 0.21f, 0.010f, -12.0f, 20.0f, OB_GOLD);   // サーフボード
        break; }
    case 2: {   // ユトレヒト：ドム塔（四角い塔の上に八角の 2 段、尖った屋根）
        float b = ObPedestal(0.09f, 0.06f, OB_BLACK);
        ObBox(0, 0, b, 0.20f, 0.10f, 0.10f, OB_SILVER);
        ObBox(0, 0, b + 0.20f, 0.10f, 0.08f, 0.08f, OB_SILVER);
        ObCyl(0.042f, 0.040f, b + 0.30f, b + 0.40f, 8, PI / 8, OB_SILVER);
        ObCyl(0.030f, 0.028f, b + 0.40f, b + 0.46f, 8, PI / 8, OB_SILVER);
        ObCyl(0.030f, 0.002f, b + 0.46f, b + 0.52f, 8, PI / 8, OB_GOLD);
        DrawSphere((Vector3){ 0, b + 0.53f, 0 }, 0.008f, OB_GOLD);
        break; }
    case 3: {   // パームスプリングス（Desert Bloom）：砂漠に咲く花。金の花びら 6 枚
        float b = ObPedestal(0.09f, 0.06f, OB_BLACK);
        ObCyl(0.012f, 0.010f, b, b + 0.26f, 10, 0, (Color){ 120, 150, 90, 255 });
        ObEllip((Vector3){ 0.05f, b + 0.12f, 0 }, 0.045f, 0.015f, 0.022f, 30.0f, 40.0f, (Color){ 120, 150, 90, 255 });   // 葉
        for (int k = 0; k < 6; k++) { float a = k * 60.0f; ObEllip((Vector3){ cosf(a * DEG2RAD) * 0.07f, b + 0.33f, -sinf(a * DEG2RAD) * 0.07f }, 0.08f, 0.024f, 0.045f, 38.0f, a, OB_GOLD); }
        ObEllip((Vector3){ 0, b + 0.31f, 0 }, 0.04f, 0.035f, 0.04f, 0, 0, (Color){ 210, 120, 60, 255 });   // 花の芯
        break; }
    case 4: {   // タンパベイ（Bayfront）：帆を張ったヨット。台座は海の青
        float b = ObPedestal(0.10f, 0.07f, (Color){ 40, 90, 150, 255 });
        ObEllip((Vector3){ 0, b + 0.04f, 0 }, 0.14f, 0.035f, 0.04f, 0, 0, OB_SILVER);   // 船体
        ObTube((Vector3){ 0, b + 0.04f, 0 }, (Vector3){ 0, b + 0.46f, 0 }, 0.006f, OB_SILVER);   // マスト
        Vector2 sail[3] = { { 0, 0 }, { 0, 1 }, { 0.62f, 0 } };
        ObFlat(sail, 3, 0.18f, 0.38f, (Vector3){ 0.008f, b + 0.07f, 0 }, 0, OB_GOLD);   // 大きい帆
        Vector2 jib[3] = { { 0, 0 }, { 0, 0.8f }, { -0.4f, 0 } };
        ObFlat(jib, 3, 0.18f, 0.38f, (Vector3){ -0.008f, b + 0.07f, 0 }, 0, OB_SILVER);
        break; }
    case 5: {   // ニース（Court des Anges＝天使の）：球の上に広げた天使の翼
        float b = ObPedestal(0.09f, 0.06f, OB_MARBLE);
        ObCyl(0.03f, 0.02f, b, b + 0.18f, 16, 0, OB_SILVER);
        DrawSphere((Vector3){ 0, b + 0.22f, 0 }, 0.045f, MetalShade(OB_SILVER, (Vector3){ 0.3f, 0.6f, 0.7f }));
        for (int sd = -1; sd <= 1; sd += 2) for (int k = 0; k < 5; k++) {   // 羽根：外ほど長く、上へ反る
            float ang = 15.0f + k * 15.0f, len = 0.09f + k * 0.012f;
            ObEllip((Vector3){ sd * (0.05f + cosf(ang * DEG2RAD) * len * 0.8f), b + 0.25f + sinf(ang * DEG2RAD) * len * 0.8f, -0.01f }, len, 0.016f, 0.012f, sd * ang, 0, OB_GOLD);
        }
        break; }
    case 6: {   // バレンシア：オレンジの実と葉を、銀の杯の上に
        float b = ObPedestal(0.08f, 0.05f, (Color){ 168, 88, 52, 255 });
        float r[] = { 0.03f, 0.015f, 0.015f, 0.05f, 0.07f }, y[] = { b, b + 0.03f, b + 0.12f, b + 0.16f, b + 0.18f };
        ObLathe(r, y, 5, 24, 0, OB_SILVER);
        ObEllip((Vector3){ 0, b + 0.26f, 0 }, 0.085f, 0.08f, 0.085f, 0, 0, (Color){ 240, 140, 30, 255 });
        ObEllip((Vector3){ 0.03f, b + 0.35f, 0 }, 0.05f, 0.010f, 0.022f, 25.0f, 10.0f, (Color){ 70, 140, 60, 255 });
        ObEllip((Vector3){ -0.03f, b + 0.35f, 0.01f }, 0.045f, 0.010f, 0.02f, -30.0f, -20.0f, (Color){ 70, 140, 60, 255 });
        break; }
    case 7: {   // セビリア：ヒラルダの塔（四角い塔、鐘楼、小さな塔、てっぺんの像）。金
        float b = ObPedestal(0.09f, 0.06f, OB_WOOD);
        ObBox(0, 0, b, 0.30f, 0.09f, 0.09f, OB_GOLD);
        ObBox(0, 0, b + 0.30f, 0.07f, 0.075f, 0.075f, OB_SILVER);   // 鐘楼
        ObBox(0, 0, b + 0.37f, 0.05f, 0.055f, 0.055f, OB_GOLD);
        ObCyl(0.026f, 0.020f, b + 0.42f, b + 0.47f, 12, 0, OB_GOLD);
        ObCyl(0.020f, 0.004f, b + 0.47f, b + 0.51f, 12, 0, OB_GOLD);
        ObEllip((Vector3){ 0, b + 0.54f, 0 }, 0.010f, 0.025f, 0.010f, 0, 0, OB_GOLD);   // 風見の像
        break; }
    case 8: {   // フィレンツェ：ドゥオーモ（八角の胴と赤い丸屋根、上に小さな塔）
        float b = ObPedestal(0.10f, 0.06f, OB_MARBLE);
        ObCyl(0.10f, 0.10f, b, b + 0.12f, 8, PI / 8, OB_MARBLE);
        float r[] = { 0.095f, 0.092f, 0.082f, 0.064f, 0.040f, 0.016f }, y[] = { b + 0.12f, b + 0.17f, b + 0.23f, b + 0.28f, b + 0.32f, b + 0.335f };
        ObLathe(r, y, 6, 8, PI / 8, (Color){ 196, 92, 60, 255 });
        for (int k = 0; k < 8; k++) { float a = PI / 8 + k * PI / 4; ObTube((Vector3){ cosf(a) * 0.094f, b + 0.12f, sinf(a) * 0.094f }, (Vector3){ cosf(a) * 0.03f, b + 0.325f, sinf(a) * 0.03f }, 0.005f, OB_MARBLE); }
        ObCyl(0.018f, 0.016f, b + 0.335f, b + 0.39f, 8, 0, OB_MARBLE);
        ObCyl(0.018f, 0.002f, b + 0.39f, b + 0.43f, 8, 0, OB_GOLD);
        DrawSphere((Vector3){ 0, b + 0.44f, 0 }, 0.01f, OB_GOLD);
        break; }
    case 10: {  // ケルン（Rhine）：大聖堂の 2 本の尖塔
        float b = ObPedestal(0.11f, 0.06f, OB_BLACK);
        ObBox(0, 0, b, 0.12f, 0.20f, 0.08f, OB_SILVER);
        for (int sd = -1; sd <= 1; sd += 2) {
            ObBox(sd * 0.06f, 0, b + 0.12f, 0.20f, 0.06f, 0.06f, OB_SILVER);
            ObCyl(0.043f, 0.002f, b + 0.32f, b + 0.52f, 8, PI / 8, OB_SILVER);
            DrawSphere((Vector3){ sd * 0.06f, b + 0.53f, 0 }, 0.008f, OB_GOLD);
        }
        ObCyl(0.03f, 0.03f, b + 0.07f, b + 0.0705f, 16, 0, OB_GOLD);   // バラ窓（金の円）
        break; }
    case 11: {  // マンチェスター：街のしるしの蜂（しま模様の体、透ける羽）
        float b = ObPedestal(0.08f, 0.06f, OB_WOOD);
        ObCyl(0.012f, 0.010f, b, b + 0.16f, 10, 0, OB_SILVER);
        Vector3 c = { 0, b + 0.24f, 0 };
        for (int k = 0; k < 5; k++) ObEllip((Vector3){ c.x - 0.06f + k * 0.03f, c.y, 0 }, 0.022f, 0.045f - fabsf(k - 2) * 0.006f, 0.045f - fabsf(k - 2) * 0.006f, 0, 0, k % 2 ? OB_BLACK : OB_GOLD);
        ObEllip((Vector3){ c.x + 0.10f, c.y + 0.01f, 0 }, 0.03f, 0.03f, 0.03f, 0, 0, OB_BLACK);   // 頭
        for (int sd = -1; sd <= 1; sd += 2) ObEllip((Vector3){ c.x + 0.01f, c.y + 0.07f, sd * 0.04f }, 0.07f, 0.008f, 0.035f, 20.0f, sd * 25.0f, (Color){ 220, 235, 245, 255 });
        break; }
    case 13: {  // バンクーバー（Pacific）：カエデの葉。銀の葉を細い柱に
        float b = ObPedestal(0.09f, 0.06f, OB_BLACK);
        ObCyl(0.010f, 0.008f, b, b + 0.14f, 10, 0, OB_SILVER);
        static const Vector2 LEAF[] = { { 0, 1.0f }, { 0.12f, 0.70f }, { 0.35f, 0.82f }, { 0.30f, 0.50f }, { 0.62f, 0.55f }, { 0.50f, 0.30f }, { 0.58f, 0.22f },
                                        { 0.22f, 0.08f }, { 0.28f, -0.10f }, { 0.04f, -0.02f }, { 0.04f, -0.28f }, { -0.04f, -0.28f }, { -0.04f, -0.02f },
                                        { -0.28f, -0.10f }, { -0.22f, 0.08f }, { -0.58f, 0.22f }, { -0.50f, 0.30f }, { -0.62f, 0.55f }, { -0.30f, 0.50f },
                                        { -0.35f, 0.82f }, { -0.12f, 0.70f } };
        ObFlat(LEAF, (int)(sizeof(LEAF) / sizeof(LEAF[0])), 0.30f, 0.30f, (Vector3){ 0, b + 0.22f, 0 }, 0, (Color){ 210, 70, 60, 255 });
        break; }
    case 14: {  // シカゴ（Lakeshore）：湖のほとりの摩天楼
        float b = ObPedestal(0.11f, 0.06f, OB_BLACK);
        ObBox(0.00f, 0.00f, b, 0.46f, 0.05f, 0.05f, OB_SILVER);   // いちばん高いビル
        ObBox(0.00f, 0.00f, b, 0.36f, 0.07f, 0.07f, OB_SILVER);
        for (int sd = -1; sd <= 1; sd += 2) ObTube((Vector3){ sd * 0.012f, b + 0.46f, 0 }, (Vector3){ sd * 0.012f, b + 0.54f, 0 }, 0.003f, OB_SILVER);   // アンテナ
        ObBox(0.07f, 0.02f, b, 0.30f, 0.04f, 0.04f, OB_GOLD);
        ObBox(-0.07f, -0.01f, b, 0.24f, 0.045f, 0.045f, OB_SILVER);
        ObBox(0.03f, -0.06f, b, 0.18f, 0.04f, 0.035f, OB_SILVER);
        ObBox(-0.04f, 0.06f, b, 0.14f, 0.04f, 0.04f, OB_GOLD);
        break; }
    case 16: {  // 西安（Terracotta）：青銅の鼎（3 本足の器、耳つき）
        float b = ObPedestal(0.10f, 0.04f, (Color){ 150, 50, 40, 255 });
        for (int k = 0; k < 3; k++) { float a = k * 2.0f * PI / 3; rlPushMatrix(); rlTranslatef(cosf(a) * 0.065f, b, sinf(a) * 0.065f); ObCyl(0.012f, 0.015f, 0.0f, 0.11f, 8, 0, OB_BRONZE); rlPopMatrix(); }
        float r[] = { 0.06f, 0.10f, 0.115f, 0.12f, 0.12f }, y[] = { b + 0.10f, b + 0.15f, b + 0.21f, b + 0.26f, b + 0.27f };
        ObLathe(r, y, 5, 28, 0, OB_BRONZE);
        for (int sd = -1; sd <= 1; sd += 2) ObBox(sd * 0.09f, 0, b + 0.27f, 0.07f, 0.015f, 0.05f, OB_BRONZE);   // 耳
        break; }
    case 17: {  // 大阪（Naniwa）：城（石垣、白い壁と緑の屋根を重ね、金の飾り）
        float b = ObPedestal(0.11f, 0.04f, OB_BLACK);
        ObCyl(0.13f, 0.10f, b, b + 0.08f, 4, PI / 4, (Color){ 150, 146, 140, 255 });   // 石垣
        Color wall = { 240, 238, 232, 255 }, roof = { 90, 140, 120, 255 };
        float yy = b + 0.08f, w = 0.12f;
        for (int k = 0; k < 4; k++) {
            ObBox(0, 0, yy, 0.06f, w, w * 0.85f, wall);
            ObCyl(w * 0.95f, w * 0.40f, yy + 0.06f, yy + 0.10f, 4, PI / 4, roof);
            yy += 0.09f; w *= 0.78f;
        }
        for (int sd = -1; sd <= 1; sd += 2) ObEllip((Vector3){ sd * 0.03f, yy + 0.02f, 0 }, 0.010f, 0.02f, 0.008f, sd * 20.0f, 0, OB_GOLD);   // しゃちほこ
        break; }
    case 18: {  // ザルツブルク（Mozart）：金の竪琴
        float b = ObPedestal(0.09f, 0.06f, OB_MARBLE);
        Vector3 prevL = { 0 }, prevR = { 0 };
        for (int i = 0; i <= 14; i++) {   // 2 本の腕：下でつながり、上で外へ開いて先がくるりと内へ
            float u = (float)i / 14;
            float x = 0.03f + 0.10f * sinf(u * 2.2f) - 0.03f * u * u, y = b + 0.02f + u * 0.38f;
            Vector3 L = { -x, y, 0 }, R = { x, y, 0 };
            if (i > 0) { ObTube(prevL, L, 0.010f, OB_GOLD); ObTube(prevR, R, 0.010f, OB_GOLD); }
            prevL = L; prevR = R;
        }
        ObTube((Vector3){ -0.11f, b + 0.36f, 0 }, (Vector3){ 0.11f, b + 0.36f, 0 }, 0.009f, OB_GOLD);   // 横木
        ObTube((Vector3){ -0.035f, b + 0.03f, 0 }, (Vector3){ 0.035f, b + 0.03f, 0 }, 0.012f, OB_GOLD);
        for (int k = 0; k < 5; k++) { float x = -0.04f + k * 0.02f; ObTube((Vector3){ x, b + 0.04f, 0 }, (Vector3){ x * 1.6f, b + 0.355f, 0 }, 0.0025f, OB_SILVER); }   // 弦
        break; }
    case 19: {  // ボルドー（Garonne）：ワイングラスとぶどうの房
        float b = ObPedestal(0.10f, 0.05f, (Color){ 110, 30, 45, 255 });
        float r[] = { 0.06f, 0.06f, 0.01f, 0.008f, 0.008f, 0.04f, 0.07f, 0.075f, 0.065f }, y[] = { b, b + 0.01f, b + 0.02f, b + 0.03f, b + 0.16f, b + 0.20f, b + 0.27f, b + 0.34f, b + 0.40f };
        ObLathe(r, y, 9, 28, 0, OB_SILVER);
        ObCyl(0.066f, 0.0f, b + 0.25f, b + 0.25f, 28, 0, (Color){ 120, 20, 40, 255 });   // 中のワイン
        for (int k = 0; k < 12; k++) {   // ぶどう：下ほど少ない房
            int row = k < 4 ? 0 : k < 7 ? 1 : k < 9 ? 2 : k < 11 ? 3 : 4, idx = k - (row == 0 ? 0 : row == 1 ? 4 : row == 2 ? 7 : row == 3 ? 9 : 11);
            int cnt = row == 0 ? 4 : row == 1 ? 3 : row == 2 ? 2 : row == 3 ? 2 : 1;
            float x = 0.10f + (idx - (cnt - 1) * 0.5f) * 0.026f, yy = b + 0.16f - row * 0.024f;
            DrawSphere((Vector3){ x, yy, 0.03f }, 0.014f, MetalShade((Color){ 120, 60, 140, 255 }, (Vector3){ 0.4f, 0.6f, 0.7f }));
        }
        ObEllip((Vector3){ 0.10f, b + 0.19f, 0.03f }, 0.035f, 0.008f, 0.02f, 15.0f, 0, (Color){ 90, 140, 60, 255 });
        break; }
    case 20: {  // ナポリ・ファイナル（Vesuvio）：火山。黒い山、金の火口と立ちのぼる炎
        float b = ObPedestal(0.13f, 0.07f, OB_BLACK);
        float r[] = { 0.15f, 0.12f, 0.08f, 0.05f, 0.04f, 0.035f }, y[] = { b, b + 0.08f, b + 0.18f, b + 0.26f, b + 0.29f, b + 0.28f };
        ObLathe(r, y, 6, 28, 0, (Color){ 70, 62, 60, 255 });
        ObCyl(0.04f, 0.04f, b + 0.29f, b + 0.30f, 24, 0, OB_GOLD);
        for (int k = 0; k < 5; k++) {   // 炎：金の雫を上へ
            float a = k * 72.0f * DEG2RAD;
            ObEllip((Vector3){ cosf(a) * 0.02f, b + 0.37f + (k % 2) * 0.04f, sinf(a) * 0.02f }, 0.03f, 0.09f, 0.03f, cosf(a) * 12.0f, 0, k % 2 ? OB_GOLD : (Color){ 240, 150, 50, 255 });
        }
        for (int k = 0; k < 4; k++) { float a = k * 1.7f; ObTube((Vector3){ cosf(a) * 0.04f, b + 0.28f, sinf(a) * 0.04f }, (Vector3){ cosf(a) * 0.13f, b + 0.03f, sinf(a) * 0.13f }, 0.006f, OB_GOLD); }   // 溶岩の筋
        break; }
    default: {  // 予備：銀の杯
        float b = ObPedestal(0.09f, 0.06f, OB_BLACK);
        float r[] = { 0.03f, 0.02f, 0.06f, 0.10f, 0.11f }, y[] = { b, b + 0.12f, b + 0.20f, b + 0.32f, b + 0.40f };
        ObLathe(r, y, 5, 28, 0, OB_SILVER);
        break; }
    }
    rlPopMatrix();
}

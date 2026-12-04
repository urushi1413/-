// SWEET SPOT — コート・球種・難易度の表と、グローバルな設定
#include "game.h"

SurfaceType gSurface = SURF_HARD;

bool gCrouch = false;
bool  gLefty = false;
float gSpinMul = 1.0f;
float gSliceEdge = 0.0f;
float gErrMul = 1.0f;
float gRiseSkill = 0.0f;
float gRunBack = 0.0f;
bool  gWomen = false;
float gTimingTolMul = HUMAN_TIMING_TOL;
float gReachAdd = 0.0f;
// 選手の身長（cm、だいたい）
static const float PERSONA_HEIGHT[PERSONA_COUNT] = {
    185,                                       // 癖なしの AI（女子の試合では 175）
    185, 188, 185, 191,                        // フェデラー、ジョコビッチ、ナダル、マレー
    183, 191, 198, 193,                        // アルカラス、シナー、メドベデフ、キルギオス
    175, 176, 182, 175, 188, 166,              // ウィリアムズ、シフィオンテク、サバレンカ、ガウフ、シャラポワ、バーティ
    178, 198,                                  // 錦織、ズベレフ
};
float gHeightDelta = 0.0f;
bool gAllWhite = false;
int gLang = LANG_JA;   // 表示の言語（初めは日本語）
int   gYouPersona = 0;
char  gPlayerName[16] = "PLAYER";
char  gOppName[24] = "AI";
// ---- 自分の選手（選手作成）----
CustomPlayer gCustom = { { 5, 5, 5, 5, 5, 5 }, 0, CP_TYPE_BASE, false, false };   // 身長 0 = 標準（男子 185、女子 175）
Persona gCustomPersona;
static float CpX(int i) { return ((float)gCustom.lv[i] - 5.0f) / 5.0f; }   // 1〜10 を -0.8〜+1 に（5 が今までの「癖なし」）
void CustomRebuild(void)
{
    Persona p = PERSONAS[0];
    p.serveAdd = 12.0f * CpX(0);                       // サーブ：速さと安定
    p.serveSkillAdd = 0.06f * CpX(0);
    p.aggrAdd = 0.15f * CpX(1);                        // 強打（自分が打つ球の速さは YouPowerMul）
    p.speedAdd = 0.45f * CpX(2);                       // 足と守備
    p.reactionAdd = -0.03f * CpX(2);
    p.errMul = 1.0f - 0.22f * CpX(3);                  // 安定：ぶれの大きさ
    p.timingMul = 1.0f - 0.15f * CpX(3);
    p.volleySkill = Clamp(0.5f * CpX(4), 0.0f, 0.6f);          // ネット（5 で今までと同じ 0）
    p.netRushMul = 1.0f + 0.5f * CpX(4);
    p.clutch = Clamp(PERSONAS[0].clutch + 0.4f * CpX(5), 0.0f, 1.0f);   // 勝負強さ
    switch (gCustom.type) {
        case CP_TYPE_TOP:   p.spinMul = 1.25f; break;
        case CP_TYPE_SLICE: p.sliceEdge = 0.7f; p.backSlice = 0.6f; break;
        case CP_TYPE_RISE:  p.risingPref = 0.7f; break;
        case CP_TYPE_NET:   p.serveVolley = 0.5f; p.netRushMul += 0.5f; p.volleySkill = Clamp(p.volleySkill + 0.1f, 0.0f, 0.9f); break;
        default: break;
    }
    p.lefty = gCustom.lefty; p.oneHanded = gCustom.oneHanded;
    gCustomPersona = p;
}
#define CP_BONUS_MAX 15
#define CP_XP_PER_POINT 8
int CpPointsMax(void) { return CP_POINTS + (gCustom.bonus < 0 ? 0 : gCustom.bonus > CP_BONUS_MAX ? CP_BONUS_MAX : gCustom.bonus); }
void CustomAddXp(int xp)   // 育成：経験値がたまると割り振れる点数が 1 増える（最大 +15）
{
    gCustom.xp += xp;
    while (gCustom.xp >= CP_XP_PER_POINT && gCustom.bonus < CP_BONUS_MAX) { gCustom.xp -= CP_XP_PER_POINT; gCustom.bonus++; }
    if (gCustom.bonus >= CP_BONUS_MAX) gCustom.xp = 0;
    CustomSave();
}
int CustomPointsUsed(void) { int s = 0; for (int i = 0; i < CP_STATS; i++) s += gCustom.lv[i]; return s; }
float YouPowerMul(void) { return gYouPersona ? 1.0f : 1.0f + 0.08f * CpX(1); }
// 自分の選手の見た目（色）。0 番は標準
static const struct { Color c; const char *en, *ja; } CP_LOOKS[CPL_COUNT][10] = {
    { {{0},"STANDARD","標準"}, {{250,220,190,255},"FAIR","色白"}, {{236,196,158,255},"LIGHT","明るめ"}, {{210,160,120,255},"TAN","小麦色"},
      {{170,120,85,255},"OLIVE","褐色"}, {{120,78,55,255},"BROWN","濃い褐色"}, {{80,52,38,255},"DARK","黒褐色"} },
    { {{0},"STANDARD","標準"}, {{20,18,18,255},"BLACK","黒"}, {{70,45,30,255},"BROWN","茶"}, {{140,95,55,255},"LIGHT BROWN","明るい茶"},
      {{220,190,120,255},"BLONDE","金"}, {{160,70,35,255},"RED","赤毛"}, {{200,200,205,255},"SILVER","銀"}, {{40,70,160,255},"BLUE","青"}, {{220,90,150,255},"PINK","ピンク"} },
    { {{0},"STANDARD","標準"}, {{240,240,245,255},"WHITE","白"}, {{25,25,30,255},"BLACK","黒"}, {{35,60,140,255},"NAVY","紺"}, {{60,150,230,255},"SKY","水色"},
      {{200,40,45,255},"RED","赤"}, {{250,200,40,255},"YELLOW","黄"}, {{50,150,80,255},"GREEN","緑"}, {{240,120,40,255},"ORANGE","オレンジ"}, {{140,70,180,255},"PURPLE","紫"} },
    { {{0},"STANDARD","標準"}, {{245,245,248,255},"WHITE","白"}, {{25,25,30,255},"BLACK","黒"}, {{35,45,90,255},"NAVY","紺"}, {{130,130,140,255},"GREY","灰"},
      {{200,40,45,255},"RED","赤"}, {{50,110,70,255},"GREEN","緑"}, {{90,140,220,255},"BLUE","青"} },
    { {{0},"STANDARD","標準"}, {{25,25,30,255},"BLACK","黒"}, {{35,60,140,255},"NAVY","紺"}, {{200,40,45,255},"RED","赤"},
      {{250,200,40,255},"YELLOW","黄"}, {{60,200,120,255},"NEON GREEN","蛍光緑"}, {{240,120,40,255},"ORANGE","オレンジ"} },
};
int CustomLookCount(int item) { int n = 1; while (n < 10 && CP_LOOKS[item][n].en) n++; return n; }
Color CustomLookColor(int item) { int i = gCustom.look[item]; return (i > 0 && i < CustomLookCount(item)) ? CP_LOOKS[item][i].c : (Color){ 0 }; }
const char *CustomLookName(int item) { int i = gCustom.look[item]; if (i < 0 || i >= CustomLookCount(item)) i = 0; return gLang == LANG_JA ? CP_LOOKS[item][i].ja : CP_LOOKS[item][i].en; }
const Persona *YouPersonaP(void) { return gYouPersona ? &PERSONAS[gYouPersona % PERSONA_COUNT] : &gCustomPersona; }
static const char *CUSTOM_FILE = "sweetspot_player.txt";
void CustomLoad(void)
{
    StoreRestore(CUSTOM_FILE);
    FILE *f = fopen(SaveFile(CUSTOM_FILE), "r");
    if (f) {
        char key[32]; int v;
        while (fscanf(f, " %31[^=]=%d", key, &v) == 2) {
            if (!strncmp(key, "lv", 2) && key[2] >= '0' && key[2] < '0' + CP_STATS) gCustom.lv[key[2] - '0'] = Clamp(v, CP_LV_MIN, CP_LV_MAX);
            else if (!strcmp(key, "height")) gCustom.heightCm = v;
            else if (!strcmp(key, "type")) gCustom.type = ((v % CP_TYPE_COUNT) + CP_TYPE_COUNT) % CP_TYPE_COUNT;
            else if (!strcmp(key, "lefty")) gCustom.lefty = v != 0;
            else if (!strcmp(key, "one_handed")) gCustom.oneHanded = v != 0;
            else if (!strcmp(key, "xp")) gCustom.xp = v;
            else if (!strcmp(key, "bonus")) gCustom.bonus = v;
            else if (!strncmp(key, "look", 4) && key[4] >= '0' && key[4] < '0' + CPL_COUNT) gCustom.look[key[4] - '0'] = v >= 0 ? v : 0;
        }
        fclose(f);
    }
    if (CustomPointsUsed() > CpPointsMax()) for (int i = 0; i < CP_STATS; i++) gCustom.lv[i] = 5;   // 壊れた値は元に戻す
    CustomRebuild();
}
void CustomSave(void)
{
    if (gSeasonOwnsCustom) { SeasonSave(); return; }   // シーズン中：自分の選手はそのセーブに入れる
    FILE *f = fopen(SaveFile(CUSTOM_FILE), "w");
    if (!f) return;
    for (int i = 0; i < CP_STATS; i++) fprintf(f, "lv%d=%d\n", i, gCustom.lv[i]);
    fprintf(f, "height=%d\ntype=%d\nlefty=%d\none_handed=%d\n", gCustom.heightCm, gCustom.type, gCustom.lefty ? 1 : 0, gCustom.oneHanded ? 1 : 0);
    for (int i = 0; i < CPL_COUNT; i++) fprintf(f, "look%d=%d\n", i, gCustom.look[i]);
    fprintf(f, "xp=%d\nbonus=%d\n", gCustom.xp, gCustom.bonus);
    fclose(f);
    StorePersist(CUSTOM_FILE);
}
const char *YouName(void) { return gYouPersona ? PERSONAS[gYouPersona].shortName : (gPlayerName[0] ? gPlayerName : "PLAYER"); }
float gYouRage = 0.0f;
float gServeAdd = 0.0f, gServeErrMul = 1.0f, gServeSpeedK = 1.0f;
void RestoreHumanContact(void)
{
    gTimingTolMul = HUMAN_TIMING_TOL;
    gReachAdd = HeightDelta(gYouPersona) * REACH_PER_CM;
    gHeightDelta = HeightDelta(gYouPersona);
}
void ApplyHumanTraits(void)
{
    const Persona *pp = YouPersonaP();
    gLefty = pp->lefty; gSpinMul = pp->spinMul; gSliceEdge = pp->sliceEdge;
    gRiseSkill = fmaxf(pp->risingPref, 0.0f);
    const Mental *mm = &MENTAL[gYouPersona % PERSONA_COUNT];
    float ck = pp->clutch * gPointImportance + (gDecidingSet ? mm->decider * (0.5f + 0.5f * gPointImportance) : 0.0f);
    gErrMul = Clamp(pp->errMul * (1.0f - 0.40f * ck)                               // 勝負強い選手は大事なポイントでミスが減る（弱い選手は増える）
                    * Clamp(1.0f - 1.2f * pp->surfSpeed[gSurface], 0.5f, 1.6f),   // 得意なコートほどミスが減る
                    0.6f, 1.4f)                                                  // 自分が使うときは 0.6〜1.4 倍に収める
             * (1.0f + YOU_RAGE_ERR * gYouRage)                                  // ラケットを叩きつけて燃えている：ミスが増える
             * (1.0f + 0.15f * gFatigueK)                                        // シーズン：疲れているとミスが増える
             * gPlanErrMul;                                                       // シーズン：作戦（守り重視は減り、攻撃重視は増える）
    gServeAdd = pp->serveAdd + YOU_RAGE_SERVE * gYouRage;
    gServeErrMul = Clamp(1.0f - 2.0f * pp->serveSkillAdd, 0.6f, 1.4f) * (1.0f + 0.8f * mm->dfNerves * gPointImportance);   // 緊張でサーブがぶれる
    RestoreHumanContact();
}
float PlayerRunSpeed(void)
{
    const Persona *pp = YouPersonaP();
    return (PLAYER_SPEED + pp->speedAdd + pp->surfSpeed[gSurface] + RAGE_SPEED * gYouRage) * (1.0f - HEIGHT_SPEED_PER_CM * HeightDelta(gYouPersona))   // 燃えていると少し速い
           * (1.0f - 0.08f * gFatigueK);   // シーズン：疲れていると足が重い
}
float HumanServeHeightK(void) { return 1.0f + HeightDelta(gYouPersona) / 185.0f; }
// ツアーごとの選手の並び
static const int MEN_IDS[] = { 1, 2, 3, 4, 5, 6, 7, 8, 15, 16 };
static const int WOMEN_IDS[] = { 9, 10, 11, 12, 13, 14 };
int TourPersonaCount(bool women) { return women ? (int)(sizeof(WOMEN_IDS) / sizeof(int)) : (int)(sizeof(MEN_IDS) / sizeof(int)); }
int TourPersonaAt(bool women, int i) { int n = TourPersonaCount(women); i = ((i % n) + n) % n; return women ? WOMEN_IDS[i] : MEN_IDS[i]; }
int TourPersonaIndex(bool women, int p) { for (int i = 0; i < TourPersonaCount(women); i++) if (TourPersonaAt(women, i) == p) return i; return 0; }
float HeightDelta(int persona) { return persona < 0 ? 0.0f : PersonaHeight(persona) - (gWomen ? 175.0f : 185.0f); }
float PersonaHeight(int persona)
{
    if (persona <= 0) return (persona == 0 && gCustom.heightCm > 0) ? (float)gCustom.heightCm : (gWomen ? 175.0f : 185.0f);   // 0 = 自分の選手（身長を決めていれば）
    return PERSONA_HEIGHT[persona % PERSONA_COUNT];
}   // 上がり際の球の跳ね上がりを面で抑える上手さ（0〜1）
bool  gRuleNetTouch = true;   // ルール（設定 → ルール）
bool  gRuleBodyShot = true;
bool  gHumanShot = false;
float gPointImportance = 0.0f;     // 自分の打球を評価している間だけ、しゃがんでいれば true
bool gCasual = false;     // 自分の打球を評価している間だけ、簡単モードなら true

const Surface SURFACES[SURF_COUNT] = {
    //                       mu     e   めり込み 滑りの減速 滑れる速さ
    [SURF_HARD]  = { "HARD",  0.60f, 0.77f, 1.00f, 7.0f, 3.0f, { 40, 90, 160, 255 },  { 40, 110, 80, 255 },  { 245, 245, 245, 255 } },
    [SURF_CLAY]  = { "CLAY",  0.86f, 0.84f, 0.88f, 4.5f, 2.0f, { 196, 98, 52, 255 },  { 170, 85, 45, 255 },   { 245, 240, 230, 255 } },
    [SURF_GRASS] = { "GRASS", 0.30f, 0.65f, 1.00f, 9.0f, 3.5f, { 70, 140, 60, 255 },  { 55, 115, 50, 255 },   { 250, 250, 250, 255 } },
};

float gSurfK = 1.0f;
static float SurfLerp(float h, float v) { return h + (v - h) * gSurfK; }
float SurfMu(void)   { return SurfLerp(SURFACES[SURF_HARD].mu, SURFACES[gSurface].mu); }
float SurfE(void)    { return SurfLerp(SURFACES[SURF_HARD].e, SURFACES[gSurface].e); }
float SurfKeep(void) { return SurfLerp(SURFACES[SURF_HARD].keep, SURFACES[gSurface].keep); }
const char *STYLE_NAMES[STYLE_COUNT] = { "REAL", "CASUAL" };

// 最後の 2 つ：タイミングの許容幅の倍率、リーチの上乗せ（m）
const ShotSpec SHOTS[SHOT_COUNT] = {
    //                     name         km/h            rpm               高さ(理想,許容) 距離許容 深さ(普通, S, W)    高い弾道 固定角  （末尾：タイミング許容, リーチ, 上の幅）
    [SHOT_FLAT]      = { "FLAT DRIVE", 130.0f, 175.0f, 2300.0f, 2900.0f, 1.20f, 0.60f, 0.60f,  -9.0f, -6.0f, -10.3f, false, 0.0f, RAYWHITE, 0.80f, 0.00f , 0.50f },
    [SHOT_TOP]       = { "TOPSPIN",  105.0f, 155.0f,  2600.0f,  3600.0f, 1.00f, 0.80f, 0.80f,  -9.0f, -6.0f, -10.3f, false, 0.0f, (Color){ 255, 200, 40, 255 }, 1.00f, 0.00f , 0.25f },
    [SHOT_SLICE]     = { "SLICE",     75.0f, 120.0f, -1200.0f, -2200.0f, 0.75f, 1.00f, 1.10f,  -9.0f, -6.0f, -10.3f, false, 0.0f, (Color){ 80, 220, 255, 255 }, 1.30f, 0.25f , 0.30f },
    [SHOT_SLICE_LOB] = { "SLICE LOB", 50.0f,  65.0f,  -800.0f, -1500.0f, 0.80f, 1.00f, 1.10f, -9.5f, -7.5f, -10.0f, true, 50.0f, (Color){ 150, 160, 255, 255 }, 1.40f, 0.30f , 0.30f },
    [SHOT_TOP_LOB]   = { "TOP LOB",   60.0f,  90.0f,  2000.0f,  3500.0f, 1.00f, 0.80f, 0.80f, -9.5f, -7.5f, -10.0f, false, 40.0f, (Color){ 255, 130, 40, 255 }, 1.00f, 0.00f , 0.25f },
    [SHOT_DROP]      = { "DROP",       0.0f,   0.0f, -1500.0f, -2500.0f, 0.90f, 0.90f, 0.90f,  -2.5f, -1.8f,  -4.0f, false, 28.0f, (Color){ 200, 120, 255, 255 }, 1.10f, 0.10f , 0.30f },
};

// 選手の見た目：髪、ショーツ、ヘッドバンド（なしは a=0）、優雅さ
static void ApplyCustomColors(SwingAnim *a)   // 自分の選手：選んだ色（標準ならそのまま）
{
    Color c;
    if ((c = CustomLookColor(CPL_SKIN)).a) a->skin = c;
    if ((c = CustomLookColor(CPL_HAIR)).a) a->hair = c;
    if ((c = CustomLookColor(CPL_SHORTS)).a && !gAllWhite) a->shorts = c;
    if ((c = CustomLookColor(CPL_SHOES)).a) a->shoe = c;
}
int gOppLookSeed = -1;
int NameSeed(const char *s) { unsigned h = 2166136261u; for (; s && *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return (int)(h & 0x7fffffff); }   // 架空の相手の見た目の種（名前から。-1 = 使わない）
// 架空の選手の見た目：名前の種から、肌・髪の色・髪型・服・靴・ヘッドバンド・ひげ・身長・体つきを決める
static void ApplyOppLook(SwingAnim *a, int seed)
{
    unsigned h = (unsigned)seed * 2654435761u;
    #define PICK(n) ((int)((h = h * 1103515245u + 12345u) >> 16) % (n))
    static const Color SK[] = { { 250, 222, 196, 255 }, { 236, 196, 158, 255 }, { 214, 168, 128, 255 }, { 184, 132, 94, 255 }, { 140, 96, 66, 255 }, { 100, 66, 46, 255 } };
    static const Color HR[] = { { 22, 18, 18, 255 }, { 60, 40, 28, 255 }, { 105, 72, 45, 255 }, { 150, 110, 70, 255 }, { 215, 185, 120, 255 }, { 165, 75, 40, 255 } };
    static const Color SO[] = { { 245, 245, 248, 255 }, { 25, 25, 30, 255 }, { 35, 45, 90, 255 }, { 130, 130, 140, 255 } };
    static const Color SHOE[] = { { 0 }, { 0 }, { 25, 25, 30, 255 }, { 35, 60, 140, 255 }, { 200, 40, 45, 255 }, { 60, 200, 120, 255 } };
    a->skin = SK[PICK(6)];
    a->hair = HR[PICK(6)];
    if (!gAllWhite) a->shorts = SO[PICK(4)];
    a->shoe = SHOE[PICK(6)];
    a->headband = PICK(5) == 0 ? (Color){ 250, 250, 250, 255 } : (Color){ 0 };
    if (a->female) { static const int HS[] = { HS_PONY, HS_PONY, HS_BUN }; a->hairStyle = HS[PICK(3)]; a->beard = 0.0f; }
    else { static const int HS[] = { HS_SHORT, HS_SWEPT, HS_CURLY_SHORT, HS_FADE, HS_SPIKY, HS_CURLY }; a->hairStyle = HS[PICK(6)]; a->beard = PICK(4) == 0 ? 0.3f + 0.1f * PICK(4) : 0.0f; }
    float hgt = (gWomen ? 165.0f : 175.0f) + PICK(26);   // 男子 175〜200、女子 165〜190 cm
    a->scale = hgt / 185.0f;
    a->bBulk = 0.92f + 0.04f * PICK(5); a->bArm = 0.94f + 0.03f * PICK(5); a->bLeg = a->bArm; a->bShoulder = 0.95f + 0.03f * PICK(4);
    #undef PICK
}
Color OppShirtFor(int seed)
{
    static const Color SH[] = { { 240, 240, 245, 255 }, { 25, 25, 30, 255 }, { 35, 60, 140, 255 }, { 60, 150, 230, 255 }, { 200, 40, 45, 255 }, { 250, 200, 40, 255 },
                                { 50, 150, 80, 255 }, { 240, 120, 40, 255 }, { 140, 70, 180, 255 }, { 230, 90, 150, 255 }, { 30, 130, 130, 255 }, { 120, 120, 130, 255 } };
    if (gAllWhite) return (Color){ 248, 248, 250, 255 };
    return SH[((unsigned)seed * 2246822519u >> 20) % 12];
}
void ApplyLook(SwingAnim *a, int persona)
{
    static const struct { Color hair, shorts, band; float grace; int fhStyle; } LOOK[PERSONA_COUNT] = {
        { {  70,  50,  35, 255 }, {  40,  50,  90, 255 }, { 0 },                    0.0f, 0 },   // AI（癖なし）
        { {  60,  42,  30, 255 }, { 245, 245, 248, 255 }, { 250, 250, 250, 255 },   1.0f, 0 },   // フェデラー：白いヘッドバンド、大きく優雅なフォロースルー
        { {  28,  24,  24, 255 }, {  30,  40,  80, 255 }, { 0 },                    0.3f, 0 },   // ジョコビッチ
        { {  45,  32,  24, 255 }, {  45,  45,  55, 255 }, { 245, 245, 245, 255 },   0.0f, 1 },   // ナダル：バンダナ、頭の上へ振り上げるフォア
        { { 105,  72,  45, 255 }, {  30,  30,  35, 255 }, { 0 },                    0.2f, 0 },   // マレー
            { {  50,  35,  25, 255 }, { 245, 245, 248, 255 }, { 0 },                    0.2f, 0 },   // アルカラス
        { { 200,  90,  40, 255 }, {  30,  30,  35, 255 }, { 0 },                    0.2f, 0 },   // シナー：赤毛
        { { 110,  80,  55, 255 }, {  30,  40,  70, 255 }, { 0 },                    0.0f, 0 },   // メドベデフ
        { {  25,  20,  20, 255 }, {  30,  30,  35, 255 }, { 250, 250, 250, 255 },   0.3f, 0 },   // キルギオス：ヘッドバンド
        { {  25,  20,  20, 255 }, {  30,  30,  35, 255 }, { 0 },                    0.2f, 0 },   // ウィリアムズ
        { {  90,  60,  40, 255 }, { 245, 245, 248, 255 }, { 250, 250, 250, 255 },   0.2f, 0 },   // シフィオンテク：キャップ代わりのバンド
        { {  90,  60,  40, 255 }, {  30,  30,  35, 255 }, { 0 },                    0.1f, 0 },   // サバレンカ
        { {  30,  25,  20, 255 }, { 245, 245, 248, 255 }, { 0 },                    0.3f, 0 },   // ガウフ
        { { 220, 190, 120, 255 }, { 245, 245, 248, 255 }, { 0 },                    0.4f, 0 },   // シャラポワ：金髪
        { {  70,  50,  35, 255 }, {  40,  60, 100, 255 }, { 250, 250, 250, 255 },   0.5f, 0 },   // バーティ
        { {  20,  18,  18, 255 }, {  30,  30,  35, 255 }, { 0 },                    0.3f, 0 },   // 錦織
        { { 205, 175, 110, 255 }, { 245, 245, 248, 255 }, { 0 },                    0.2f, 0 },   // ズベレフ：金髪
};
    // 肌の色（だいたい）
    static const Color SKIN[PERSONA_COUNT] = {
        { 236, 196, 158, 255 },
        { 238, 200, 165, 255 }, { 232, 192, 155, 255 }, { 214, 165, 120, 255 }, { 240, 205, 175, 255 },   // フェデラー、ジョコビッチ、ナダル、マレー
        { 215, 168, 125, 255 }, { 242, 208, 180, 255 }, { 240, 205, 175, 255 }, { 200, 145, 105, 255 },   // アルカラス、シナー、メドベデフ、キルギオス
        { 110,  70,  50, 255 }, { 240, 205, 175, 255 }, { 238, 200, 165, 255 }, { 120,  78,  55, 255 },   // ウィリアムズ、シフィオンテク、サバレンカ、ガウフ
        { 242, 210, 185, 255 }, { 210, 160, 120, 255 },                                                   // シャラポワ、バーティ
        { 226, 190, 150, 255 }, { 242, 210, 185, 255 },                                                   // 錦織、ズベレフ
    };
    a->scale = PersonaHeight(persona) / 185.0f;
    a->lookId = persona;
    if (persona < 0) {   // 人間：紺のショーツ
        a->hair = (Color){ 40, 30, 25, 255 }; a->shorts = (Color){ 35, 45, 90, 255 }; a->headband = (Color){ 0 }; a->grace = 0.3f; a->fhStyle = 0; a->female = gWomen; a->skin = (Color){ 0 }; a->shoe = (Color){ 0 };
        if (gAllWhite) a->shorts = (Color){ 245, 245, 248, 255 };
        a->hairStyle = gWomen ? HS_PONY : HS_SHORT; a->beard = 0.0f; a->hat = 0;
        a->eyeCol = (Color){ 95, 62, 38, 255 }; a->faceH = a->faceW = a->jaw = a->noseK = 1.0f;
        a->bShoulder = a->bBulk = a->bArm = a->bLeg = a->bWaist = 1.0f;
        ApplyCustomColors(a);
        return;
    }
    persona %= PERSONA_COUNT;
    a->female = PERSONAS[persona].female || (persona == 0 && gWomen);
    a->hair = LOOK[persona].hair; a->shorts = LOOK[persona].shorts; a->headband = LOOK[persona].band; a->grace = LOOK[persona].grace; a->fhStyle = LOOK[persona].fhStyle; a->skin = SKIN[persona]; a->shoe = (Color){ 0 };
    {   // 髪型・ひげ・かぶりもの（選手ごと）
        static const struct { int hs; float beard; int hat; } HAIR[PERSONA_COUNT] = {
            { HS_SHORT, 0.0f, 0 },        // 癖なし
            { HS_SWEPT, 0.0f, 0 },        // フェデラー：横に流した髪＋ヘッドバンド
            { HS_SHORT, 0.25f, 0 },       // ジョコビッチ：短髪、うっすら無精ひげ
            { HS_NADAL, 0.0f, 0 },        // ナダル：バンダナからはみ出す髪（ひげなし）
            { HS_CURLY_SHORT, 0.45f, 0 }, // マレー：短い巻き毛、無精ひげ
            { HS_CURLY_SHORT, 0.0f, 0 },  // アルカラス：前が高い巻き毛
            { HS_CURLY, 0.0f, 0 },        // シナー：もじゃもじゃの赤毛
            { HS_SHORT, 0.0f, 0 },        // メドベデフ：短髪
            { HS_FADE, 0.60f, 0 },        // キルギオス：横を刈り上げ、ひげ
            { HS_BUN, 0.0f, 0 },          // ウィリアムズ：まとめ髪
            { HS_PONY, 0.0f, 1 },         // シフィオンテク：キャップとポニーテール
            { HS_PONY, 0.0f, 0 },         // サバレンカ：ポニーテール
            { HS_BUN, 0.0f, 0 },          // ガウフ：編み込みをまとめる
            { HS_PONY, 0.0f, 2 },         // シャラポワ：サンバイザーとポニーテール
            { HS_PONY, 0.0f, 0 },         // バーティ：ポニーテール
            { HS_SPIKY, 0.0f, 0 },        // 錦織：立てた短髪
            { HS_SWEPT, 0.0f, 0 },        // ズベレフ：金髪を横に流す
        };
        a->hairStyle = HAIR[persona].hs; a->beard = HAIR[persona].beard; a->hat = HAIR[persona].hat;
        if (persona == 0) a->hairStyle = gWomen ? HS_PONY : HS_SHORT;
        a->hatCol = (Color){ 248, 248, 250, 255 };
    }
    {   // 顔の形と目の色（写真から見た目で。縦長さ・横幅・あごの張り・鼻の長さ）
        const Color BRN = { 95, 62, 38, 255 }, DBR = { 60, 38, 25, 255 }, HAZ = { 120, 95, 50, 255 },
                    GRN = { 85, 120, 75, 255 }, BLU = { 70, 115, 165, 255 }, GRY = { 105, 125, 140, 255 };
        static const struct { float h, w, jaw, nose; int eye; } FACE[PERSONA_COUNT] = {   // 男子（0〜8）
            { 1.00f, 1.00f, 1.00f, 1.00f, 0 },   // 癖なし
            { 1.08f, 0.96f, 0.98f, 1.25f, 0 },   // フェデラー：面長、鼻が高い、茶
            { 1.08f, 0.95f, 0.95f, 1.20f, 3 },   // ジョコビッチ：面長、細いあご、緑がかったヘーゼル
            { 1.03f, 1.02f, 1.08f, 1.10f, 1 },   // ナダル：四角く張ったあご、こげ茶
            { 1.09f, 0.95f, 0.95f, 1.05f, 4 },   // マレー：面長、青
            { 1.04f, 0.99f, 1.05f, 1.00f, 0 },   // アルカラス：しっかりしたあご、茶
            { 1.07f, 0.93f, 0.92f, 1.10f, 4 },   // シナー：細面、青
            { 1.12f, 0.92f, 0.92f, 1.20f, 5 },   // メドベデフ：とても面長で細い、灰色がかった青
            { 1.03f, 1.03f, 1.06f, 1.05f, 0 },   // キルギオス：横幅があり、あごが張る、茶
        };
        static const struct { float h, w, jaw, nose; int eye; } F2[PERSONA_COUNT] = {   // 女子（9〜14）と錦織・ズベレフ
            { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 }, { 0 },
            { 1.00f, 1.04f, 1.06f, 1.00f, 1 },   // ウィリアムズ：横幅があり、あごが張る、こげ茶
            { 1.02f, 0.97f, 0.95f, 0.95f, 2 },   // シフィオンテク：卵形、ヘーゼル
            { 1.03f, 1.00f, 1.04f, 0.95f, 3 },   // サバレンカ：しっかりしたあご、緑がかったヘーゼル
            { 1.03f, 0.97f, 0.96f, 0.95f, 1 },   // ガウフ：卵形、こげ茶
            { 1.08f, 0.95f, 0.97f, 1.00f, 3 },   // シャラポワ：面長、緑
            { 0.99f, 1.00f, 1.00f, 0.90f, 2 },   // バーティ：丸め、ヘーゼル
            { 1.00f, 1.00f, 0.98f, 0.85f, 1 },   // 錦織：丸め、鼻は小さめ、こげ茶
            { 1.10f, 0.94f, 0.98f, 1.10f, 4 },   // ズベレフ：面長、青
        };
        float h, w, jw, ns; int e;
        if (persona >= 9) { h = F2[persona].h; w = F2[persona].w; jw = F2[persona].jaw; ns = F2[persona].nose; e = F2[persona].eye; }
        else { h = FACE[persona].h; w = FACE[persona].w; jw = FACE[persona].jaw; ns = FACE[persona].nose; e = FACE[persona].eye; }
        const Color EC[6] = { BRN, DBR, HAZ, GRN, BLU, GRY };
        a->faceH = h; a->faceW = w; a->jaw = jw; a->noseK = ns; a->eyeCol = EC[e];
        if (persona == 13) a->eyeCol = (Color){ 80, 125, 85, 255 };   // シャラポワは緑がはっきり
    }
    {   // 体つき（肩幅・胴の厚み・腕・脚・腰回り）。身長は別（scale）
        static const float BODY[PERSONA_COUNT][5] = {
            { 1.00f, 1.00f, 1.00f, 1.00f, 1.00f },   // 癖なし
            { 1.00f, 1.00f, 1.00f, 1.00f, 1.00f },   // フェデラー：標準的なアスリート体型
            { 0.97f, 0.90f, 0.90f, 0.92f, 0.92f },   // ジョコビッチ：細身でしなやか
            { 1.08f, 1.12f, 1.24f, 1.10f, 1.00f },   // ナダル：筋肉質、太い腕
            { 0.98f, 0.94f, 0.95f, 0.96f, 0.95f },   // マレー：やや細身
            { 1.05f, 1.08f, 1.10f, 1.12f, 1.00f },   // アルカラス：がっしり、太い脚
            { 0.92f, 0.86f, 0.85f, 0.88f, 0.88f },   // シナー：とても細い
            { 0.94f, 0.86f, 0.86f, 0.88f, 0.90f },   // メドベデフ：ひょろ長い
            { 1.08f, 1.12f, 1.10f, 1.06f, 1.08f },   // キルギオス：肩幅が広く、厚みがある
            { 1.08f, 1.15f, 1.15f, 1.15f, 1.08f },   // ウィリアムズ：力強い体
            { 1.00f, 1.00f, 1.00f, 1.04f, 0.96f },   // シフィオンテク：引き締まった体、強い脚
            { 1.06f, 1.08f, 1.10f, 1.08f, 1.00f },   // サバレンカ：肩幅が広く、力強い
            { 0.97f, 0.92f, 0.92f, 0.95f, 0.92f },   // ガウフ：細身で手足が長い
            { 0.96f, 0.92f, 0.92f, 0.94f, 0.92f },   // シャラポワ：細身
            { 1.00f, 1.03f, 1.02f, 1.06f, 0.98f },   // バーティ：小柄でがっしり
            { 0.97f, 0.96f, 0.96f, 1.00f, 0.96f },   // 錦織：小柄で引き締まった体
            { 0.98f, 0.92f, 0.92f, 0.94f, 0.94f },   // ズベレフ：細身で長身
        };
        #define BX(v) (1.0f + 1.6f * ((v) - 1.0f))   // 差を 1.6 倍に（遠くから見ても分かるように）
        a->bShoulder = BX(BODY[persona][0]); a->bBulk = BX(BODY[persona][1]); a->bArm = BX(BODY[persona][2]); a->bLeg = BX(BODY[persona][3]); a->bWaist = BX(BODY[persona][4]);
        #undef BX
    }
    if (gAllWhite) {   // ウィンブルドン：服は白だけ
        a->shorts = (Color){ 245, 245, 248, 255 };
        if (a->headband.a) a->headband = (Color){ 250, 250, 250, 255 };
    }
    if (persona == 0 && gOppLookSeed >= 0) ApplyOppLook(a, gOppLookSeed);   // 架空の選手：名前ごとに見た目を変える
}
Color PersonaShirt(int persona) { if (persona == 0 && gOppLookSeed >= 0) return OppShirtFor(gOppLookSeed); return gAllWhite ? (Color){ 248, 248, 250, 255 } : PERSONAS[persona].shirt; }
// 自分のシャツ：選手を使っていればその選手の色、自分の選手なら選んだ色（標準は白）
Color YouShirt(void) { Color c; if (gYouPersona) return PersonaShirt(gYouPersona); if (gAllWhite) return (Color){ 248, 248, 250, 255 }; return (c = CustomLookColor(CPL_SHIRT)).a ? c : (Color){ 240, 240, 245, 255 }; }

// 小さな版の表示：版の番号と、BUILD_ID のコミットと日付（時刻とブランチは省く）。git がないときは版の番号だけ
const char *VersionLabel(void)
{
    static char b[64];
    if (b[0]) return b;
    const char *id = BUILD_ID;
    char hash[16] = { 0 }, date[8] = { 0 };
    if (strcmp(id, "unknown") && sscanf(id, "%15s %7s", hash, date) == 2) {
        size_t hl = strlen(hash); if (hl > 0 && hash[hl - 1] == '+') hash[hl - 1] = 0;   // 手元の変更の印は出さない
        snprintf(b, sizeof(b), "v%s  %s %s", GAME_VERSION, hash, date);
    } else snprintf(b, sizeof(b), "v%s", GAME_VERSION);
    return b;
}

// 読み込み中の画面のヒント（起動・新しいシーズン）
#define N_HINTS 12
int LoadingHintCount(void) { return N_HINTS; }
const char *LoadingHint(int i)
{
    static const char *EN[N_HINTS] = {
        "Meet the ball in front of you at waist height - that's the sweet spot.",
        "Topspin dips into the court. Slice stays low and skids.",
        "Clay is slow with a high bounce. Grass is fast and low.",
        "A lob beats a player rushing the net. A drop shot works when they're deep.",
        "F1 changes the screen info, F2 the guides.",
        "Season: rest weeks clear fatigue. Don't play every event.",
        "Season: the draw screen shows the points you must defend from last year.",
        "Season: taunt a rival in the press room and the next meeting becomes a grudge match.",
        "Season: smashing a racket hurts your reputation - and sponsors notice.",
        "Season: \"key points only\" lets you play just the break, set and match points.",
        "Season: press F on a news article to save it as a front page image.",
        "Season: retired greats - and your past careers - can be challenged in exhibitions.",
    };
    static const char *JA[N_HINTS] = {
        "体の前、腰の高さで打つ。そこが芯（スイートスポット）",
        "トップスピンはコートに沈む。スライスは低く滑る",
        "クレーは遅く高く弾む。芝は速く低い",
        "ネットに出てきた相手にはロブ。下がっている相手にはドロップ",
        "F1 で画面の表示、F2 でガイドを切り替えられる",
        "シーズン：休む週で疲れが取れる。全部の大会に出なくていい",
        "シーズン：組み合わせ表に、去年から守るポイントが出る",
        "シーズン：記者会見で挑発すると、次の対戦は因縁の対決に",
        "シーズン：ラケットを叩き壊すと評判が下がる。スポンサーも見ている",
        "シーズン：「見どころだけプレイ」でブレーク・セット・マッチポイントだけ打てる",
        "シーズン：ニュースの記事で F を押すと、新聞の一面の画像で保存",
        "シーズン：引退した名選手と過去のあなたに、エキシビションで挑める",
    };
    i = ((i % N_HINTS) + N_HINTS) % N_HINTS;
    return gLang == LANG_JA ? JA[i] : EN[i];
}

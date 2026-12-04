// SWEET SPOT — シーズン（1 年・21 大会）。製品版だけ
//   予定表から出る大会を選ぶ（休むこともできる）。ポイントはその大会の直近 1 回分（去年の分は、今年その大会が来ると入れ替わる）
//   ほかの選手も、自分が出ない大会を含めて全部の大会に出てポイントを取る（裏で結果を決める）
//   32 人（グランドスラム・マスターズ）は上位 28 人がそのまま本戦、16 人（500）は上位 14 人。足りなければ予選 1 試合
//   疲れ：試合でたまり、休むと戻る。たまりすぎるとけが（棄権して、次の大会を休む）
#include "game.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

Season gSeason;
float gFatigueK = 0.0f;   // 今の試合の疲れの効き（0〜1。シーズンの試合だけ）

typedef struct { const char *name, *court, *placeEn, *placeJa; int surface, tier, size; } SeasonEvent;
// tier：0 グランドスラム、1 マスターズ、2 500、3 ファイナル
static const SeasonEvent EV[SEASON_EVENTS] = {
    { "GOLD COAST INTERNATIONAL",    "Surfside Court",          "GOLD COAST, AUSTRALIA  -  JAN",  "ゴールドコースト（オーストラリア）  -  1 月",  SURF_HARD,  2, 16 },
    { "SYDNEY OPEN",                 "Southern Cross Arena",    "SYDNEY, AUSTRALIA  -  JAN",      "シドニー（オーストラリア）  -  1 月",          SURF_HARD,  0, 32 },
    { "UTRECHT INDOOR",              "Canal Court",             "UTRECHT, NETHERLANDS  -  FEB",   "ユトレヒト（オランダ）  -  2 月・室内",        SURF_HARD,  2, 16 },
    { "PALM SPRINGS MASTERS",        "Desert Bloom Stadium",    "PALM SPRINGS, USA  -  MAR",      "パームスプリングス（アメリカ）  -  3 月",      SURF_HARD,  1, 32 },
    { "TAMPA BAY MASTERS",           "Bayfront Stadium",        "TAMPA BAY, USA  -  MAR",         "タンパベイ（アメリカ）  -  3 月",              SURF_HARD,  1, 32 },
    { "NICE RIVIERA MASTERS",        "Court des Anges",         "NICE, FRANCE  -  APR",           "ニース（フランス）  -  4 月",                  SURF_CLAY,  1, 32 },
    { "VALENCIA OPEN",               "Pista Turia",             "VALENCIA, SPAIN  -  APR",        "バレンシア（スペイン）  -  4 月",              SURF_CLAY,  2, 16 },
    { "SEVILLE MASTERS",             "Pista Giralda",           "SEVILLE, SPAIN  -  MAY",         "セビリア（スペイン）  -  5 月",                SURF_CLAY,  1, 32 },
    { "FLORENCE MASTERS",            "Campo Arno",              "FLORENCE, ITALY  -  MAY",        "フィレンツェ（イタリア）  -  5 月",            SURF_CLAY,  1, 32 },
    { "LYON OPEN",                   "Court Lumiere",           "LYON, FRANCE  -  MAY / JUN",     "リヨン（フランス）  -  5〜6 月",               SURF_CLAY,  0, 32 },
    { "COLOGNE GRASS OPEN",          "Rhine Court",             "COLOGNE, GERMANY  -  JUN",       "ケルン（ドイツ）  -  6 月",                    SURF_GRASS, 2, 16 },
    { "MANCHESTER CHAMPIONSHIPS",    "Northern Court",          "MANCHESTER, UK  -  JUN",         "マンチェスター（イギリス）  -  6 月",          SURF_GRASS, 2, 16 },
    { "EDINBURGH LAWN CHAMPIONSHIPS","The Thistle Court",       "EDINBURGH, UK  -  JUL",          "エディンバラ（イギリス）  -  7 月",            SURF_GRASS, 0, 32 },
    { "VANCOUVER MASTERS",           "Pacific Court",           "VANCOUVER, CANADA  -  AUG",      "バンクーバー（カナダ）  -  8 月",              SURF_HARD,  1, 32 },
    { "CHICAGO MASTERS",             "Lakeshore Stadium",       "CHICAGO, USA  -  AUG",           "シカゴ（アメリカ）  -  8 月",                  SURF_HARD,  1, 32 },
    { "BOSTON OPEN",                 "Harbor Lights Stadium",   "BOSTON, USA  -  AUG / SEP",      "ボストン（アメリカ）  -  8〜9 月",             SURF_HARD,  0, 32 },
    { "XI'AN MASTERS",               "Terracotta Court",        "XI'AN, CHINA  -  OCT",           "西安（中国）  -  10 月",                       SURF_HARD,  1, 32 },
    { "OSAKA OPEN",                  "Naniwa Court",            "OSAKA, JAPAN  -  OCT",           "大阪（日本）  -  10 月",                       SURF_HARD,  2, 16 },
    { "SALZBURG INDOORS",            "Mozart Court",            "SALZBURG, AUSTRIA  -  OCT",      "ザルツブルク（オーストリア）  -  10 月・室内", SURF_HARD,  2, 16 },
    { "BORDEAUX INDOOR MASTERS",     "Court Garonne",           "BORDEAUX, FRANCE  -  NOV",       "ボルドー（フランス）  -  11 月・室内",         SURF_HARD,  1, 32 },
    { "NAPLES FINALS",               "Arena Vesuvio",           "NAPLES, ITALY  -  NOV",          "ナポリ（イタリア）  -  11 月・室内",           SURF_HARD,  3, 8 },
};
// 勝った数ごとのポイント（0 勝 = 初戦負け）
static const short PTS_SLAM[6]    = { 90, 180, 360, 720, 1200, 2000 };
static const short PTS_MASTERS[6] = { 45, 90, 180, 360, 600, 1000 };
static const short PTS_500[5]     = { 45, 90, 180, 300, 500 };
static const short PTS_FINALS[4]  = { 200, 400, 800, 1500 };
#define QUAL_POINTS 10   // 予選で負けた

// 架空の選手の名前（名と姓を組み合わせる）
static const char *FN_M[] = { "Adrian", "Bastian", "Callum", "Dario", "Emil", "Fabian", "Gael", "Henrik", "Ilya", "Joaquin", "Kasper", "Lorenzo",
                              "Milan", "Nils", "Oskar", "Pablo", "Quentin", "Rafael", "Soren", "Tobias", "Ugo", "Viktor", "Wout", "Yannick",
                              "Anders", "Bruno", "Cedric", "Damir", "Enzo", "Filip", "Gustavo", "Hamish", "Ivo", "Jonas", "Kai", "Leandro", "Mats", "Nicolas", "Oliver", "Petr" , "Rui", "Sami", "Teo", "Ulrich", "Valentin", "Wilhelm", "Xavier", "Yuri", "Zoltan", "Benedikt" };
static const char *LN_M[] = { "Albrecht", "Barros", "Coelho", "Dubois", "Engstrom", "Ferrante", "Galvez", "Hollander", "Ivanic", "Jaakkola", "Kerr", "Lindahl",
                              "Moreau", "Nakamura", "Ortega", "Pellegrini", "Quist", "Rasmussen", "Schaller", "Tanaka", "Uhlig", "Valdes", "Westbrook", "Zelenko",
                              "Acosta", "Bergmann", "Carvalho", "Delacroix", "Eriksen", "Fontana", "Grimaldi", "Haugen", "Iglesias", "Jovanovski", "Kowalczyk", "Lemaire", "Mancuso", "Novotny", "Oyama", "Paredes" , "Quintero", "Rinaldi", "Sundberg", "Toivonen", "Urquhart", "Vidmar", "Wojcik", "Yamazaki", "Zubiri", "Abrahamsen" };
static const char *FN_W[] = { "Alba", "Bianca", "Camille", "Daria", "Elise", "Freya", "Greta", "Hana", "Irina", "Jana", "Kaia", "Lucia",
                              "Mira", "Noemi", "Olga", "Paula", "Rosa", "Sofie", "Tamara", "Una", "Vera", "Wiktoria", "Xenia", "Yara",
                              "Agnes", "Beatriz", "Clara", "Dora", "Emma", "Flavia", "Gabriela", "Helena", "Ida", "Julia", "Klara", "Lena", "Marta", "Nadia", "Oriana", "Petra" , "Quinn", "Rebecca", "Silvia", "Tea", "Ulla", "Valentina", "Wanda", "Ximena", "Yvonne", "Zita" };
static const char *LN_W[] = { "Andersson", "Bauer", "Castillo", "Dimitrova", "Esposito", "Fischer", "Gomes", "Horvat", "Ishikawa", "Jensen", "Kovac", "Laurent",
                              "Marino", "Nowak", "Olsen", "Pereira", "Romero", "Svoboda", "Takeda", "Urbanova", "Vasquez", "Weber", "Yilmaz", "Zanetti",
                              "Almeida", "Brandt", "Cerny", "Duval", "Ekberg", "Ferraro", "Gallo", "Hartmann", "Ilic", "Juarez", "Kaur", "Lindqvist", "Mendes", "Nyberg", "Okada", "Pavlova" , "Quiroga", "Rossetti", "Sandberg", "Toth", "Uribe", "Varga", "Wolff", "Yoshida", "Zielinska", "Aguilar" };
#define NFN 50

static float PersonaStr(int p, int surf);   // tour.c の強さの表
float TourPersonaStrength(int p, int surf);
static float PersonaStr(int p, int surf) { return TourPersonaStrength(p, surf); }

const char *SeasonEventName(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].name; }
const char *SeasonEventCourt(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].court; }
const char *SeasonEventPlace(int ev) { const SeasonEvent *e = &EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS]; return gLang == LANG_JA ? e->placeJa : e->placeEn; }
// 街の名前：場所の英語の最初の部分（「SYDNEY, AUSTRALIA - JAN」→「SYDNEY」）
const char *SeasonEventCity(int ev)
{
    static char buf[40];
    const char *p = EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].placeEn;
    int n = 0; while (p[n] && p[n] != ',' && n < 39) { buf[n] = p[n]; n++; } buf[n] = 0;
    return buf;
}
// 大会ごとのハードコートの色（内側 / 外側）。実際の大会の色をまねるが、そのままにはしない
bool SeasonCourtColors(int ev, Color *in, Color *out)
{
    ev = ((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS;
    if (EV[ev].surface != SURF_HARD) return false;
    switch (ev) {
        case 1:  *in = (Color){ 52, 120, 205, 255 }; *out = (Color){ 28, 62, 128, 255 }; return true;    // Sydney：明るい青 / 濃い青
        case 15: *in = (Color){ 40, 88, 160, 255 };  *out = (Color){ 52, 120, 82, 255 }; return true;    // Boston：青 / 緑
        case 3:  *in = (Color){ 50, 98, 170, 255 };  *out = (Color){ 92, 62, 128, 255 }; return true;    // Palm Springs：青 / 紫
        case 4:  *in = (Color){ 34, 128, 140, 255 }; *out = (Color){ 22, 84, 92, 255 }; return true;     // Tampa Bay：青緑
        case 2: case 18: case 19: *in = (Color){ 30, 58, 112, 255 }; *out = (Color){ 42, 46, 54, 255 }; return true;   // 室内：濃い青 / 黒っぽい灰
        case 20: *in = (Color){ 36, 70, 150, 255 };  *out = (Color){ 78, 146, 220, 255 }; return true;    // Naples Finals：濃い青 / 明るい青（ファイナルの会場のように。前の黒と灰は見づらかった）
        default: return false;
    }
}
int SeasonEventTier(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].tier; }
int SeasonEventSurface(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].surface; }
static int PointsFor(int ev, int wins)
{
    int tier = EV[ev].tier;
    if (wins < 0) return QUAL_POINTS;
    if (tier == 0) return PTS_SLAM[wins > 5 ? 5 : wins];
    if (tier == 1) return PTS_MASTERS[wins > 5 ? 5 : wins];
    if (tier == 2) return PTS_500[wins > 4 ? 4 : wins];
    return PTS_FINALS[wins > 3 ? 3 : wins];
}
int SeasonWinnerPoints(int ev) { return PointsFor(ev, 9); }
// キャリア（下の方で定義）
static int  PrizeFor(int ev, int wins);
static void GenOffers(void);
static void InitAges(void);
static void PickGoal(void);
static void SettleWeek(int w, bool rested);
static void DoPractice(int ev);
static void Unlock(int i);
static const char *SeasonYouName(void);
// 年の初めに決める値（新しいシーズン・古いセーブ）
static void CareerDefaults(void)
{
    gSeason.money = 60000; gSeason.sponsor = -1; gSeason.dealWeek = gSeason.dealEndWeek = -1; gSeason.dealEnded = -1; gSeason.yNo1 = -1;
    for (int e = 0; e < SEASON_EVENTS; e++) { gSeason.prac[e] = -1; for (int j = 0; j < 8; j++) gSeason.press[e][j] = -1; }
    gSeason.offer[0] = gSeason.offer[1] = gSeason.offer[2] = -1;
    gSeason.rival = -1; gSeason.returnWeek = -1;
    for (int e = 0; e < SEASON_EVENTS; e++) gSeason.aiNick[e] = gSeason.aiFirst[e] = gSeason.finalPair[e] = -1;
    gSeason.nfp = 0;
}
static void PickRival(void);
static void RecordCheck(int ev);
static void SaveYouGreat(void);
static void SaveRetireeGreat(int pi);
static const char *SurfName(int s);
static const char *ReelFile(void);
static void AiStoryAfterEvent(int ev);
static void AiStoryForget(int pi);
static void AssignStyle(int pi);
static int PredPct(int opp);

// シーズンの自分の名前：始めたときに選んだ選手（タイトルの「使う選手」がその後変わっても、記事の名前は変わらない）
static const char *SeasonYouName(void) { int yp = gSeason.youPersona; return yp > 0 && yp < PERSONA_COUNT ? PERSONAS[yp].shortName : (gPlayerName[0] ? gPlayerName : "PLAYER"); }
const char *SeasonPlayerName(int pi)
{
    if (pi < 0 || pi >= gSeason.n) return "";
    const SeasonPlayer *p = &gSeason.pl[pi];
    if (p->persona < 0) return SeasonYouName();
    if (p->persona > 0) return PERSONAS[p->persona].name;
    return TextFormat("%s %s", gSeason.women ? FN_W[p->fn % NFN] : FN_M[p->fn % NFN], gSeason.women ? LN_W[p->ln % NFN] : LN_M[p->ln % NFN]);
}
float SeasonPlayerStr(int pi, int surface)
{
    if (pi < 0 || pi >= gSeason.n) return 50.0f;
    return gSeason.pl[pi].str[surface % SURF_COUNT];
}
int SeasonPlayerPersona(int pi) { return (pi >= 0 && pi < gSeason.n) ? gSeason.pl[pi].persona : 0; }
int SeasonTotal(int pi) { int s = 0; for (int e = 0; e < SEASON_EVENTS; e++) s += gSeason.pl[pi].pts[e]; return s; }
// 並べ替え：ポイントの多い順（同じなら強い順）
static int gSortSurf = 0;
static int CmpRank(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    int tx = SeasonTotal(x), ty = SeasonTotal(y);
    if (tx != ty) return ty - tx;
    if (gSeason.pl[x].persona < 0) return 1;    // 同じポイントなら自分が下（始めは 100 位から）
    if (gSeason.pl[y].persona < 0) return -1;
    float sx = gSeason.pl[x].str[gSortSurf], sy = gSeason.pl[y].str[gSortSurf];
    return sx < sy ? 1 : sx > sy ? -1 : x - y;
}
static void RankOrder(int *ord)
{
    for (int i = 0; i < gSeason.n; i++) ord[i] = i;
    qsort(ord, gSeason.n, sizeof(int), CmpRank);
}
// 強さの順（自分は最後）：ニュースの話題の選手を選ぶのに使う（ランキングと違って動かない）
static int CmpStr(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    if (gSeason.pl[x].persona < 0) return 1;
    if (gSeason.pl[y].persona < 0) return -1;
    float sx = gSeason.pl[x].str[0] + gSeason.pl[x].str[1] + gSeason.pl[x].str[2], sy = gSeason.pl[y].str[0] + gSeason.pl[y].str[1] + gSeason.pl[y].str[2];
    return sx < sy ? 1 : sx > sy ? -1 : x - y;
}
static void StrengthOrder(int *ord) { for (int i = 0; i < gSeason.n; i++) ord[i] = i; qsort(ord, gSeason.n, sizeof(int), CmpStr); }
int SeasonRank(int pi) { int ord[SEASON_POOL]; RankOrder(ord); for (int i = 0; i < gSeason.n; i++) if (ord[i] == pi) return i + 1; return gSeason.n; }
int SeasonYou(void) { for (int i = 0; i < gSeason.n; i++) if (gSeason.pl[i].persona < 0) return i; return 0; }

// 試合の長さ：現実（グランドスラムの男子は 5 セット、ほかは 3 セット）、短く（1 セット）、タイブレーク
int SeasonSetsToWin(int ev)
{
    if (gSeason.lengthMode == 1) return 1;
    if (gSeason.lengthMode == 2) return 0;
    return (EV[ev].tier == 0 && !gSeason.women) ? 3 : 2;
}

// この大会に出るほかの選手（ランキング順）。you を入れるかは呼んだ側。out は選手表の番号
static int AiEntrants(int ev, int *out, bool forSim)
{
    int ord[SEASON_POOL]; gSortSurf = EV[ev].surface; RankOrder(ord);
    int n = 0, tier = EV[ev].tier;
    if (gSeason.injLive && ev >= 0 && ev < SEASON_EVENTS) gSeason.injNews[ev] = -1;
    for (int k = 0; k < gSeason.n; k++) {
        int pi = ord[k];
        if (gSeason.pl[pi].persona < 0) continue;   // 自分は別
        if (gSeason.injLive) {   // ほかの選手のけが：上位 40 人は大会ごとに 3% でけが（1〜3 週休む）
            SeasonPlayer *p = &gSeason.pl[pi];
            if (p->injUntil >= ev) continue;   // けがで休み中
            if (k < 40 && tier != 3 && RandRange(0.0f, 1.0f) < 0.03f) {
                p->injUntil = (signed char)(ev + GetRandomValue(0, 2));
                if (k < 20 && (gSeason.injNews[ev] < 0 || k < SeasonRank(gSeason.injNews[ev]) - 1)) gSeason.injNews[ev] = (short)pi;
                continue;
            }
        }
        if (tier == 3) { if (k < 8 || (forSim && n < 8)) out[n++] = pi; continue; }   // ファイナル：上位 8 人
        float r = RandRange(0.0f, 1.0f);
        float skip = tier == 0 ? 0.0f : tier == 1 ? (k < 5 ? 0.15f : 0.08f) : (k < 8 ? 0.65f : 0.25f);   // グランドスラムはけが以外みんな出る。500 は上位の選手ほど休む
        if (r < skip) continue;
        out[n++] = pi;
    }
    return n;
}
// 去年の分のポイント・自分が出ない大会：自分なしで組み合わせを作って結果を決め、ポイントを入れる
// 出場者のポイント。ファイナルは総当たりの 1 勝 200、準決勝の勝ち 400、決勝の勝ち 500（全勝優勝で 1500）
static int EntrantPoints(int ev, const Tournament *t, int e)
{
    if (EV[ev].tier == 3 && t->nEnt == 8) {
        int p = 200 * t->rrW[e];
        if (!t->rr) {
            if (t->ent[1][0] == e || t->ent[1][1] == e) p += 400;
            if (t->ent[2][0] == e) p += 500;
        }
        return p;
    }
    return PointsFor(ev, TourEntrantWins(t, e));
}
static void AwardEvent(int ev, const Tournament *t)
{
    {   // ニュース用：大物食い・予選上がりの快進撃・決勝のスコア（順位はポイントを入れる前のもの）
        int ord[SEASON_POOL], rk[SEASON_POOL]; RankOrder(ord);
        for (int i = 0; i < gSeason.n; i++) rk[ord[i]] = i + 1;
        int me = SeasonYou(), best = 0;
        gSeason.giantW[ev] = gSeason.giantL[ev] = -1; gSeason.giantScore[ev][0] = 0; gSeason.qrunP[ev] = -1; gSeason.finalScore[ev][0] = 0;
        if (EV[ev].tier != 3) {
            for (int r = 0; r < t->rounds; r++) for (int m = 0; m < (t->size >> (r + 1)); m++) {
                int wi = t->winner[r][m], ea = t->ent[r][2 * m], eb = t->ent[r][2 * m + 1];
                if (wi < 0 || ea < 0 || eb < 0) continue;
                int li = wi == ea ? eb : ea, pw = t->pool[wi], pl = t->pool[li];
                if (pw < 0 || pl < 0 || pw >= gSeason.n || pl >= gSeason.n || pw == me || pl == me) continue;
                int gap = rk[pw] - rk[pl];
                if (t->seed[li] > 0 && rk[pl] <= 16 && gap >= 20 && gap + r * 10 > best) {
                    best = gap + r * 10;
                    gSeason.giantW[ev] = (short)pw; gSeason.giantL[ev] = (short)pl; gSeason.giantWr[ev] = (short)rk[pw]; gSeason.giantLr[ev] = (short)rk[pl]; gSeason.giantR[ev] = (signed char)r;
                    snprintf(gSeason.giantScore[ev], sizeof(gSeason.giantScore[ev]), "%.23s", t->score[r][m]);
                }
            }
            int bw = 0;
            for (int i = 0; i < t->size; i++) if (t->qmark[i] && t->pool[i] >= 0 && t->pool[i] != me) {
                int w = TourEntrantWins(t, i);
                if (w >= t->rounds - 2 && w > bw) { bw = w; gSeason.qrunP[ev] = (short)t->pool[i]; gSeason.qrunR[ev] = (signed char)w; }
            }
        }
        if (t->rounds >= 1 && t->winner[t->rounds - 1][0] >= 0) snprintf(gSeason.finalScore[ev], sizeof(gSeason.finalScore[ev]), "%.23s", t->score[t->rounds - 1][0]);
    }
    bool in[SEASON_POOL] = { 0 };
    for (int q = 0; q < gSeason.n; q++) gSeason.pl[q].res[ev] = -1;
    for (int i = 0; i < t->nEnt; i++) {
        int pi = t->pool[i];
        if (pi < 0 || pi >= gSeason.n) continue;
        in[pi] = true;
        gSeason.pl[pi].pts[ev] = (short)EntrantPoints(ev, t, i);
        int w = TourEntrantWins(t, i);   // 選手のページ（調子）用：どこまで勝ち上がったか
        if (EV[ev].tier == 3) w = (t->ent[2][0] == i) ? 3 : (t->ent[1][0] == i || t->ent[1][1] == i) ? 2 : (t->ent[0][0] == i || t->ent[0][1] == i || t->ent[0][2] == i || t->ent[0][3] == i) ? 1 : 0;
        gSeason.pl[pi].res[ev] = (signed char)w;
    }
    // 出なかった選手：その週は下の大会（チャレンジャー）に出たことにして、強さに応じて少しポイントを取る（ランキングが 100 位まで散らばるように）
    //   上位の選手（ペルソナ）は下の大会には出ない。自分は休み（0）
    for (int pi = 0; pi < gSeason.n; pi++) if (!in[pi]) {
        const SeasonPlayer *p = &gSeason.pl[pi];
        if (p->persona != 0) { if (p->persona > 0) gSeason.pl[pi].pts[ev] = 0; continue; }
        float st = (p->str[0] + p->str[1] + p->str[2]) / 3.0f;
        float mean = fmaxf(0.0f, (st - 34.0f) * 2.6f);
        int v = (int)(mean * RandRange(0.2f, 1.8f));
        gSeason.pl[pi].pts[ev] = (short)(v < 0 ? 0 : v);
    }
    // ニュース用：優勝・準優勝・波乱（第 1 シードが準々決勝の前に負けた）
    int ch = t->ent[t->rounds][0], f0 = t->ent[t->rounds - 1][0], f1 = t->ent[t->rounds - 1][1];
    gSeason.champ[ev] = ch >= 0 ? (short)t->pool[ch] : -1;
    if (gSeason.injLive && gSeason.champ[ev] >= 0 && gSeason.champ[ev] < gSeason.n) {   // 歴代記録：通算の優勝・グランドスラム（去年の分を作る間は数えない）
        gSeason.pl[gSeason.champ[ev]].cT++;
        if (EV[ev].tier == 0) gSeason.pl[gSeason.champ[ev]].cS++;
    }
    gSeason.runner[ev] = (ch >= 0 && f0 >= 0 && f1 >= 0) ? (short)t->pool[ch == f0 ? f1 : f0] : -1;
    gSeason.upset[ev] = -1;
    for (int i = 0; i < t->size; i++) if (t->seed[i] == 1) {
        int wins = 0;
        for (int r = 1; r <= t->rounds; r++) for (int j = 0; j < (t->size >> r); j++) if (t->ent[r][j] == i) wins = r;
        if (wins < t->rounds - 3 && t->size >= 16) gSeason.upset[ev] = (short)t->pool[i];
    }
    if (gSeason.injLive) AiStoryAfterEvent(ev);   // AI 選手どうしの物語（初優勝・異名・決勝の再戦）
}
static void BuildDraw(Tournament *t, int ev, const int *list, int n)
{
    int persona[TOUR_SIZE];
    for (int i = 0; i < n; i++) persona[i] = gSeason.pl[list[i]].persona;
    int size = EV[ev].size;
    TourStartDraw(t, gSeason.women, size, EV[ev].surface, SeasonSetsToWin(ev), list, persona, n, size == 32 ? 8 : size == 16 ? 4 : 2, -1);
    t->event = ev;
    if (EV[ev].tier == 3) TourSetupRR(t);   // ファイナル：2 組の総当たりから
    int direct = size == 32 ? 28 : size == 16 ? 14 : 8;   // ランキングで入れなかった分は予選上がり（Q）
    for (int i = 0; i < t->size; i++) for (int k = direct; k < n; k++) if (t->pool[i] == list[k] && list[k] != SeasonYou()) t->qmark[i] = 1;
}
static void SimEventWithoutYou(int ev)
{
    int list[SEASON_POOL]; int n = AiEntrants(ev, list, true);
    if (n > EV[ev].size) n = EV[ev].size;
    static Tournament t;
    BuildDraw(&t, ev, list, n);
    TourSimRest(&t);
    AwardEvent(ev, &t);
    t.active = false;
}

// ---- 新しいシーズン ----
void SeasonNew(bool women, int lengthMode, int aiLevel, int style)
{
    gSeasonOwnsCustom = true;   // 今の自分の選手を、このセーブの選手として持っていく
    unsigned seed = (unsigned)GetRandomValue(1, 0x7fffffff);
    memset(&gSeason, 0, sizeof(gSeason));
    CareerDefaults();
    for (int e = 0; e < SEASON_EVENTS; e++) { gSeason.giantW[e] = gSeason.giantL[e] = gSeason.qrunP[e] = -1; }
    gSeason.active = true; gSeason.women = women; gSeason.lengthMode = lengthMode; gSeason.youPersona = gYouPersona;
    gSeason.aiLevel = aiLevel; gSeason.style = style;
    int n = 0;
    gSeason.pl[n].persona = -1;   // 自分
    for (int s = 0; s < SURF_COUNT; s++) gSeason.pl[n].str[s] = 50.0f;
    n++;
    for (int i = 0; i < TourPersonaCount(women); i++) {
        int p = TourPersonaAt(women, i);
        if (p == gYouPersona) continue;
        gSeason.pl[n].persona = p;
        for (int s = 0; s < SURF_COUNT; s++) gSeason.pl[n].str[s] = PersonaStr(p, s);
        n++;
    }
    // 架空の選手：強さはばらばら（上の方は選手たちに近く、下は予選くらい）。名前は重ならないように
    int fo[NFN], lo[NFN];   // 名も姓も重ならないように、くじで並べた順に使う
    for (int i = 0; i < NFN; i++) fo[i] = lo[i] = i;
    for (int i = NFN - 1; i > 0; i--) { int j = GetRandomValue(0, i), x = fo[i]; fo[i] = fo[j]; fo[j] = x; j = GetRandomValue(0, i); x = lo[i]; lo[i] = lo[j]; lo[j] = x; }
    int k = 0;
    while (n < SEASON_POOL) {
        SeasonPlayer *p = &gSeason.pl[n];
        p->persona = 0; p->fn = (unsigned char)fo[k % NFN]; p->ln = (unsigned char)lo[(k + (k / NFN) * 7) % NFN];   // 名と姓の組は重ならない（同じ名は 2 人まで）
        float xk = (float)k / (SEASON_POOL - 12);
        float base = 36.0f + 25.0f * powf(1.0f - xk, 1.6f) + RandRange(-1.5f, 1.5f);   // 上は選手たちのすぐ下（61）、30 位あたり 55、100 位あたりは 36。上の方ほど差を大きく（シードが下位にあっさり負けないように）
        int fav = GetRandomValue(0, SURF_COUNT - 1);   // 得意なコート
        for (int s = 0; s < SURF_COUNT; s++) p->str[s] = base + (s == fav ? 3.0f : -1.5f) + RandRange(-1.5f, 1.5f);
        n++; k++;
    }
    gSeason.n = n;
    // 始めの並び：強さに応じた仮のポイント（全員 0 から始めると、最初の週に下の大会でポイントを取った架空の選手が
    //   大会に出なかった上位の選手を追い越し、上位の選手が組み合わせに入れなくなっていた）
    for (int i = 1; i < gSeason.n; i++) {
        float st = (gSeason.pl[i].str[0] + gSeason.pl[i].str[1] + gSeason.pl[i].str[2]) / 3.0f;
        for (int e = 0; e < SEASON_EVENTS; e++) gSeason.pl[i].pts[e] = (short)fmaxf(0.0f, (st - 40.0f) * 8.0f);
    }
    // 去年のポイント：全部の大会を自分なしで 1 回まわす（2 回まわして、ランキングを落ち着かせる）
    for (int pass = 0; pass < 2; pass++) for (int ev = 0; ev < SEASON_EVENTS; ev++) SimEventWithoutYou(ev);
    for (int ev = 0; ev < SEASON_EVENTS; ev++) gSeason.pl[0].pts[ev] = 0;   // 自分は去年のポイントなし（下から始める）
    for (int i = 0; i < gSeason.n; i++) memset(gSeason.pl[i].res, -1, sizeof(gSeason.pl[i].res));   // 今年の結果は空から
    for (int ev = 0; ev < SEASON_EVENTS; ev++) gSeason.myRes[ev] = SR_NONE;
    gSeason.week = 0; gSeason.fatigue = 0.0f;
    for (int i = 0; i < gSeason.n; i++) gSeason.pl[i].injUntil = -1;
    for (int e = 0; e < SEASON_EVENTS; e++) { gSeason.injNews[e] = -1; gSeason.rivalOpp[e] = -1; }
    gSeason.injLive = true;   // ここからはほかの選手もけがをする
    gSeason.seed = seed;
    gSeason.rankStart = (short)SeasonRank(SeasonYou());
    gSeason.bestRank = gSeason.rankStart;
    gSeason.youAge = 20; gSeason.nation = gSeasonNewNation; gSeason.careerId = seed;
    for (int i = 0; i < gSeason.n; i++) gSeason.pl[i].cT = gSeason.pl[i].cS = gSeason.pl[i].w1 = 0;   // 歴代記録は今年から数える
    InitAges(); GenOffers(); PickGoal(); PickRival();
    for (int i = 0; i < gSeason.n; i++) { AssignStyle(i); gSeason.pl[i].nick = 0; }
    ReelReset(); remove(ReelFile());
    SeasonSave();
}

// 出場の条件：0 = 本戦にそのまま、1 = 予選から、2 = 出られない（ファイナルの 8 人に入っていない）、3 = けがで休み
int SeasonEntryStatus(int ev)
{
    if (gSeason.injuryLeft > 0) return 3;
    int me = SeasonYou(), rank = SeasonRank(me);
    if (EV[ev].tier == 3) return rank <= 8 ? 0 : 2;
    if (gSeason.protLeft > 0 && gSeason.protRank > 0 && gSeason.protRank < rank) rank = gSeason.protRank;   // プロテクトランキング：けがの前の順位で出られる
    int direct = EV[ev].size == 32 ? 28 : 14;
    // 自分より上で出る選手の数を数える代わりに、ランキングで決める（上位の選手が休むと少し入りやすい分は、くじの時に見る）
    return rank <= direct + (EV[ev].tier == 2 ? 6 : 2) ? 0 : 1;
}

// 出る：組み合わせを作る（予選が要るなら予選の相手も決める）
bool SeasonEnter(Tournament *t)
{
    int ev = gSeason.week;
    if (ev >= SEASON_EVENTS) return false;
    int st = SeasonEntryStatus(ev);
    if (st >= 2) return false;
    int me = SeasonYou();
    int list[SEASON_POOL]; int n = AiEntrants(ev, list, false);
    int size = EV[ev].size;
    // 自分の位置：ランキングどおり
    int all[SEASON_POOL + 1], na = 0, myRank = SeasonRank(me);
    bool placed = false;
    for (int i = 0; i < n; i++) {
        if (!placed && SeasonRank(list[i]) > myRank) { all[na++] = me; placed = true; }
        all[na++] = list[i];
    }
    if (!placed) all[na++] = me;
    int myPos = 0; for (int i = 0; i < na; i++) if (all[i] == me) myPos = i;
    int direct = size == 32 ? 28 : size == 16 ? 14 : 8;
    int draw[TOUR_SIZE], nd = 0;
    bool viaQual = !(myPos < direct || st == 0);
    if (!viaQual) {   // 本戦にそのまま
        for (int i = 0; i < na && nd < size; i++) draw[nd++] = all[i];
        bool in = false; for (int i = 0; i < nd; i++) if (draw[i] == me) in = true;
        if (!in) draw[nd - 1] = me;
    } else {   // 予選から：本戦の予選上がりの枠の 1 つを自分に（負けたら相手と入れ替える）
        for (int i = 0; i < na && nd < size - 1; i++) if (all[i] != me) draw[nd++] = all[i];
        draw[nd++] = me;
    }
    BuildDraw(t, ev, draw, nd);
    for (int i = 0; i < t->size; i++) if (t->slot[i] < 0 && viaQual) t->qmark[i] = 1;
    t->nQual = 0; t->qualIdx = 0; t->qualOpp = -1;
    if (viaQual) {   // 予選の相手：本戦に入れなかった選手から。32 人の大会は 2 試合（1 回戦は下の方、決勝は上の方）、16 人は 1 試合
        int cand[SEASON_POOL], nc = 0;
        for (int i = 0; i < na; i++) {
            bool used = false; for (int j = 0; j < nd; j++) if (draw[j] == all[i]) used = true;
            if (!used && all[i] != me) cand[nc++] = all[i];
        }
        for (int pi = 0; pi < gSeason.n && nc < 6; pi++) {   // 足りなければ出ていない選手からも
            bool used = false; for (int j = 0; j < nd; j++) if (draw[j] == pi) used = true;
            for (int j = 0; j < nc; j++) if (cand[j] == pi) used = true;
            if (!used && pi != me) cand[nc++] = pi;
        }
        t->nQual = size == 32 ? 2 : 1;
        int top = nc < 8 ? nc : 8;
        if (t->nQual == 2) { t->qualList[1] = (short)cand[GetRandomValue(0, (top > 3 ? 3 : top) - 1)]; do { t->qualList[0] = (short)cand[GetRandomValue(top > 4 ? 4 : 0, top - 1)]; } while (t->qualList[0] == t->qualList[1] && top > 1); }
        else t->qualList[0] = (short)cand[GetRandomValue(0, (top > 4 ? 4 : top) - 1)];
        t->qualOpp = t->qualList[0];
    }
    t->setsToWin = SeasonSetsToWin(ev);
    if (t->qualOpp >= 0 && gSeason.lengthMode == 0) t->setsToWin = 2;   // 予選は 3 セット
    gSeason.myRes[ev] = SR_PLAYING;
    return true;
}

// 自分の大会が終わった：ポイント、疲れの回復、次の週へ
int SeasonPointsForResult(const Tournament *t)
{
    if (t->event < 0) return 0;
    if (t->event >= 0 && EV[t->event].tier == 3) { for (int e = 0; e < t->nEnt; e++) if (t->slot[e] < 0) return EntrantPoints(t->event, t, e); return 0; }
    if (t->playerOut && t->outRound == -1) return t->qualIdx >= t->nQual - 1 ? QUAL_POINTS : 0;   // 予選の決勝で負け：10、1 回戦で負け：0
    int wins = t->champion ? t->rounds : (t->playerOut ? t->outRound : t->round);
    return PointsFor(t->event, wins);
}
static void Advance(bool rested)
{
    {   // 疲れの回復：休むと大きく戻る。練習の週は少しだけ。トレーナーがいると多く
        int pr = gSeason.week < SEASON_EVENTS ? gSeason.prac[gSeason.week] : -1;
        float rec = !rested ? 18.0f : (pr == PR_TRAIN ? 22.0f : pr == PR_SURFACE ? 28.0f : 45.0f);
        if (gSeason.physio) rec += 8.0f;
        if (gSeason.youAge > 30) rec -= 2.0f * (gSeason.youAge - 30);   // 30 を越えると回復が遅い
        gSeason.fatigue = fmaxf(0.0f, gSeason.fatigue - fmaxf(rec, 6.0f));
    }
    if (gSeason.week < SEASON_EVENTS) {   // 1 位で迎えた週・同期のライバルの順位
        int ord[SEASON_POOL]; RankOrder(ord);
        if (gSeason.pl[ord[0]].w1 < 30000) gSeason.pl[ord[0]].w1++;
        if (gSeason.rival >= 0) gSeason.rivalRankAfter[gSeason.week] = (short)SeasonRank(gSeason.rival);
    }
    if (gSeason.week < SEASON_EVENTS) SettleWeek(gSeason.week, rested);
    if (rested && gSeason.injuryLeft > 0) {
        gSeason.injuryLeft--;
        if (gSeason.injuryLeft == 0 && gSeason.protRank > 0) { gSeason.protLeft = 4; gSeason.returnWeek = -2; }   // 長いけがから治った：次から 4 大会はプロテクトランキング
    }
    if (gSeason.week < SEASON_EVENTS) {
        int w = gSeason.week;
        gSeason.rankAfter[w] = (short)SeasonRank(SeasonYou());
        bool clean = !gSeason.cSmash[w] && !gSeason.cSwat[w] && !gSeason.cPen[w] && !gSeason.cWalk[w];
        if (!rested && clean) gSeason.rep += gSeason.myRes[w] == SR_WON ? 10 : 3;   // 何事もなく戦った週・優勝は評判が上がる
        if (gSeason.rep > 100) gSeason.rep = 100;
        gSeason.repAfter[w] = (short)gSeason.rep;
    }
    gSeason.week++;
    if (gSeason.week >= SEASON_EVENTS) gSeason.finished = true;
    SeasonCheckAchievements();
    SeasonSave();
}
void SeasonFinishEvent(Tournament *t)
{
    int ev = t->event;
    if (ev < 0 || ev >= SEASON_EVENTS) return;
    if (t->round < t->rounds && !t->playerOut && !t->champion) { t->playerOut = true; t->outRound = t->qualOpp >= 0 ? -1 : t->round; t->qualOpp = -1; TourSimRest(t); }
    AwardEvent(ev, t);
    int me = SeasonYou();
    int pts = SeasonPointsForResult(t);
    gSeason.pl[me].pts[ev] = (short)pts;
    gSeason.myPts[ev] = (short)pts;
    gSeason.myRes[ev] = t->champion ? SR_WON : t->rrOut ? SR_RR : (t->playerOut && t->outRound < 0) ? SR_QUAL : (signed char)(SR_ROUND0 + (t->playerOut ? t->outRound : t->round));
    if (t->retired) gSeason.myRes[ev] = SR_RETIRED;
    if (t->champion) { gSeason.titles++; if (EV[ev].tier == 0) gSeason.slams++; }
    {   // 賞金
        int wins = (t->playerOut && t->outRound < 0) ? -1 : t->champion ? t->rounds : (t->playerOut ? t->outRound : t->round);
        int pz = EV[ev].tier == 3 ? 100000 + pts * 700 : PrizeFor(ev, wins);
        if (wins < 0 && t->qualIdx < t->nQual - 1) pz /= 2;   // 予選の 1 回戦で負け
        gSeason.prize[ev] = pz; gSeason.money += pz;
    }
    {   // コートの慣れ：出たコートは慣れ、ほかは少しずつ忘れる
        for (int s = 0; s < 3; s++) gSeason.acclim[s] *= 0.7f;
        gSeason.acclim[EV[ev].surface] = Clamp01(gSeason.acclim[EV[ev].surface] + 0.3f);
    }
    if (gSeason.returnWeek == -2) gSeason.returnWeek = ev;   // 復帰した大会
    if (gSeason.protLeft > 0 && --gSeason.protLeft == 0) gSeason.protRank = 0;
    if (t->champion) RecordCheck(ev);   // 歴代記録に迫った・破った
    if (t->champion) {   // 実績
        gSeason.surfTitles[EV[ev].surface]++;
        Unlock(0);
        if (EV[ev].tier == 0) Unlock(1);
        if (EV[ev].tier == 1) Unlock(2);
        if (EV[ev].tier == 3) Unlock(3);
        if (t->nQual > 0) Unlock(4);
    }
    t->active = false;
    gSeason.inEvent = false;
    Advance(false);
}
void SeasonSkip(void)
{
    int ev = gSeason.week;
    if (ev >= SEASON_EVENTS) return;
    SimEventWithoutYou(ev);
    gSeason.pl[SeasonYou()].pts[ev] = 0;
    gSeason.myRes[ev] = gSeason.injuryLeft > 0 ? SR_INJURED : SR_SKIPPED;
    DoPractice(ev);
    Advance(true);
}

// ---- 疲れ・けが・育成（自分の試合ごと） ----
void SeasonAfterMatch(bool won, int pointsPlayed, int ev)
{
    gSeason.fatigue = fminf(100.0f, gSeason.fatigue + (4.0f + pointsPlayed * 0.10f) * (gSeason.physio ? 0.85f : 1.0f) * (gSeason.youAge > 30 ? 1.0f + 0.07f * (gSeason.youAge - 30) : 1.0f));   // 30 を越えると疲れやすい   // 3 セットで 15〜20、5 セットで 25〜35 くらい。トレーナーがいると少なく
    int sf = EV[ev].surface;
    if (won) { gSeason.wins++; gSeason.surfW[sf]++; } else { gSeason.losses++; gSeason.surfL[sf]++; }
    int fl = (int)strlen(gSeason.form);
    if (fl >= 10) { memmove(gSeason.form, gSeason.form + 1, 9); fl = 9; }
    gSeason.form[fl] = won ? 'W' : 'L'; gSeason.form[fl + 1] = 0;
    if (gYouPersona == 0) {   // 育成：自分の選手だけ
        int xp = (won ? (EV[ev].tier == 0 ? 5 : 3) : 1) + (gSeason.coach % 3);   // コーチがいると伸びが早い
        CustomAddXp(xp);
    }
    if (won) { gSeason.streak++; if (gSeason.streak > gSeason.bestStreak) gSeason.bestStreak = gSeason.streak; } else gSeason.streak = 0;
    SeasonCheckAchievements();
    SeasonSave();
}
float SeasonFatigueK(void) { return Clamp01((gSeason.fatigue - 30.0f) / 70.0f); }
// 1 ポイントごと：疲れが 60 を超えると、けがの心配が出る（100 で 1 試合に 3〜4 割）
bool SeasonInjuryRoll(void)
{
    if (gSeason.fatigue <= 60.0f) return false;
    float x = (gSeason.fatigue - 60.0f) / 40.0f;
    return RandRange(0.0f, 1.0f) < 0.0028f * x * x * (gSeason.physio ? 0.6f : 1.0f);   // トレーナーがいるとけがが減る
}

// ---- 観客の入り：大会の格・ラウンド・選手の人気（順位・評判）・因縁で決める ----
float SeasonCrowdFill(const Tournament *t, int *attendance)
{
    int ev = t->event >= 0 && t->event < SEASON_EVENTS ? t->event : 0;
    static const float BASE[4] = { 0.62f, 0.45f, 0.32f, 0.78f }, CAP[4] = { 15000, 10000, 5000, 12000 };   // グランドスラム・マスターズ・500・ファイナル
    int tier = EV[ev].tier & 3;
    float f;
    if (t->qualOpp >= 0) f = 0.08f;   // 予選：ほとんど空席
    else f = BASE[tier] + 0.30f * (float)(t->round + 1) / (float)(t->rounds > 0 ? t->rounds : 1);   // 決勝に近いほど入る
    int opp = TourOpponentPool(t), me = SeasonYou(), myRank = SeasonRank(me);
    if (opp >= 0) {
        int p = gSeason.pl[opp].persona, r = SeasonRank(opp);
        if (p > 0) f += 0.14f;               // スター選手
        else if (r <= 10) f += 0.08f;
        else if (r <= 30) f += 0.03f;
    }
    if (myRank <= 10) f += 0.15f; else if (myRank <= 30) f += 0.07f; else if (myRank <= 50) f += 0.03f;   // あなたの人気
    if (gSeason.rep >= 50 || gSeason.rep <= -50) f += 0.06f;   // 人気者も悪童も客を呼ぶ
    if (opp >= 0 && SeasonRivalWhy(opp) != RV_NONE) f += 0.10f;   // 因縁の対決
    if (SeasonIsHome(ev)) f += 0.18f;                               // 地元の大会
    if (t->qualOpp >= 0) f = fminf(f, 0.30f);
    f = Clamp(f, 0.06f, 1.0f);
    if (attendance) *attendance = ((int)(f * CAP[tier] * (t->qualOpp >= 0 ? 0.3f : 1.0f)) + 5) / 10 * 10;
    return f;
}

// ---- 因縁の相手 ----
static int NewsCriticOf(int pi);
static int NextMatch(int *round, bool *rr);
static int PreKind(int opp, int round);
typedef struct NewsItem NewsItem;
static void NewsFill(const NewsItem *it, const char *tpl, char *out, int cap);
int SeasonRivalWhy(int opp)
{
    if (opp < 0 || opp >= gSeason.n || gSeason.pl[opp].persona < 0) return RV_NONE;
    if (opp == gSeason.rival) return RV_DESTINY;  // 同期のライバル
    if (gSeason.provoked[opp]) return RV_TAUNT;   // 記者会見で挑発した（された）相手
    int w = gSeason.h2h[opp].w, l = gSeason.h2h[opp].l, lr = gSeason.h2h[opp].lastRound, le = gSeason.h2h[opp].lastEv;
    int meet = w + l;
    bool lastBig = false;   // 前回は決勝・準決勝（ファイナルの決勝も）
    if (meet > 0 && le >= 0 && le < SEASON_EVENTS && lr >= 0 && lr < 50) { int rounds = EV[le].tier == 3 ? 2 : EV[le].size == 32 ? 5 : EV[le].size == 16 ? 4 : 3; lastBig = rounds - lr <= 2; }
    if (NewsCriticOf(opp)) return RV_CRITIC;
    if (meet > 0 && lastBig && le >= 0 && le < SEASON_EVENTS && (EV[le].size == 32 || EV[le].tier == 3) && lr >= 0 && lr < 50 && (EV[le].tier == 3 ? 2 : 5) - lr == 1) return RV_FINAL;
    if (meet > 0 && !gSeason.h2h[opp].lastWon && (lastBig || l >= 2)) return RV_REVENGE;
    if (meet >= 3) return RV_MANY;
    return RV_NONE;
}
const char *SeasonRivalText(int opp)
{
    int why = SeasonRivalWhy(opp);
    int le = gSeason.h2h[opp >= 0 && opp < SEASON_POOL ? opp : 0].lastEv;
    const char *ev = le >= 0 && le < SEASON_EVENTS ? EV[le].name : "";
    switch (why) {
        case RV_CRITIC:  return TR("Grudge match: this player criticised you in the press", "因縁の対決：記者会見であなたを批判した相手");
        case RV_TAUNT:   return TR("Grudge match: words were exchanged in the press room", "因縁の対決：記者会見での発言が火をつけた相手");
        case RV_DESTINY: return TextFormat(TR("Destined rivals: your fellow rookie (%d-%d overall)", "宿命の対決：同期のライバル（通算 %d 勝 %d 敗）"), gSeason.h2h[opp].w, gSeason.h2h[opp].l);
        case RV_FINAL:   return TextFormat(TR("Grudge match: rematch of the %s final", "因縁の対決：%s 決勝の再戦"), ev);
        case RV_REVENGE: return TextFormat(TR("Grudge match: you lost to this player at %s - revenge?", "因縁の対決：%s で敗れた相手。雪辱なるか"), ev);
        case RV_MANY:    return TextFormat(TR("Rivalry: meeting number %d (%d-%d)", "ライバル対決：通算 %d 度目（%d 勝 %d 敗）"), gSeason.h2h[opp].w + gSeason.h2h[opp].l + 1, gSeason.h2h[opp].w, gSeason.h2h[opp].l);
        default: return "";
    }
}
void SeasonRecordRival(int opp, bool won, int why)
{
    int w = gSeason.week; if (w < 0 || w >= SEASON_EVENTS || why == RV_NONE) return;
    gSeason.rivalOpp[w] = (short)opp; gSeason.rivalWon[w] = won ? 1 : 0; gSeason.rivalWhy[w] = (signed char)why;
}

// ---- コートでの態度と評判 ----
void SeasonConduct(int what)
{
    int w = gSeason.week; if (w < 0 || w >= SEASON_EVENTS) return;
    switch (what) {
        case CD_SMASH:   if (gSeason.cSmash[w] < 250) gSeason.cSmash[w]++; gSeason.rep -= 6; break;
        case CD_SWAT:    if (gSeason.cSwat[w] < 250) gSeason.cSwat[w]++; gSeason.rep -= 8; break;
        case CD_BOO:     if (gSeason.cBoo[w] < 250) gSeason.cBoo[w]++; gSeason.rep -= 2; break;
        case CD_PENALTY: if (gSeason.cPen[w] < 250) gSeason.cPen[w]++; gSeason.rep -= 8; break;
        case CD_WALKOFF: gSeason.cWalk[w] = 1; gSeason.rep -= 20; break;
    }
    if (gSeason.rep < -100) gSeason.rep = -100;
}
const char *SeasonRepName(int rep)
{
    return rep <= -50 ? TR("Bad boy of the tour", "ツアーの悪童") : rep <= -20 ? TR("Hot-headed", "短気") : rep < 20 ? TR("Neutral", "ふつう")
         : rep < 50 ? TR("Respected", "一目置かれる") : TR("Fan favourite", "ファンの人気者");
}
void SeasonInjured(void)
{
    bool longOne = GetRandomValue(0, 3) == 0 || (gSeason.youAge >= 32 && GetRandomValue(0, 2) == 0);   // 4 回に 1 回は長いけが（年をとると増える）
    gSeason.injuryLeft = longOne ? GetRandomValue(4, 6) : 2;
    if (longOne) { gSeason.protRank = SeasonRank(SeasonYou()); gSeason.protLeft = 0; }   // プロテクトランキング：治ったら、けがの前の順位で出られる
    gSeason.fatigue = 50.0f; gSeason.injuries++;
}

// ---- 対戦成績（H2H） ----
static int sFlow = 0;   // 次に記録する試合の流れ
static unsigned char sBP[4];   // 次に記録する試合のブレークポイント
void SeasonSetMatchBP(int my, int myWon, int opp, int oppWon) { int v[4] = { my, myWon, opp, oppWon }; for (int i = 0; i < 4; i++) sBP[i] = (unsigned char)(v[i] < 0 ? 0 : v[i] > 255 ? 255 : v[i]); }
static unsigned char sMP[2];   // 次に記録する試合のマッチポイントの数（自分の・相手の）
void SeasonSetMatchFlow(int trail, int lead, int myMP, int oppMP) { sMP[0] = (unsigned char)(myMP > 255 ? 255 : myMP < 0 ? 0 : myMP); sMP[1] = (unsigned char)(oppMP > 255 ? 255 : oppMP < 0 ? 0 : oppMP); sFlow = (oppMP > 0 ? 1 : 0) | (myMP > 0 ? 2 : 0) | (trail >= 3 ? 4 : 0) | (lead >= 3 ? 8 : 0); }
void SeasonRecordH2H(int opp, bool won, int ev, int round, const char *score)
{
    if (opp < 0 || opp >= gSeason.n) return;
    int pw = gSeason.h2h[opp].w, pl = gSeason.h2h[opp].l, plast = pw + pl > 0 ? (gSeason.h2h[opp].lastWon ? 1 : 0) : -1;   // この試合の前の対戦成績
    if (won) gSeason.h2h[opp].w++; else gSeason.h2h[opp].l++;
    if (round >= 0) gSeason.provoked[opp] = 0;   // 挑発の因縁は 1 回当たれば終わり
    if (won && round >= 0 && SeasonRank(SeasonYou()) >= 50 && SeasonRank(opp) <= 5) Unlock(13);
    gSeason.h2h[opp].lastEv = (signed char)ev; gSeason.h2h[opp].lastRound = (signed char)round; gSeason.h2h[opp].lastWon = won;
    snprintf(gSeason.h2h[opp].lastScore, sizeof(gSeason.h2h[opp].lastScore), "%s", score ? score : "");
    for (char *c = gSeason.h2h[opp].lastScore; *c; c++) if (*c == '\n') *c = ' ';
    if (round >= 0 && ev >= 0 && ev < SEASON_EVENTS && gSeason.nM[ev] < 8) {   // 本戦の試合：ニュースに 1 試合ずつ出す（予選は出さない）
        int j = gSeason.nM[ev]++;
        gSeason.mOpp[ev][j] = (short)opp; gSeason.mRound[ev][j] = (signed char)round; gSeason.mWon[ev][j] = won;
        gSeason.mMyRank[ev][j] = (short)SeasonRank(SeasonYou()); gSeason.mOppRank[ev][j] = (short)SeasonRank(opp);
        gSeason.mFlow[ev][j] = (unsigned char)sFlow; memcpy(gSeason.mBP[ev][j], sBP, 4); memcpy(gSeason.mMP[ev][j], sMP, 2);
        gSeason.mPrevW[ev][j] = (unsigned char)pw; gSeason.mPrevL[ev][j] = (unsigned char)pl; gSeason.mPrevLast[ev][j] = (signed char)plast;
        memcpy(gSeason.mScore[ev][j], gSeason.h2h[opp].lastScore, sizeof(gSeason.mScore[ev][j])); gSeason.mScore[ev][j][23] = 0;
    }
    sFlow = 0; memset(sBP, 0, sizeof(sBP)); memset(sMP, 0, sizeof(sMP));   // 使ったら消す（次の試合に残らないように）
}
int SeasonPredPct(int opp);
const char *SeasonH2HText(int opp)
{
    if (opp < 0 || opp >= gSeason.n) return "";
    int w = gSeason.h2h[opp].w, l = gSeason.h2h[opp].l;
    if (w + l == 0) return TR("First meeting", "初対戦");
    return TextFormat(TR("Head to head: %d-%d", "対戦成績：%d 勝 %d 敗"), w, l);
}

// ---- 大会の途中でホームに戻る：組み合わせをそのまま取っておく ----
static Tournament sTourKeep;
void SeasonStoreTour(const Tournament *t) { sTourKeep = *t; sTourKeep.active = true; gSeason.inEvent = true; SeasonSave(); }
bool SeasonRestoreTour(Tournament *t) { if (!gSeason.inEvent) return false; *t = sTourKeep; t->active = true; gSeason.inEvent = false; return true; }

// ======================= キャリア：賞金・チーム・練習・スポンサー・目標・年の変わり目・記者会見 =======================
// 賞金（千ドル）。勝った数ごと（0 勝 = 初戦負け）
static const short PRIZE_SLAM[6]    = { 60, 100, 170, 300, 600, 1400 };
static const short PRIZE_MASTERS[6] = { 25, 45, 80, 150, 300, 650 };
static const short PRIZE_500[5]     = { 10, 18, 35, 70, 140 };
static int PrizeFor(int ev, int wins)
{
    int tier = EV[ev].tier;
    if (wins < 0) return tier == 0 ? 15000 : tier == 1 ? 8000 : 4000;   // 予選で負け
    if (tier == 0) return PRIZE_SLAM[wins > 5 ? 5 : wins] * 1000;
    if (tier == 1) return PRIZE_MASTERS[wins > 5 ? 5 : wins] * 1000;
    if (tier == 2) return PRIZE_500[wins > 4 ? 4 : wins] * 1000;
    return 100000 + PointsFor(ev, wins) * 700;
}
// 遠征の費用：ヨーロッパは安く、ほかの大陸は高い。ファイナルはツアーが払う
static int TravelCost(int ev)
{
    if (EV[ev].tier == 3) return 0;
    const char *p = EV[ev].placeEn;
    return (strstr(p, "USA") || strstr(p, "CANADA") || strstr(p, "AUSTRALIA") || strstr(p, "CHINA") || strstr(p, "JAPAN")) ? 8000 : 5000;
}
static const int COACH_FEE[3] = { 0, 4000, 10000 };
#define PHYSIO_FEE 3000
static int PracticeCost(int pr) { return pr == PR_TRAIN ? 2000 : pr == PR_SURFACE ? 3000 : 0; }
#define ANALYST_FEE 2500
static int WeekFees(void) { return COACH_FEE[gSeason.coach % 3] + (gSeason.physio ? PHYSIO_FEE : 0) + (gSeason.analyst ? ANALYST_FEE : 0); }
const char *SeasonPracticeName(int pr)
{
    return pr == PR_TRAIN ? TR("Training block", "基礎練習") : pr == PR_SURFACE ? TR("Court practice", "コート練習") : TR("Rest", "休む");
}
static const char *CoachName(int c) { return c == 1 ? TR("Tour coach", "ツアーコーチ") : c == 2 ? TR("Elite coach", "名コーチ") : TR("No coach", "コーチなし"); }

// スポンサー（架空）。minRank：この順位より上で申し出が来る。rep の範囲。目標を達成するとボーナス。clause 1：態度の悪い行いが 2 回で打ち切り、2：評判が -20 より下で打ち切り
typedef struct { const char *name; int weekly, bonus, minRank, repMin, repMax, goal, target, clause; } Sponsor;
static const Sponsor SP[] = {
    { "Northwind Sportswear", 2500,  40000, 100, -100, 100, GL_WINS,   15, 0 },
    { "Summit Insurance",     2000,  30000, 100,    0, 100, GL_CLEAN,   0, 1 },
    { "Pulse Headphones",     3000,  50000, 100,  -30, 100, GL_RANK,   60, 0 },
    { "Rogue Energy",         4500,  70000, 100, -100, -15, GL_WINS,   20, 0 },
    { "Sunny Cereal",         3500,  60000, 100,   20, 100, GL_REP,    50, 2 },
    { "Kaito Rackets",        5000,  80000,  60,  -40, 100, GL_RANK,   30, 0 },
    { "Miyabi Air",           6500, 100000,  40,  -20, 100, GL_TITLES,  2, 0 },
    { "Orbit Telecom",        8000, 130000,  30, -100, 100, GL_WINS,   35, 0 },
    { "Helios Watches",      10000, 160000,  20,   20, 100, GL_SLAMQF,  2, 2 },
    { "Atlas Bank",          14000, 250000,  10,    0, 100, GL_RANK,    5, 2 },
};
#define SP_COUNT ((int)(sizeof(SP) / sizeof(SP[0])))
const char *SeasonSponsorName(int i) { return i >= 0 && i < SP_COUNT ? SP[i].name : ""; }
static int IncidentCount(void)
{
    int c = 0;
    for (int e = 0; e < SEASON_EVENTS; e++) c += gSeason.cSmash[e] + gSeason.cSwat[e] + gSeason.cWalk[e];
    return c;
}
static int SlamQF(void)   // グランドスラムで準々決勝まで進んだ数
{
    int c = 0;
    for (int e = 0; e < SEASON_EVENTS; e++) if (EV[e].tier == 0) { int r = gSeason.myRes[e]; if (r == SR_WON || (r >= SR_ROUND0 + 2 && r < SR_WON)) c++; }
    return c;
}
// 目標の今の値と、達成しているか
static int GoalNow(int kind)
{
    switch (kind) {
        case GL_RANK: return SeasonRank(SeasonYou());
        case GL_TITLES: return gSeason.titles;
        case GL_SLAMQF: return SlamQF();
        case GL_WINS: return gSeason.wins;
        case GL_CLEAN: return IncidentCount();
        default: return gSeason.rep;
    }
}
static bool GoalMet(int kind, int target)
{
    int v = GoalNow(kind);
    return kind == GL_RANK ? v <= target : kind == GL_CLEAN ? v == 0 : v >= target;
}
const char *SeasonGoalText(int kind, int target)
{
    switch (kind) {
        case GL_RANK:   return TextFormat(TR("Finish the year in the top %d", "年末に世界 %d 位以内"), target);
        case GL_TITLES: return TextFormat(TR("Win %d titles", "優勝 %d 回"), target);
        case GL_SLAMQF: return TextFormat(TR("Reach %d Grand Slam quarterfinals", "グランドスラムでベスト8を %d 回"), target);
        case GL_WINS:   return TextFormat(TR("Win %d main-draw matches", "本戦で %d 勝"), target);
        case GL_CLEAN:  return TR("No broken rackets, no balls into the crowd", "ラケットを壊さない・観客席へ打たない");
        default:        return TextFormat(TR("Reputation %d or higher", "評判 %d 以上"), target);
    }
}
static const char *GoalNowText(int kind)
{
    int v = GoalNow(kind);
    switch (kind) {
        case GL_RANK:   return TextFormat(TR("now #%d", "今 %d 位"), v);
        case GL_CLEAN:  return v ? TextFormat(TR("%d incidents", "%d 回"), v) : TR("clean so far", "ここまで問題なし");
        case GL_REP:    return TextFormat(TR("now %d", "今 %d"), v);
        default:        return TextFormat(TR("now %d", "今 %d"), v);
    }
}
// 自分の今年の目標：年の初めの順位から
static void PickGoal(void)
{
    int rk = SeasonRank(SeasonYou());
    gSeason.goalKind = GL_RANK;
    gSeason.goalTarget = rk > 60 ? 50 : rk > 30 ? 20 : rk > 12 ? 10 : rk > 4 ? 3 : 1;
    if (rk <= 2) { gSeason.goalKind = GL_TITLES; gSeason.goalTarget = 5; }
}
// スポンサーの申し出を 3 つまで（順位と評判で）
static void GenOffers(void)
{
    int rk = SeasonRank(SeasonYou()), cand[SP_COUNT], nc = 0;
    for (int i = 0; i < SP_COUNT; i++) if (rk <= SP[i].minRank && gSeason.rep >= SP[i].repMin && gSeason.rep <= SP[i].repMax && i != gSeason.dealEnded) cand[nc++] = i;
    for (int i = nc - 1; i > 0; i--) { int j = GetRandomValue(0, i), x = cand[i]; cand[i] = cand[j]; cand[j] = x; }
    // 上位ほど良い申し出が来る：大きいスポンサーを前に
    for (int i = 0; i < nc; i++) for (int j = i + 1; j < nc && j < 4; j++) if (SP[cand[j]].weekly > SP[cand[i]].weekly && GetRandomValue(0, 1)) { int x = cand[i]; cand[i] = cand[j]; cand[j] = x; }
    for (int k = 0; k < 3; k++) gSeason.offer[k] = (signed char)(k < nc ? cand[k] : -1);
}
// 申し出を受ける（k = 0〜2）
bool SeasonAcceptOffer(int k)
{
    if (k < 0 || k > 2 || gSeason.sponsor >= 0 || gSeason.offer[k] < 0 || gSeason.finished) return false;
    gSeason.sponsor = gSeason.offer[k];
    gSeason.dealWeek = (signed char)(gSeason.week < SEASON_EVENTS ? gSeason.week : SEASON_EVENTS - 1);
    gSeason.offer[0] = gSeason.offer[1] = gSeason.offer[2] = -1;
    SeasonSave();
    return true;
}
static char sAchMsg[160]; static double sAchT = -100.0;
static void AchToast(int i) { snprintf(sAchMsg, sizeof(sAchMsg), TR("Achievement: %s", "実績解除：%s"), AchName(i)); sAchT = GetTime(); }
static void Unlock(int i) { if (CareerUnlock(i)) AchToast(i); }
// 今の状態で取れる実績
void SeasonCheckAchievements(void)
{
    if (!gSeason.active) return;
    int rk = SeasonRank(SeasonYou());
    if (gCareer.bestRank == 0 || rk < gCareer.bestRank) { gCareer.bestRank = rk; CareerSave(); }
    if (gSeason.bestRank == 0 || rk < gSeason.bestRank) gSeason.bestRank = rk;
    if (rk <= 10) Unlock(5);
    if (rk == 1) Unlock(6);
    if (gSeason.titles + gSeason.cTitles > 0) Unlock(0);
    if (gSeason.slams >= 4) Unlock(7);
    int clay = 0; for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.myRes[e] == SR_WON && EV[e].surface == SURF_CLAY) clay++;
    if (clay >= 3) Unlock(8);
    if (gSeason.surfTitles[0] && gSeason.surfTitles[1] && gSeason.surfTitles[2]) Unlock(9);
    if (gSeason.titles >= 5) Unlock(10);
    if (gSeason.bestStreak >= 20) Unlock(11);
    int prize = gSeason.cPrize; for (int e = 0; e < SEASON_EVENTS; e++) prize += gSeason.prize[e];
    if (prize >= 1000000) Unlock(14);
    if (gSeason.nYears >= 5) Unlock(15);
    if (gSeason.rep >= 50) Unlock(17);
}
const char *SeasonAchToast(void) { return GetTime() - sAchT < 5.0 ? sAchMsg : ""; }

// 年齢と伸びしろ（新しいシーズン・古いセーブ）。上位の架空の選手は 20 代の半ば、下は若手とベテランが混ざる
static void InitAge(SeasonPlayer *p, int k)
{
    if (p->persona < 0) { p->age = 20; p->grow = 0; return; }
    int a = p->persona > 0 ? GetRandomValue(22, 32) : k < 30 ? GetRandomValue(22, 31) : GetRandomValue(18, 33);
    p->age = (unsigned char)a;
    p->grow = (signed char)(a <= 21 ? GetRandomValue(15, 35) : a <= 24 ? GetRandomValue(5, 20) : GetRandomValue(0, 8));
}
static void InitAges(void)
{
    int ord[SEASON_POOL]; StrengthOrder(ord);
    for (int k = 0; k < gSeason.n; k++) if (gSeason.pl[ord[k]].age == 0) InitAge(&gSeason.pl[ord[k]], k);
}
// 1 年たつ：若い選手は伸び、30 を越えると落ちる
static void AgeOne(SeasonPlayer *p)
{
    int a = p->age;
    float g = p->grow / 10.0f, d;
    if (a <= 21) d = g * RandRange(0.6f, 1.4f);
    else if (a <= 24) d = g * 0.6f + RandRange(-0.5f, 1.0f);
    else if (a <= 28) d = RandRange(-0.6f, 0.8f);
    else if (a <= 31) d = RandRange(-1.5f, 0.2f);
    else d = RandRange(-3.0f, -0.8f);
    if (d > 0.0f) { float avg = (p->str[0] + p->str[1] + p->str[2]) / 3.0f; d *= Clamp((74.0f - avg) / 8.0f, 0.0f, 1.0f); }   // 上の方ほど伸びにくい（1 人だけ抜けて勝ち続けないように）
    for (int s = 0; s < SURF_COUNT; s++) p->str[s] = Clamp(p->str[s] + d + RandRange(-0.4f, 0.4f), 30.0f, 82.0f);
    p->age = (unsigned char)(a + 1);
    p->grow = (signed char)(p->grow * 7 / 10);
}
// 引退した選手の枠に新人を入れる（名前は今いる架空の選手と重ならないように）
static void MakeRookie(int pi)
{
    SeasonPlayer *p = &gSeason.pl[pi];
    int fn = 0, ln = 0;
    for (int tries = 0; tries < 80; tries++) {
        fn = GetRandomValue(0, NFN - 1); ln = GetRandomValue(0, NFN - 1);
        bool used = false;
        for (int i = 0; i < gSeason.n && !used; i++) if (i != pi && gSeason.pl[i].persona == 0 && gSeason.pl[i].fn == fn && gSeason.pl[i].ln == ln) used = true;
        if (!used) break;
    }
    memset(p, 0, sizeof(*p));
    p->persona = 0; p->fn = (unsigned char)fn; p->ln = (unsigned char)ln;
    float base = RandRange(41.0f, 51.0f) + (GetRandomValue(0, 9) == 0 ? 5.0f : 0.0f);   // 10 人に 1 人は大物の新人
    int fav = GetRandomValue(0, SURF_COUNT - 1);
    for (int s = 0; s < SURF_COUNT; s++) p->str[s] = base + (s == fav ? 3.0f : -1.5f) + RandRange(-1.5f, 1.5f);
    p->age = (unsigned char)GetRandomValue(18, 20);
    p->grow = (signed char)GetRandomValue(20, 40);
    p->injUntil = -1;
    memset(p->res, -1, sizeof(p->res));
    AiStoryForget(pi); AssignStyle(pi);
    memset(&gSeason.h2h[pi], 0, sizeof(gSeason.h2h[pi]));
    gSeason.h2h[pi].lastEv = -1;
    gSeason.provoked[pi] = 0;
    if (gSeason.nRookie < SEASON_LEAVERS) gSeason.rookie[gSeason.nRookie++] = (short)pi;
}
static void AgeAndRetire(void)
{
    gSeason.nLeft = 0; gSeason.nRookie = 0;
    int ord[SEASON_POOL]; RankOrder(ord);
    for (int k = 0; k < gSeason.n; k++) {
        int pi = ord[k]; SeasonPlayer *p = &gSeason.pl[pi];
        if (p->persona < 0) continue;
        int a = p->age; float avg = (p->str[0] + p->str[1] + p->str[2]) / 3.0f;
        float pr = 0.0f;
        if (a >= 32) pr = 0.22f + 0.18f * (a - 32);         // 32 歳から引退が増える（36 歳でほぼ全員）
        else if (a >= 29 && avg < 44.0f) pr = 0.25f;         // 下位のベテランは早めに
        else if (a >= 26 && avg < 39.0f) pr = 0.20f;
        if (p->persona > 0) pr *= 0.6f;   // スター選手は少し長く続ける
        if (pi == gSeason.rival && a < 36) pr = 0.0f;   // 同期のライバルは長く続ける
        if (RandRange(0.0f, 1.0f) < pr) {
            if (gSeason.nLeft < SEASON_LEAVERS) {
                int i = gSeason.nLeft++;
                snprintf(gSeason.leftName[i], sizeof(gSeason.leftName[i]), "%s", SeasonPlayerName(pi));
                gSeason.leftAge[i] = (unsigned char)a;
                int t = 0; for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.champ[e] == pi) t++;
                gSeason.leftTitles[i] = (short)t;
            }
            if (gSeason.yNo1 == pi) gSeason.yNo1 = -1;
            SaveRetireeGreat(pi);   // 名選手は偉人として残る（ほかのセーブでも）
            if (pi == gSeason.rival) gSeason.rival = -1;
            MakeRookie(pi);
        } else AgeOne(p);
    }
}
// 1 年分の記録を消す（ポイント・対戦成績・お金・評判は持ち越す）
static void ResetYear(void)
{
    for (int e = 0; e < SEASON_EVENTS; e++) {
        gSeason.myRes[e] = SR_NONE; gSeason.myPts[e] = 0;
        gSeason.champ[e] = gSeason.runner[e] = gSeason.upset[e] = -1;
        gSeason.rankAfter[e] = 0; gSeason.injNews[e] = -1;
        gSeason.cSmash[e] = gSeason.cSwat[e] = gSeason.cBoo[e] = gSeason.cPen[e] = gSeason.cWalk[e] = 0; gSeason.repAfter[e] = 0;
        gSeason.rivalOpp[e] = -1; gSeason.rivalWon[e] = gSeason.rivalWhy[e] = 0;
        gSeason.nM[e] = 0;
        gSeason.giantW[e] = gSeason.giantL[e] = -1; gSeason.giantScore[e][0] = 0; gSeason.finalScore[e][0] = 0; gSeason.qrunP[e] = -1;
        gSeason.prize[e] = gSeason.cost[e] = gSeason.income[e] = 0; gSeason.prac[e] = -1; gSeason.teamNews[e] = 0;
        for (int j = 0; j < 8; j++) gSeason.press[e][j] = -1;
        gSeason.recNews[e] = 0; gSeason.recVal[e] = 0; gSeason.rivalRankAfter[e] = 0;
        gSeason.aiNick[e] = gSeason.aiFirst[e] = gSeason.finalPair[e] = -1;
    }
    gSeason.returnWeek = gSeason.returnWeek == -2 ? -2 : -1;
    for (int i = 0; i < gSeason.n; i++) { gSeason.pl[i].injUntil = -1; memset(gSeason.pl[i].res, -1, sizeof(gSeason.pl[i].res)); }
    memset(gSeason.provoked, 0, sizeof(gSeason.provoked));
    gSeason.titles = gSeason.slams = gSeason.wins = gSeason.losses = gSeason.injuries = 0;
    for (int s = 0; s < 3; s++) { gSeason.surfW[s] = gSeason.surfL[s] = 0; }
    gSeason.week = 0; gSeason.finished = false; gSeason.fatigue = 0.0f; gSeason.injuryLeft = 0; gSeason.inEvent = false; gSeason.awardsSeen = false;
    gSeason.sponsor = -1; gSeason.dealWeek = gSeason.dealEndWeek = -1; gSeason.dealEndWhy = 0; gSeason.dealEnded = -1;
}
// 年末：表彰を見たあと、次の年へ
void SeasonNextYear(void)
{
    if (!gSeason.finished || DEMO_ONLY) return;   // 体験版は 1 年目まで
    int me = SeasonYou(), rk = SeasonRank(me);
    int yp = 0; for (int e = 0; e < SEASON_EVENTS; e++) yp += gSeason.prize[e];
    if (gSeason.nYears >= SEASON_YEARS) {   // いちばん古い年を捨てる
        memmove(gSeason.yRank, gSeason.yRank + 1, sizeof(short) * (SEASON_YEARS - 1)); memmove(gSeason.yTitles, gSeason.yTitles + 1, sizeof(short) * (SEASON_YEARS - 1));
        memmove(gSeason.ySlams, gSeason.ySlams + 1, sizeof(short) * (SEASON_YEARS - 1)); memmove(gSeason.yWins, gSeason.yWins + 1, sizeof(short) * (SEASON_YEARS - 1));
        memmove(gSeason.yLosses, gSeason.yLosses + 1, sizeof(short) * (SEASON_YEARS - 1)); memmove(gSeason.yPrize, gSeason.yPrize + 1, sizeof(int) * (SEASON_YEARS - 1));
        gSeason.nYears = SEASON_YEARS - 1;
    }
    int y = gSeason.nYears++;
    gSeason.yRank[y] = (short)rk; gSeason.yTitles[y] = (short)gSeason.titles; gSeason.ySlams[y] = (short)gSeason.slams;
    gSeason.yWins[y] = (short)gSeason.wins; gSeason.yLosses[y] = (short)gSeason.losses; gSeason.yPrize[y] = yp;
    gSeason.cTitles += gSeason.titles; gSeason.cSlams += gSeason.slams; gSeason.cWins += gSeason.wins; gSeason.cLosses += gSeason.losses; gSeason.cPrize += yp;
    if (gSeason.sponsor >= 0 && GoalMet(SP[gSeason.sponsor].goal, SP[gSeason.sponsor].target)) { gSeason.money += SP[gSeason.sponsor].bonus; Unlock(16); }
    if (rk == 1) Unlock(12);
    CareerAddHof(2027 + gSeason.year, rk, gSeason.titles, gSeason.slams, gSeason.wins, gSeason.losses, gSeason.women, SeasonYouName());
    {   // 年末の 1 位（名前も残す：引退することがある）
        int ord[SEASON_POOL]; RankOrder(ord);
        gSeason.yNo1 = (short)ord[0];
        snprintf(gSeason.yNo1Name, sizeof(gSeason.yNo1Name), "%s", SeasonPlayerName(ord[0]));
    }
    SaveYouGreat();   // 自分の通算を偉人の表に（毎年）
    AgeAndRetire();
    ResetYear();
    gSeason.year++;
    gSeason.youAge++;
    ReelReset(); remove(ReelFile());   // 名場面は 1 年ごと
    gSeason.rep = gSeason.rep * 6 / 10;   // 評判は少し落ち着く
    gSeason.seed = (unsigned)GetRandomValue(1, 0x7fffffff);
    gSeason.rankStart = (short)SeasonRank(me);
    GenOffers(); PickGoal();
    SeasonCheckAchievements();
    SeasonSave();
}
// コーチとコートの慣れ：相手の強さの上乗せを減らす（0〜0.1 くらい）
float SeasonPrepBonus(int surface)
{
    if (!gSeason.active) return 0.0f;
    return 0.02f * (gSeason.coach % 3) + 0.06f * Clamp01(gSeason.acclim[surface % 3]);
}
// 週ごとのお金：コーチ・トレーナー・遠征・練習を払って、スポンサーからもらう
static void SettleWeek(int w, bool rested)
{
    int pr = gSeason.prac[w];
    int c = WeekFees() + (rested ? PracticeCost(pr) : TravelCost(w));
    int in = gSeason.sponsor >= 0 ? SP[gSeason.sponsor].weekly : 0;
    gSeason.cost[w] = c; gSeason.income[w] = in;
    gSeason.money += in - c;
    if (gSeason.money < 0 && (gSeason.coach || gSeason.physio || gSeason.analyst)) { gSeason.coach = 0; gSeason.physio = false; gSeason.analyst = false; gSeason.teamNews[w] |= 4; }   // お金が尽きた：チームを解散
    // スポンサーの条件
    if (gSeason.sponsor >= 0) {
        int cl = SP[gSeason.sponsor].clause, why = 0;
        if (cl == 1 && IncidentCount() >= 2) why = 1;
        if (cl == 2 && gSeason.rep < -20) why = 2;
        if (why) { gSeason.dealEnded = (signed char)gSeason.sponsor; gSeason.sponsor = -1; gSeason.dealEndWeek = (signed char)w; gSeason.dealEndWhy = (signed char)why; GenOffers(); }
    }
}
// この大会の結果で何位になりそうか（ほかの選手のポイントは今のまま）
static int ProjRank(int ev, int newPts)
{
    int me = SeasonYou(), tot = SeasonTotal(me) - gSeason.pl[me].pts[ev] + newPts, r = 1;
    for (int i = 0; i < gSeason.n; i++) if (i != me && SeasonTotal(i) > tot) r++;
    return r;
}
int SeasonProjRank(int ev, int wins) { return ev >= 0 && ev < SEASON_EVENTS ? ProjRank(ev, PointsFor(ev, wins)) : SeasonRank(SeasonYou()); }
int SeasonProjRankPts(int ev, int pts) { return ev >= 0 && ev < SEASON_EVENTS ? ProjRank(ev, pts) : SeasonRank(SeasonYou()); }
// この試合に勝つと何が起きるか
const char *SeasonStakeText(const Tournament *t, bool matchPoint)
{
    if (!t || !gSeason.active || t->event < 0 || t->event >= SEASON_EVENTS || t->champion || t->playerOut) return "";
    static char b[220];
    int ev = t->event;
    if (t->qualOpp >= 0) return t->qualIdx >= t->nQual - 1 ? TR("Win to reach the main draw", "勝てば本戦入り") : TR("Win to reach the last round of qualifying", "勝てば予選決勝へ");
    int nowP, winP;
    bool title = false;
    if (EV[ev].tier == 3) {
        int me = -1; for (int e = 0; e < t->nEnt; e++) if (t->slot[e] < 0) me = e;
        nowP = me >= 0 ? EntrantPoints(ev, t, me) : 0;
        winP = nowP + (t->rr ? 200 : t->round == 0 ? 400 : 500);
        title = !t->rr && t->round == t->rounds - 1;
    } else {
        nowP = PointsFor(ev, t->round); winP = PointsFor(ev, t->round + 1);
        title = t->round == t->rounds - 1;
    }
    int r0 = ProjRank(ev, nowP), r1 = ProjRank(ev, winP), best = gSeason.bestRank > 0 ? gSeason.bestRank : 999;
    const char *extra = "";
    if (r1 <= 1 && r0 > 1) extra = TR(", world No.1!", "・世界1位に！");
    else if (r1 <= 10 && r0 > 10 && best > 10) extra = TR(", first time in the top 10", "・初のトップ10");
    else if (ev < SEASON_EVENTS - 1 && r0 > 8 && r1 <= 8 && ev >= 14) extra = TR(", into the Finals places", "・ファイナル圏内");
    else if (r1 < best) extra = TR(", career high", "・自己最高");
    const char *tt = title ? TR("the title, ", "優勝・") : "";
    if (matchPoint) snprintf(b, sizeof(b), TR("This point: %s+%d pts - about #%d%s", "この 1 ポイントで %s+%d ポイント ・ %d 位前後%s"), tt, winP - nowP, r1, extra);
    else snprintf(b, sizeof(b), TR("At stake: %s+%d pts - about #%d%s", "勝てば %s+%d ポイント ・ %d 位前後%s"), tt, winP - nowP, r1, extra);
    return b;
}
// 練習の週（大会に出ない週）
static void DoPractice(int ev)
{
    int pr = gSeason.injuryLeft > 0 ? PR_REST : gSeason.practice % PR_COUNT;
    gSeason.prac[ev] = (signed char)pr;
    for (int s = 0; s < 3; s++) gSeason.acclim[s] *= 0.85f;
    if (pr == PR_TRAIN) {
        if (gYouPersona == 0) CustomAddXp(4 + 2 * (gSeason.coach % 3));
        for (int s = 0; s < 3; s++) gSeason.acclim[s] = Clamp01(gSeason.acclim[s] + 0.12f);
    } else if (pr == PR_SURFACE && ev + 1 < SEASON_EVENTS) {
        int s = EV[ev + 1].surface;
        gSeason.acclim[s] = Clamp01(gSeason.acclim[s] + 0.6f + 0.1f * (gSeason.coach % 3));
    }
}
// チームを変える（雇う・やめる）
void SeasonSetCoach(int c)
{
    c = ((c % 3) + 3) % 3;
    if (c == gSeason.coach) return;
    int w = gSeason.week < SEASON_EVENTS ? gSeason.week : SEASON_EVENTS - 1;
    if (c > gSeason.coach) gSeason.teamNews[w] |= c == 2 ? 2 : 1;
    gSeason.coach = c; SeasonSave();
}
void SeasonSetPhysio(bool on) { int w = gSeason.week < SEASON_EVENTS ? gSeason.week : SEASON_EVENTS - 1; if (on && !gSeason.physio) gSeason.teamNews[w] |= 8; gSeason.physio = on; SeasonSave(); }
void SeasonSetPractice(int pr) { gSeason.practice = ((pr % PR_COUNT) + PR_COUNT) % PR_COUNT; SeasonSave(); }

// ---- 記者会見（試合のあと） ----
static struct { int opp, next, ev, round, j, sel, kind; bool won, champ; double t0; } sPress;
bool SeasonPressDue(const Tournament *t, bool won, bool retired)
{
    if (!t || t->event < 0 || retired || t->qualOpp >= 0) return false;
    int opp = TourOpponentPool(t);
    if (opp < 0 || opp >= gSeason.n) return false;
    int me = SeasonYou(), mr = SeasonRank(me), orr = SeasonRank(opp);
    if (!won) return true;                                           // 負けた試合
    if (!t->rr && t->rounds - t->round <= 3) return true;            // 準々決勝から
    if (t->rr) return true;                                          // ファイナル
    if (SeasonRivalWhy(opp) != RV_NONE) return true;                 // 因縁の試合
    if (orr <= 20 && mr - orr >= 15) return true;                    // 大物食い
    return false;
}
void SeasonPressBegin(int opp, bool won, int nextOpp, int ev, int round)
{
    memset(&sPress, 0, sizeof(sPress));
    sPress.opp = opp; sPress.won = won; sPress.next = nextOpp; sPress.ev = ev; sPress.round = round;
    sPress.j = ev >= 0 && ev < SEASON_EVENTS ? gSeason.nM[ev] - 1 : -1;
    sPress.champ = won && nextOpp < 0;
    sPress.t0 = GetTime();
    sPress.kind = (int)(((gSeason.seed ? gSeason.seed : 1u) + (unsigned)(ev * 13 + round * 7 + opp)) % 3u);
}
static void PressApply(int choice)
{
    int c = sPress.won ? choice : PC_PRAISE + choice;
    int ev = sPress.ev, j = sPress.j;
    if (ev >= 0 && ev < SEASON_EVENTS && j >= 0 && j < 8) gSeason.press[ev][j] = (signed char)c;
    switch (c) {
        case PC_HUMBLE:    gSeason.rep += 3; break;
        case PC_CONFIDENT: gSeason.rep -= 1; break;
        case PC_TAUNT:     gSeason.rep -= 5; { int t = sPress.next >= 0 ? sPress.next : sPress.opp; if (t >= 0 && t < SEASON_POOL) gSeason.provoked[t] = 1; } break;
        case PC_PRAISE:    gSeason.rep += 4; break;
        case PC_COMPLAIN:  gSeason.rep -= 6; if (sPress.opp >= 0 && sPress.opp < SEASON_POOL) gSeason.provoked[sPress.opp] = 1; break;
        default:           gSeason.rep -= 2; break;
    }
    if (gSeason.rep > 100) gSeason.rep = 100;
    if (gSeason.rep < -100) gSeason.rep = -100;
    SeasonCheckAchievements();
    SeasonSave();
}

// ======================= 同期のライバル・自分の年齢・国・分析担当と作戦・プロテクトランキング・歴代記録 =======================
int gSeasonNewNation = 0;
float gPlanErrMul = 1.0f;
static const struct { const char *en, *ja, *key; } NAT[NATION_COUNT] = {
    { "Japan", "日本", "JAPAN" }, { "USA", "アメリカ", "USA" }, { "France", "フランス", "FRANCE" }, { "Spain", "スペイン", "SPAIN" },
    { "Italy", "イタリア", "ITALY" }, { "Great Britain", "イギリス", ", UK" }, { "Germany", "ドイツ", "GERMANY" }, { "Australia", "オーストラリア", "AUSTRALIA" },
    { "Canada", "カナダ", "CANADA" }, { "Netherlands", "オランダ", "NETHERLANDS" }, { "Austria", "オーストリア", "AUSTRIA" }, { "China", "中国", "CHINA" },
};
const char *SeasonNationName(int n) { n = ((n % NATION_COUNT) + NATION_COUNT) % NATION_COUNT; return gLang == LANG_JA ? NAT[n].ja : NAT[n].en; }
bool SeasonIsHome(int ev)
{
    if (!gSeason.active || ev < 0 || ev >= SEASON_EVENTS) return false;
    return strstr(EV[ev].placeEn, NAT[((gSeason.nation % NATION_COUNT) + NATION_COUNT) % NATION_COUNT].key) != NULL;
}
// 同期のライバル：下の方の架空の選手を 1 人、自分と同じ年齢・大きな伸びしろの新人にする
static void PickRival(void)
{
    int ord[SEASON_POOL]; RankOrder(ord);
    int pick = -1;
    for (int k = gSeason.n - 1; k >= gSeason.n - 25 && k >= 0; k--) if (gSeason.pl[ord[k]].persona == 0) { pick = ord[k]; if (GetRandomValue(0, 2) == 0) break; }
    if (pick < 0) { gSeason.rival = -1; return; }
    SeasonPlayer *p = &gSeason.pl[pick];
    float base = RandRange(47.0f, 51.0f); int fav = GetRandomValue(0, SURF_COUNT - 1);
    for (int s = 0; s < SURF_COUNT; s++) p->str[s] = base + (s == fav ? 3.0f : -1.0f) + RandRange(-1.0f, 1.0f);
    p->age = (unsigned char)gSeason.youAge; p->grow = 42;   // 毎年ぐんぐん伸びる
    gSeason.rival = pick;
    for (int e = 0; e < SEASON_EVENTS; e++) gSeason.rivalRankAfter[e] = 0;
}
// 作戦・地元：相手の上乗せから引く分（プラスほど相手が楽）と、自分のミスの倍率
float SeasonMatchMods(const Tournament *t, float *errMul)
{
    float b = 0.0f, em = 1.0f;
    if (!gSeason.active || !t || t->event < 0) { if (errMul) *errMul = 1.0f; return 0.0f; }
    switch (gSeason.plan) {
        case 1: b += gSeason.analyst ? 0.05f : 0.01f; break;   // 弱点を突く（分析担当がいれば大きく効く）
        case 2: b -= 0.02f; em = 0.88f; break;                  // 守り重視：ミスが減るが、相手に押される
        case 3: b += 0.03f; em = 1.12f; break;                  // 攻撃重視：相手を押すが、ミスが増える
        default: break;
    }
    if (SeasonIsHome(t->event)) b += 0.03f;   // 地元の声援
    if (errMul) *errMul = em;
    return b;
}
// 分析担当の報告：相手の特徴（選手の癖と、コート別の強さ・今季の調子から）
static const char *ScoutReport(int opp, int surf)
{
    static char b[256]; b[0] = 0;
    if (opp < 0 || opp >= gSeason.n) return b;
    int p = gSeason.pl[opp].persona, k = 0;
    const char *tags[6]; int nt = 0;
    if (p == 0) {   // 架空の選手：プレースタイルから
        switch (gSeason.pl[opp].style) {
            case PS_BIGSERVE: tags[nt++] = TR("big server - get the return back", "ビッグサーバー：リターンを返すことが第一"); break;
            case PS_COUNTER:  tags[nt++] = TR("counterpuncher - be patient, then attack", "カウンターパンチャー：辛抱して、最後に攻める"); break;
            case PS_NET:      tags[nt++] = TR("rushes the net - pass or lob", "ネットに出てくる：パスかロブで"); break;
            case PS_ALLROUND: tags[nt++] = TR("all-rounder - no easy points", "オールラウンダー：楽なポイントはない"); break;
            default:          tags[nt++] = TR("baseliner - move them side to side", "ベースライナー：左右に振ろう"); break;
        }
    }
    if (p > 0) {
        const Persona *q = &PERSONAS[p];
        if (q->serveAdd >= 8.0f) tags[nt++] = TR("big server", "サーブが強い");
        if (q->serveVolley >= 0.2f || q->netRushMul >= 1.3f) tags[nt++] = TR("comes to the net - pass or lob", "ネットに出てくる：パスかロブで");
        if (q->backSlice >= 0.4f) tags[nt++] = TR("slices the backhand - attack it", "バックはスライスが多い：バック側を攻めよう");
        if (q->speedAdd >= 0.3f) tags[nt++] = TR("very fast - be patient", "足が速い：あせらずに");
        if (q->errMul >= 1.05f) tags[nt++] = TR("makes errors - keep the ball in play", "ミスが出やすい：つなげば崩れる");
        if (q->clutch <= 0.3f && nt < 5) tags[nt++] = TR("tight on big points", "大事な場面で硬くなる");
        if (q->lefty && nt < 5) tags[nt++] = TR("left-handed", "左利き");
    }
    const float *st = gSeason.pl[opp].str;
    int best = st[0] >= st[1] && st[0] >= st[2] ? 0 : st[1] >= st[2] ? 1 : 2, worst = st[0] <= st[1] && st[0] <= st[2] ? 0 : st[1] <= st[2] ? 1 : 2;
    if (worst == surf && best != surf && nt < 6) tags[nt++] = TextFormat(TR("weaker on %s", "%sは苦手"), SurfName(surf));
    else if (best == surf && nt < 6) tags[nt++] = TextFormat(TR("strong on %s", "%sが得意"), SurfName(surf));
    if (nt == 0) tags[nt++] = TR("solid all-rounder - no clear weakness", "穴の少ないオールラウンダー");
    for (int i = 0; i < nt && k < (int)sizeof(b) - 80; i++) k += snprintf(b + k, sizeof(b) - k, "%s%s", i ? TR("  ・  ", " ・ ") : "", tags[i]);
    return b;
}
// 歴代記録の記事：優勝したときに、歴代 1 位（自分以外）に迫った・破ったか
static void RecordCheck(int ev)
{
    int me = SeasonYou(), bestT = 0, bestS = 0;
    for (int i = 0; i < gSeason.n; i++) if (i != me) { if (gSeason.pl[i].cT > bestT) bestT = gSeason.pl[i].cT; if (gSeason.pl[i].cS > bestS) bestS = gSeason.pl[i].cS; }
    for (int i = 0; i < gCareer.nGreats; i++) if (!(gCareer.greats[i].you && gCareer.greats[i].id == gSeason.careerId)) {
        if (gCareer.greats[i].titles > bestT) bestT = gCareer.greats[i].titles;
        if (gCareer.greats[i].slams > bestS) bestS = gCareer.greats[i].slams;
    }
    int t = gSeason.pl[me].cT, s = gSeason.pl[me].cS, code = 0;
    if (EV[ev].tier == 0 && bestS > 0 && s == bestS + 1) code = 4;
    else if (bestT > 0 && t == bestT + 1) code = 3;
    else if (EV[ev].tier == 0 && bestS >= 3 && bestS - s >= 1 && bestS - s <= 2) code = 2;
    else if (bestT >= 10 && bestT - t >= 1 && bestT - t <= 2) code = 1;
    gSeason.recNews[ev] = (unsigned char)code;
    int rec = code == 2 || code == 4 ? (code == 4 ? s : bestS) : (code == 3 ? t : bestT), left = code == 1 ? bestT - t : code == 2 ? bestS - s : 0;
    gSeason.recVal[ev] = (short)((rec > 2000 ? 2000 : rec) * 16 + (left & 15));
}
// 自分を偉人として残す（毎年の終わり・引退のとき）
static void SaveYouGreat(void)
{
    Great g = { 0 };
    int me = SeasonYou();
    snprintf(g.name, sizeof(g.name), "%s", SeasonYouName());
    g.titles = gSeason.pl[me].cT; g.slams = gSeason.pl[me].cS; g.w1 = gSeason.pl[me].w1;
    g.best = (short)(gSeason.bestRank > 0 ? gSeason.bestRank : SeasonRank(me)); g.years = (short)(gSeason.nYears + (gSeason.retired || !gSeason.finished ? 1 : 0));   // 年末（次の年へ）は数え終わっている
    g.you = true; g.women = gSeason.women; g.id = gSeason.careerId;
    CareerUpsertGreat(&g);
}
// 引退する名選手を偉人に（優勝 5 回以上・グランドスラム・1 位になったことがある）
static void SaveRetireeGreat(int pi)
{
    const SeasonPlayer *p = &gSeason.pl[pi];
    if (p->cT < 5 && p->cS < 1 && p->w1 < 1) return;
    Great g = { 0 };
    snprintf(g.name, sizeof(g.name), "%s", SeasonPlayerName(pi));
    g.titles = p->cT; g.slams = p->cS; g.w1 = p->w1; g.best = 0; g.years = 0; g.you = false; g.women = gSeason.women; g.id = gSeason.careerId;
    CareerUpsertGreat(&g);
}

// ======================= AI 選手どうしの物語：プレースタイル・異名・初優勝・決勝で何度も当たる 2 人 =======================
const char *SeasonStyleName(int st)
{
    switch (st) {
        case PS_BIGSERVE: return TR("Big server", "ビッグサーバー");
        case PS_BASELINE: return TR("Baseliner", "ベースライナー");
        case PS_COUNTER:  return TR("Counterpuncher", "カウンターパンチャー");
        case PS_ALLROUND: return TR("All-rounder", "オールラウンダー");
        case PS_NET:      return TR("Net rusher", "ネットプレーヤー");
        default:          return "";
    }
}
// プレースタイル：選手たちは癖から、架空の選手は名前から
static void AssignStyle(int pi)
{
    SeasonPlayer *p = &gSeason.pl[pi];
    if (p->persona < 0) { p->style = PS_NONE; return; }
    if (p->persona > 0) {
        const Persona *q = &PERSONAS[p->persona];
        p->style = q->serveVolley >= 0.2f || q->netRushMul >= 1.3f ? PS_NET : q->serveAdd >= 8.0f ? PS_BIGSERVE : q->speedAdd >= 0.3f ? PS_COUNTER : q->errMul <= 0.95f ? PS_ALLROUND : PS_BASELINE;
        return;
    }
    unsigned h = (unsigned)NameSeed(SeasonPlayerName(pi));
    static const unsigned char W[10] = { PS_BASELINE, PS_BASELINE, PS_BASELINE, PS_BIGSERVE, PS_BIGSERVE, PS_COUNTER, PS_COUNTER, PS_ALLROUND, PS_ALLROUND, PS_NET };
    p->style = W[h % 10];
}
static int FavSurf(int pi) { const float *s = gSeason.pl[pi].str; return s[0] >= s[1] && s[0] >= s[2] ? 0 : s[1] >= s[2] ? 1 : 2; }
// 異名：スタイルと得意なコートから（同じ組み合わせでも名前で 2 つから選ぶ）
const char *SeasonNickname(int pi)
{
    if (pi < 0 || pi >= gSeason.n || !gSeason.pl[pi].nick) return "";
    static const char *NJ[PS_COUNT][3][2] = {
        { { "", "" }, { "", "" }, { "", "" } },
        { { "ハードコートの大砲", "鉄腕サーバー" }, { "赤土の大砲", "クレーの重砲" }, { "芝の大砲", "芝のサービスマシン" } },
        { { "ハードコートの職人", "ストロークの鬼" }, { "クレーの職人", "赤土の闘士" }, { "芝の職人", "芝の精密機械" } },
        { { "鉄壁", "コートの番人" }, { "赤土の壁", "粘りの鬼" }, { "芝の壁", "拾い屋" } },
        { { "万能の天才", "コートの支配者" }, { "赤土の芸術家", "クレーの万能型" }, { "芝の名手", "オールコートの天才" } },
        { { "ネットの魔術師", "ボレーの職人" }, { "赤土の突撃隊", "攻めのボレーヤー" }, { "芝のボレーヤー", "ネットの支配者" } },
    };
    static const char *NE[PS_COUNT][3][2] = {
        { { "", "" }, { "", "" }, { "", "" } },
        { { "The Hard-Court Cannon", "The Ace Machine" }, { "The Red-Clay Cannon", "The Clay Hammer" }, { "The Grass Cannon", "The Lawn Missile" } },
        { { "The Hard-Court Craftsman", "The Groundstroke Engine" }, { "The Clay Craftsman", "The Red Warrior" }, { "The Grass Craftsman", "The Precision Machine" } },
        { { "The Wall", "The Retriever" }, { "The Red Wall", "The Grinder" }, { "The Grass Wall", "The Escape Artist" } },
        { { "The Complete Player", "The Court Master" }, { "The Clay Artist", "The Clay All-Rounder" }, { "The Grass Maestro", "The All-Court Genius" } },
        { { "The Net Magician", "The Volley Craftsman" }, { "The Clay Charger", "The Attacking Volleyer" }, { "The Lawn Volleyer", "The Net Master" } },
    };
    int st = gSeason.pl[pi].style % PS_COUNT; if (st == PS_NONE) st = PS_BASELINE;
    int v = (unsigned)NameSeed(SeasonPlayerName(pi)) % 2u;
    return gLang == LANG_JA ? NJ[st][FavSurf(pi)][v] : NE[st][FavSurf(pi)][v];
}
// 大会が終わった：初優勝・異名・決勝の再戦（本物のシーズンの間だけ）
static void AiStoryAfterEvent(int ev)
{
    gSeason.aiNick[ev] = gSeason.aiFirst[ev] = gSeason.finalPair[ev] = -1;
    int ch = gSeason.champ[ev], ru = gSeason.runner[ev], me = SeasonYou();
    if (ch < 0 || ch >= gSeason.n) return;
    if (ch != me && gSeason.pl[ch].persona == 0 && gSeason.pl[ch].cT == 1) gSeason.aiFirst[ev] = (short)ch;   // 架空の選手の初優勝
    if (ch != me && !gSeason.pl[ch].nick && (gSeason.pl[ch].cT >= 3 || gSeason.pl[ch].cS >= 1)) { gSeason.pl[ch].nick = 1; gSeason.aiNick[ev] = (short)ch; }   // 異名がつく
    if (ru >= 0 && ru < gSeason.n && ch != me && ru != me) {   // 決勝の組み合わせ（同じ 2 人が何度目か）
        int a = ch < ru ? ch : ru, b = ch < ru ? ru : ch, k = -1;
        for (int i = 0; i < gSeason.nfp; i++) if (gSeason.fpair[i].a == a && gSeason.fpair[i].b == b) k = i;
        if (k < 0) {
            if (gSeason.nfp < 32) k = gSeason.nfp++;
            else { k = 0; for (int i = 1; i < 32; i++) if (gSeason.fpair[i].meet < gSeason.fpair[k].meet) k = i; }   // いちばん少ない組と入れ替える
            gSeason.fpair[k].a = (short)a; gSeason.fpair[k].b = (short)b; gSeason.fpair[k].meet = 0; gSeason.fpair[k].aw = 0;
        }
        if (gSeason.fpair[k].meet < 250) gSeason.fpair[k].meet++;
        if (ch == a && gSeason.fpair[k].aw < 250) gSeason.fpair[k].aw++;
        if (gSeason.fpair[k].meet >= 2) gSeason.finalPair[ev] = (short)k;
    }
}
// 引退した選手の枠：決勝の対戦の記録から外す
static void AiStoryForget(int pi)
{
    int w = 0;
    for (int i = 0; i < gSeason.nfp; i++) if (gSeason.fpair[i].a != pi && gSeason.fpair[i].b != pi) gSeason.fpair[w++] = gSeason.fpair[i];
    gSeason.nfp = w;
}

// ======================= 偉人とのエキシビション =======================
int gExhibGreat = -1;
// 偉人の強さ：グランドスラムと優勝の数から（58〜78）。名前が選手たちの誰かなら、その選手の癖と見た目
bool SeasonExhibitionSetup(int *persona, int *lookSeed, char *name, int nameCap, float *boost, int *setsToWin, int *surface)
{
    if (gExhibGreat < 0 || gExhibGreat >= gCareer.nGreats) return false;
    const Great *g = &gCareer.greats[gExhibGreat];
    int ps = 0;
    for (int p = 1; p < PERSONA_COUNT; p++) if (!strcmp(PERSONAS[p].name, g->name) && PERSONAS[p].female == gSeason.women) ps = p;
    float str = Clamp(58.0f + 2.0f * (g->slams > 10 ? 10 : g->slams) + 0.15f * g->titles + (g->w1 > 0 ? 2.0f : 0.0f), 58.0f, 78.0f);
    *persona = ps; *lookSeed = ps == 0 ? NameSeed(g->name) : -1;
    snprintf(name, nameCap, "%s", g->name);
    *boost = Clamp((str - 56.0f) / 24.0f, -0.12f, 0.55f) + 0.05f;   // 大会の決勝くらいの手ごわさ
    *setsToWin = gSeason.lengthMode == 1 ? 1 : gSeason.lengthMode == 2 ? 0 : 2;
    *surface = gSeason.week < SEASON_EVENTS ? EV[gSeason.week].surface : SURF_HARD;
    return true;
}
void SeasonExhibitionResult(bool won, const char *score)
{
    if (gExhibGreat < 0 || gExhibGreat >= gCareer.nGreats) return;
    Great *g = &gCareer.greats[gExhibGreat];
    if (won) g->exW++; else g->exL++;
    CareerSave();
    snprintf(sAchMsg, sizeof(sAchMsg), won ? TR("Exhibition: you beat the great %s %s  (%d-%d)", "エキシビション：偉人 %s に勝利 %s（通算 %d 勝 %d 敗）") : TR("Exhibition: the great %s won %s  (%d-%d)", "エキシビション：偉人 %s に敗れる %s（通算 %d 勝 %d 敗）"),
             g->name, score ? score : "", g->exW, g->exL);
    sAchT = GetTime();
    gExhibGreat = -1;
}

// ---- 保存（sweetspot_season.txt） ----
// セーブは 3 つ（sweetspot_season_1.txt〜_3.txt）。自分の選手（能力・育成・見た目）もセーブごとに持つ
static int sSlot = 1;
bool gSeasonOwnsCustom = false;   // シーズン中は自分の選手をセーブの方に保存する（ふだんの自分の選手のファイルは書かない）
void SeasonSetSlot(int slot) { sSlot = slot < 1 ? 1 : slot > SEASON_SLOTS ? SEASON_SLOTS : slot; }
int  SeasonGetSlot(void) { return sSlot; }
static const char *SlotFile(int slot) { return TextFormat("sweetspot_season_%d.txt", slot); }
static const char *ReelFile(void) { static char b[600]; char fn[64]; snprintf(fn, sizeof(fn), "sweetspot_reel_%d.bin", sSlot); snprintf(b, sizeof(b), "%s", SaveFile(fn)); return b; }
void SeasonReelSave(void) { ReelSave(ReelFile()); }
#define SEASON_FILE SlotFile(sSlot)
void SeasonSave(void)
{
    char fname[64]; snprintf(fname, sizeof(fname), "%s", SEASON_FILE);
    FILE *f = fopen(SaveFile(fname), "w");
    if (!f) return;
    {   // 一覧用のまとめ（読み込まずにセーブを選ぶ画面に出す）と、自分の選手
        int me = SeasonYou();
        fprintf(f, "seed=%u\n", gSeason.seed);
        fprintf(f, "v=2\nsummary=%d %d %d %d %d %d\n", gSeason.week, SeasonRank(me), SeasonTotal(me), gSeason.titles, gSeason.finished, gSeason.year);
        fprintf(f, "cp=%d %d %d %d %d %d %d %d %d %d", gCustom.lv[0], gCustom.lv[1], gCustom.lv[2], gCustom.lv[3], gCustom.lv[4], gCustom.lv[5], gCustom.heightCm, gCustom.type, gCustom.lefty, gCustom.oneHanded);
        for (int k = 0; k < CPL_COUNT; k++) fprintf(f, " %d", gCustom.look[k]);
        fprintf(f, " %d %d\nname=%s\n", gCustom.xp, gCustom.bonus, gPlayerName[0] ? gPlayerName : "-");
        for (int i = 0; i < gSeason.n; i++) if (gSeason.h2h[i].w + gSeason.h2h[i].l > 0)
            fprintf(f, "h%d=%d %d %d %d %d %s\n", i, gSeason.h2h[i].w, gSeason.h2h[i].l, gSeason.h2h[i].lastEv, gSeason.h2h[i].lastRound, gSeason.h2h[i].lastWon, gSeason.h2h[i].lastScore[0] ? gSeason.h2h[i].lastScore : "-");
    }
    fprintf(f, "ai=%d\nstyle=%d\nwomen=%d\nlength=%d\nweek=%d\nfatigue=%.1f\ninjury=%d\ntitles=%d\nslams=%d\nfinished=%d\nyou=%d\nn=%d\n",
            gSeason.aiLevel, gSeason.style, gSeason.women, gSeason.lengthMode, gSeason.week, gSeason.fatigue, gSeason.injuryLeft, gSeason.titles, gSeason.slams, gSeason.finished, gSeason.youPersona, gSeason.n);
    for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, "res%d=%d %d\nev%d=%d %d %d %d %d\n", e, gSeason.myRes[e], gSeason.myPts[e], e, gSeason.champ[e], gSeason.runner[e], gSeason.upset[e], gSeason.rankAfter[e], gSeason.injNews[e]);
    fprintf(f, "rep=%d\n", gSeason.rep);
    if (gSeason.inEvent) {   // 途中の大会（組み合わせ・結果）をそのまま 16 進で
        const unsigned char *b = (const unsigned char *)&sTourKeep;
        fprintf(f, "tour=%d ", (int)sizeof(Tournament));
        for (size_t i = 0; i < sizeof(Tournament); i++) fprintf(f, "%02x", b[i]);
        fprintf(f, "\n");
    }
    for (int e = 0; e < SEASON_EVENTS; e++) {
        for (int j = 0; j < gSeason.nM[e] && j < 8; j++) fprintf(f, "mu%d_%d=%d %d %d %d %d %d %d %d %d %d %d %d\n", e, j, gSeason.mMyRank[e][j], gSeason.mOppRank[e][j], gSeason.mPrevW[e][j], gSeason.mPrevL[e][j], gSeason.mPrevLast[e][j], gSeason.mFlow[e][j],
                                                                   gSeason.mBP[e][j][0], gSeason.mBP[e][j][1], gSeason.mBP[e][j][2], gSeason.mBP[e][j][3], gSeason.mMP[e][j][0], gSeason.mMP[e][j][1]);
        if (gSeason.giantW[e] >= 0) fprintf(f, "gk%d=%d %d %d %d %d %s\n", e, gSeason.giantW[e], gSeason.giantL[e], gSeason.giantWr[e], gSeason.giantLr[e], gSeason.giantR[e], gSeason.giantScore[e][0] ? gSeason.giantScore[e] : "-");
        if (gSeason.finalScore[e][0]) fprintf(f, "fs%d=%s\n", e, gSeason.finalScore[e]);
        if (gSeason.qrunP[e] >= 0) fprintf(f, "qr%d=%d %d\n", e, gSeason.qrunP[e], gSeason.qrunR[e]);
    }
    for (int e = 0; e < SEASON_EVENTS; e++) for (int j = 0; j < gSeason.nM[e] && j < 8; j++)
        fprintf(f, "mt%d_%d=%d %d %d %s\n", e, j, gSeason.mOpp[e][j], gSeason.mRound[e][j], gSeason.mWon[e][j], gSeason.mScore[e][j][0] ? gSeason.mScore[e][j] : "-");
    for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.rivalOpp[e] >= 0) fprintf(f, "rv%d=%d %d %d\n", e, gSeason.rivalOpp[e], gSeason.rivalWon[e], gSeason.rivalWhy[e]);
    for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.cSmash[e] | gSeason.cSwat[e] | gSeason.cBoo[e] | gSeason.cPen[e] | gSeason.cWalk[e] | gSeason.repAfter[e])
        fprintf(f, "cd%d=%d %d %d %d %d %d\n", e, gSeason.cSmash[e], gSeason.cSwat[e], gSeason.cBoo[e], gSeason.cPen[e], gSeason.cWalk[e], gSeason.repAfter[e]);
    fprintf(f, "record=%d %d %d %d %d %d %d %d %d %d\nform=%s\n", gSeason.wins, gSeason.losses, gSeason.surfW[0], gSeason.surfW[1], gSeason.surfW[2], gSeason.surfL[0], gSeason.surfL[1], gSeason.surfL[2], gSeason.injuries, gSeason.rankStart, gSeason.form[0] ? gSeason.form : "-");
    // キャリア：年・お金・チーム・スポンサー・目標・通算・年ごとの記録・引退と新人・記者会見
    fprintf(f, "car=%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
            gSeason.year, gSeason.money, gSeason.coach, gSeason.physio, gSeason.practice, gSeason.sponsor, gSeason.offer[0], gSeason.offer[1], gSeason.offer[2],
            gSeason.dealWeek, gSeason.dealEndWeek, gSeason.dealEndWhy, gSeason.dealEnded, gSeason.goalKind, gSeason.goalTarget, gSeason.awardsSeen, gSeason.nYears,
            gSeason.cTitles, gSeason.cSlams, gSeason.cWins, gSeason.cLosses, gSeason.cPrize, gSeason.bestRank, gSeason.yNo1, gSeason.surfTitles[0], gSeason.surfTitles[1], gSeason.surfTitles[2],
            gSeason.streak, gSeason.bestStreak, gSeason.nRookie);
    fprintf(f, "acc=%.3f %.3f %.3f\n", gSeason.acclim[0], gSeason.acclim[1], gSeason.acclim[2]);
    fprintf(f, "car2=%d %d %d %d %d %d %d %d %u %d %d\n", gSeason.youAge, gSeason.nation, gSeason.rival, gSeason.analyst, gSeason.plan, gSeason.protRank, gSeason.protLeft, gSeason.returnWeek, gSeason.careerId, gSeason.retired, gSeason.quickPlay);
    if (gSeason.yNo1Name[0]) fprintf(f, "no1=%s\n", gSeason.yNo1Name);
    for (int i = 0; i < gSeason.nfp && i < 32; i++) fprintf(f, "fp%d=%d %d %d %d\n", i, gSeason.fpair[i].a, gSeason.fpair[i].b, gSeason.fpair[i].meet, gSeason.fpair[i].aw);
    for (int e = 0; e < SEASON_EVENTS; e++) {
        fprintf(f, "wk%d=%d %d %d %d %d", e, gSeason.prize[e], gSeason.cost[e], gSeason.income[e], gSeason.prac[e], gSeason.teamNews[e]);
        for (int j = 0; j < 8; j++) fprintf(f, " %d", gSeason.press[e][j]);
        fprintf(f, " %d %d %d %d %d %d", gSeason.rivalRankAfter[e], gSeason.recNews[e], gSeason.recVal[e], gSeason.aiNick[e], gSeason.aiFirst[e], gSeason.finalPair[e]);
        fprintf(f, "\n");
    }
    for (int y = 0; y < gSeason.nYears && y < SEASON_YEARS; y++) fprintf(f, "yr%d=%d %d %d %d %d %d\n", y, gSeason.yRank[y], gSeason.yTitles[y], gSeason.ySlams[y], gSeason.yWins[y], gSeason.yLosses[y], gSeason.yPrize[y]);
    for (int i = 0; i < gSeason.nLeft && i < SEASON_LEAVERS; i++) fprintf(f, "lf%d=%d %d %s\n", i, gSeason.leftAge[i], gSeason.leftTitles[i], gSeason.leftName[i]);
    for (int i = 0; i < gSeason.nRookie && i < SEASON_LEAVERS; i++) fprintf(f, "rk%d=%d\n", i, gSeason.rookie[i]);
    { bool any = false; for (int i = 0; i < gSeason.n; i++) if (gSeason.provoked[i]) { if (!any) fprintf(f, "pv="); fprintf(f, "%d ", i); any = true; } if (any) fprintf(f, "\n"); }
    for (int i = 0; i < gSeason.n; i++) {
        const SeasonPlayer *p = &gSeason.pl[i];
        fprintf(f, "p%d=%d %d %d %.2f %.2f %.2f", i, p->persona, p->fn, p->ln, p->str[0], p->str[1], p->str[2]);
        for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, " %d", p->pts[e]);
        fprintf(f, " %d %d %d", p->injUntil, p->age, p->grow);
        for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, " %d", p->res[e]);
        fprintf(f, " %d %d %d %d %d\n", p->cT, p->cS, p->w1, p->style, p->nick);
    }
    fclose(f);
    StorePersist(fname);
}
bool SeasonLoad(void)
{
    char fname[64]; snprintf(fname, sizeof(fname), "%s", SEASON_FILE);
    StoreRestore(fname);
    FILE *f = fopen(SaveFile(fname), "r");
    if (!f) return false;
    memset(&gSeason, 0, sizeof(gSeason));
    CareerDefaults();
    bool hasCar = false;
    for (int e = 0; e < SEASON_EVENTS; e++) { gSeason.rivalOpp[e] = -1; gSeason.giantW[e] = gSeason.giantL[e] = gSeason.qrunP[e] = -1; }
    static char line[40000];   // 途中の大会の行（16 進）は長い
    int ver = 0;
    while (fgets(line, sizeof(line), f)) {
        int i, a, b; float x;
        if (sscanf(line, "v=%d", &a) == 1) ver = a;
        else if (sscanf(line, "seed=%u", &gSeason.seed) == 1) { }
        else if (sscanf(line, "rep=%d", &a) == 1) gSeason.rep = a;
        else if (!strncmp(line, "car=", 4)) {
            int v[30] = { 0 }, k = 0; char *s2 = line + 4, *end;
            while (k < 30) { long val = strtol(s2, &end, 10); if (end == s2) break; v[k++] = (int)val; s2 = end; }
            if (k >= 17) {
                hasCar = true;
                gSeason.year = v[0]; gSeason.money = v[1]; gSeason.coach = v[2] % 3; gSeason.physio = v[3] != 0; gSeason.practice = v[4] % PR_COUNT; gSeason.sponsor = v[5];
                gSeason.offer[0] = (signed char)v[6]; gSeason.offer[1] = (signed char)v[7]; gSeason.offer[2] = (signed char)v[8];
                gSeason.dealWeek = (signed char)v[9]; gSeason.dealEndWeek = (signed char)v[10]; gSeason.dealEndWhy = (signed char)v[11]; gSeason.dealEnded = (signed char)v[12];
                gSeason.goalKind = v[13]; gSeason.goalTarget = v[14]; gSeason.awardsSeen = v[15] != 0; gSeason.nYears = v[16] < 0 ? 0 : v[16] > SEASON_YEARS ? SEASON_YEARS : v[16];
            }
            if (k >= 30) {
                gSeason.cTitles = v[17]; gSeason.cSlams = v[18]; gSeason.cWins = v[19]; gSeason.cLosses = v[20]; gSeason.cPrize = v[21]; gSeason.bestRank = v[22]; gSeason.yNo1 = (short)v[23];
                for (int q = 0; q < 3; q++) gSeason.surfTitles[q] = v[24 + q];
                gSeason.streak = v[27]; gSeason.bestStreak = v[28]; gSeason.nRookie = v[29] < 0 ? 0 : v[29] > SEASON_LEAVERS ? SEASON_LEAVERS : v[29];
            }
        }
        else if (!strncmp(line, "car2=", 5)) {
            int v[11] = { 0 }; unsigned id = 0;
            if (sscanf(line + 5, "%d %d %d %d %d %d %d %d %u %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &id, &v[9], &v[10]) >= 9) {
                gSeason.quickPlay = v[10] != 0;
                gSeason.youAge = v[0]; gSeason.nation = v[1]; gSeason.rival = v[2]; gSeason.analyst = v[3] != 0; gSeason.plan = v[4] & 3;
                gSeason.protRank = v[5]; gSeason.protLeft = v[6]; gSeason.returnWeek = v[7]; gSeason.careerId = id; gSeason.retired = v[9] != 0;
            }
        }
        else if (!strncmp(line, "fp", 2) && sscanf(line, "fp%d=", &i) == 1 && i >= 0 && i < 32) {
            int a1, b1, m1, w1; if (sscanf(strchr(line, '=') + 1, "%d %d %d %d", &a1, &b1, &m1, &w1) == 4) { gSeason.fpair[i].a = (short)a1; gSeason.fpair[i].b = (short)b1; gSeason.fpair[i].meet = (unsigned char)m1; gSeason.fpair[i].aw = (unsigned char)w1; if (gSeason.nfp < i + 1) gSeason.nfp = i + 1; }
        }
        else if (!strncmp(line, "acc=", 4)) { float x0, x1, x2; if (sscanf(line + 4, "%f %f %f", &x0, &x1, &x2) == 3) { gSeason.acclim[0] = x0; gSeason.acclim[1] = x1; gSeason.acclim[2] = x2; } }
        else if (!strncmp(line, "no1=", 4)) { snprintf(gSeason.yNo1Name, sizeof(gSeason.yNo1Name), "%.39s", line + 4); char *nl = strchr(gSeason.yNo1Name, '\n'); if (nl) *nl = 0; }
        else if (!strncmp(line, "wk", 2) && sscanf(line, "wk%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) {
            int v[19] = { 0 }, k = 0; char *s2 = strchr(line, '=') + 1, *end;
            while (k < 19) { long val = strtol(s2, &end, 10); if (end == s2) break; v[k++] = (int)val; s2 = end; }
            if (k >= 5) { gSeason.prize[i] = v[0]; gSeason.cost[i] = v[1]; gSeason.income[i] = v[2]; gSeason.prac[i] = (signed char)v[3]; gSeason.teamNews[i] = (unsigned char)v[4]; }
            for (int j = 0; j < 8 && 5 + j < k; j++) gSeason.press[i][j] = (signed char)v[5 + j];
            if (k >= 15) { gSeason.rivalRankAfter[i] = (short)v[13]; gSeason.recNews[i] = (unsigned char)v[14]; }
            if (k >= 16) gSeason.recVal[i] = (short)v[15];
            if (k >= 19) { gSeason.aiNick[i] = (short)v[16]; gSeason.aiFirst[i] = (short)v[17]; gSeason.finalPair[i] = (short)v[18]; }
        }
        else if (!strncmp(line, "yr", 2) && sscanf(line, "yr%d=", &i) == 1 && i >= 0 && i < SEASON_YEARS) {
            int v[6]; if (sscanf(strchr(line, '=') + 1, "%d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) == 6) {
                gSeason.yRank[i] = (short)v[0]; gSeason.yTitles[i] = (short)v[1]; gSeason.ySlams[i] = (short)v[2]; gSeason.yWins[i] = (short)v[3]; gSeason.yLosses[i] = (short)v[4]; gSeason.yPrize[i] = v[5]; }
        }
        else if (!strncmp(line, "lf", 2) && sscanf(line, "lf%d=", &i) == 1 && i >= 0 && i < SEASON_LEAVERS) {
            int ag, tt; char nm[64] = { 0 };
            if (sscanf(strchr(line, '=') + 1, "%d %d %63[^\n]", &ag, &tt, nm) == 3) { gSeason.leftAge[i] = (unsigned char)ag; gSeason.leftTitles[i] = (short)tt; snprintf(gSeason.leftName[i], sizeof(gSeason.leftName[i]), "%s", nm); if (gSeason.nLeft < i + 1) gSeason.nLeft = i + 1; }
        }
        else if (!strncmp(line, "rk", 2) && sscanf(line, "rk%d=%d", &i, &a) == 2 && i >= 0 && i < SEASON_LEAVERS) gSeason.rookie[i] = (short)a;
        else if (!strncmp(line, "pv=", 3)) { char *s2 = line + 3, *end; for (;;) { long val = strtol(s2, &end, 10); if (end == s2) break; if (val >= 0 && val < SEASON_POOL) gSeason.provoked[val] = 1; s2 = end; } }
        else if (!strncmp(line, "tour=", 5)) {   // 途中の大会
            int sz = atoi(line + 5); char *h = strchr(line + 5, ' ');
            if (sz == (int)sizeof(Tournament) && h && (int)strlen(h + 1) >= 2 * sz) {
                unsigned char *b = (unsigned char *)&sTourKeep; h++;
                for (int i = 0; i < sz; i++) { unsigned v; sscanf(h + 2 * i, "%2x", &v); b[i] = (unsigned char)v; }
                gSeason.inEvent = true;
            }
        }
        else if (!strncmp(line, "mu", 2) && sscanf(line, "mu%d_%d=", &i, &a) == 2 && i >= 0 && i < SEASON_EVENTS && a >= 0 && a < 8) {
            int r1, r2, w1 = 0, l1 = 0, la = -1, fw = 0, b0 = 0, b1 = 0, b2 = 0, b3 = 0, m0 = 0, m1 = 0; int got = sscanf(strchr(line, '=') + 1, "%d %d %d %d %d %d %d %d %d %d %d %d", &r1, &r2, &w1, &l1, &la, &fw, &b0, &b1, &b2, &b3, &m0, &m1);
            if (got >= 12) { gSeason.mMP[i][a][0] = (unsigned char)m0; gSeason.mMP[i][a][1] = (unsigned char)m1; }
            if (got >= 6) gSeason.mFlow[i][a] = (unsigned char)fw;
            if (got >= 10) { gSeason.mBP[i][a][0] = (unsigned char)b0; gSeason.mBP[i][a][1] = (unsigned char)b1; gSeason.mBP[i][a][2] = (unsigned char)b2; gSeason.mBP[i][a][3] = (unsigned char)b3; }
            if (got >= 2) { gSeason.mMyRank[i][a] = (short)r1; gSeason.mOppRank[i][a] = (short)r2; }
            if (got >= 5) { gSeason.mPrevW[i][a] = (unsigned char)w1; gSeason.mPrevL[i][a] = (unsigned char)l1; gSeason.mPrevLast[i][a] = (signed char)la; } else gSeason.mPrevLast[i][a] = -2;   // 古いセーブ：前の成績はわからない
        }
        else if (!strncmp(line, "gk", 2) && sscanf(line, "gk%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) {
            int v[5]; char sc[32] = { 0 };
            if (sscanf(strchr(line, '=') + 1, "%d %d %d %d %d %31[^\n]", &v[0], &v[1], &v[2], &v[3], &v[4], sc) >= 5) {
                gSeason.giantW[i] = (short)v[0]; gSeason.giantL[i] = (short)v[1]; gSeason.giantWr[i] = (short)v[2]; gSeason.giantLr[i] = (short)v[3]; gSeason.giantR[i] = (signed char)v[4];
                snprintf(gSeason.giantScore[i], sizeof(gSeason.giantScore[i]), "%s", strcmp(sc, "-") ? sc : "");
            }
        }
        else if (!strncmp(line, "fs", 2) && sscanf(line, "fs%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) {
            char sc[32] = { 0 }; if (sscanf(strchr(line, '=') + 1, "%31[^\n]", sc) == 1) snprintf(gSeason.finalScore[i], sizeof(gSeason.finalScore[i]), "%s", sc);
        }
        else if (!strncmp(line, "qr", 2) && sscanf(line, "qr%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) {
            int pp, rr; if (sscanf(strchr(line, '=') + 1, "%d %d", &pp, &rr) == 2) { gSeason.qrunP[i] = (short)pp; gSeason.qrunR[i] = (signed char)rr; }
        }
        else if (!strncmp(line, "mt", 2) && sscanf(line, "mt%d_%d=", &i, &a) == 2 && i >= 0 && i < SEASON_EVENTS && a >= 0 && a < 8) {
            int o, r, wn; char sc[32] = { 0 };
            if (sscanf(strchr(line, '=') + 1, "%d %d %d %31[^\n]", &o, &r, &wn, sc) >= 3) {
                gSeason.mOpp[i][a] = (short)o; gSeason.mRound[i][a] = (signed char)r; gSeason.mWon[i][a] = wn != 0;
                snprintf(gSeason.mScore[i][a], sizeof(gSeason.mScore[i][a]), "%s", strcmp(sc, "-") ? sc : "");
                if (gSeason.nM[i] < a + 1) gSeason.nM[i] = (unsigned char)(a + 1);
            }
        }
        else if (!strncmp(line, "rv", 2) && sscanf(line, "rv%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) { int o, wn, wy; if (sscanf(strchr(line, '=') + 1, "%d %d %d", &o, &wn, &wy) == 3) { gSeason.rivalOpp[i] = (short)o; gSeason.rivalWon[i] = (signed char)wn; gSeason.rivalWhy[i] = (signed char)wy; } }
        else if (!strncmp(line, "cd", 2) && sscanf(line, "cd%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) {
            int v[6]; if (sscanf(strchr(line, '=') + 1, "%d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) == 6) {
                gSeason.cSmash[i] = (unsigned char)v[0]; gSeason.cSwat[i] = (unsigned char)v[1]; gSeason.cBoo[i] = (unsigned char)v[2]; gSeason.cPen[i] = (unsigned char)v[3]; gSeason.cWalk[i] = (unsigned char)v[4]; gSeason.repAfter[i] = (short)v[5]; } }
        else if (!strncmp(line, "cp=", 3)) {   // 自分の選手（このセーブのもの）
            int v[20], k = 0; char *s2 = line + 3, *end;
            while (k < 20) { long val = strtol(s2, &end, 10); if (end == s2) break; v[k++] = (int)val; s2 = end; }
            if (k >= 10 + CPL_COUNT + 2) {
                for (int j = 0; j < 6; j++) gCustom.lv[j] = v[j];
                gCustom.heightCm = v[6]; gCustom.type = v[7]; gCustom.lefty = v[8] != 0; gCustom.oneHanded = v[9] != 0;
                for (int j = 0; j < CPL_COUNT; j++) gCustom.look[j] = v[10 + j];
                gCustom.xp = v[10 + CPL_COUNT]; gCustom.bonus = v[11 + CPL_COUNT];
                CustomRebuild();
            }
        }
        else if (line[0] == 'h' && sscanf(line, "h%d=", &i) == 1 && i >= 0 && i < SEASON_POOL) {
            int w, l, e, r, won; char sc[32] = { 0 };
            if (sscanf(strchr(line, '=') + 1, "%d %d %d %d %d %31[^\n]", &w, &l, &e, &r, &won, sc) >= 5) {
                gSeason.h2h[i].w = (short)w; gSeason.h2h[i].l = (short)l; gSeason.h2h[i].lastEv = (signed char)e; gSeason.h2h[i].lastRound = (signed char)r; gSeason.h2h[i].lastWon = won != 0;
                snprintf(gSeason.h2h[i].lastScore, sizeof(gSeason.h2h[i].lastScore), "%s", strcmp(sc, "-") ? sc : "");
            }
        }
        else if (sscanf(line, "women=%d", &a) == 1) gSeason.women = a != 0;
        else if (sscanf(line, "ai=%d", &a) == 1) gSeason.aiLevel = a < 0 ? 0 : a > 2 ? 2 : a;
        else if (sscanf(line, "style=%d", &a) == 1) gSeason.style = a;
        else if (sscanf(line, "length=%d", &a) == 1) gSeason.lengthMode = a;
        else if (sscanf(line, "week=%d", &a) == 1) gSeason.week = a;
        else if (sscanf(line, "fatigue=%f", &x) == 1) gSeason.fatigue = x;
        else if (sscanf(line, "injury=%d", &a) == 1) gSeason.injuryLeft = a;
        else if (sscanf(line, "titles=%d", &a) == 1) gSeason.titles = a;
        else if (sscanf(line, "slams=%d", &a) == 1) gSeason.slams = a;
        else if (sscanf(line, "finished=%d", &a) == 1) gSeason.finished = a != 0;
        else if (sscanf(line, "you=%d", &a) == 1) gSeason.youPersona = a;
        else if (sscanf(line, "n=%d", &a) == 1) gSeason.n = a > SEASON_POOL ? SEASON_POOL : a;
        else if (!strncmp(line, "ev", 2) && sscanf(line, "ev%d=", &i) == 1 && i >= 0 && i < SEASON_EVENTS) {
            int c, r, u, k, j = -1; if (sscanf(strchr(line, '=') + 1, "%d %d %d %d %d", &c, &r, &u, &k, &j) >= 4) { gSeason.champ[i] = (short)c; gSeason.runner[i] = (short)r; gSeason.upset[i] = (short)u; gSeason.rankAfter[i] = (short)k; gSeason.injNews[i] = (short)j; }
        }
        else if (!strncmp(line, "record=", 7)) { int v[10]; if (sscanf(line + 7, "%d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9]) == 10) {
            gSeason.wins = v[0]; gSeason.losses = v[1]; for (int s2 = 0; s2 < 3; s2++) { gSeason.surfW[s2] = v[2 + s2]; gSeason.surfL[s2] = v[5 + s2]; } gSeason.injuries = v[8]; gSeason.rankStart = (short)v[9]; } }
        else if (!strncmp(line, "form=", 5)) { char fm[16] = { 0 }; if (sscanf(line + 5, "%10s", fm) == 1 && fm[0] != '-') { strncpy(gSeason.form, fm, 10); gSeason.form[10] = 0; } }
        else if (sscanf(line, "res%d=%d %d", &i, &a, &b) == 3) { if (i >= 0 && i < SEASON_EVENTS) { gSeason.myRes[i] = (signed char)a; gSeason.myPts[i] = (short)b; } }
        else if (line[0] == 'p' && sscanf(line, "p%d=", &i) == 1 && i >= 0 && i < SEASON_POOL) {
            SeasonPlayer *p = &gSeason.pl[i];
            char *s = strchr(line, '=') + 1;
            int fn, ln; float s0, s1, s2; int used = 0;
            if (sscanf(s, "%d %d %d %f %f %f%n", &a, &fn, &ln, &s0, &s1, &s2, &used) >= 6) {
                p->persona = a; p->fn = (unsigned char)fn; p->ln = (unsigned char)ln; p->str[0] = s0; p->str[1] = s1; p->str[2] = s2;
                s += used;
                for (int e = 0; e < SEASON_EVENTS; e++) { int v, u = 0; if (sscanf(s, "%d%n", &v, &u) != 1) break; p->pts[e] = (short)v; s += u; }
                { int v, ag = 0, gr = 0, u = 0; p->injUntil = sscanf(s, "%d%n", &v, &u) == 1 ? (signed char)v : -1; s += u;
                  memset(p->res, -1, sizeof(p->res));
                  if (sscanf(s, "%d %d%n", &ag, &gr, &u) == 2) { p->age = (unsigned char)ag; p->grow = (signed char)gr; s += u;
                      for (int e = 0; e < SEASON_EVENTS; e++) { int rv; if (sscanf(s, "%d%n", &rv, &u) != 1) break; p->res[e] = (signed char)rv; s += u; }
                      int c1, c2, c3, c4 = 0, c5 = 0; int gotc = sscanf(s, "%d %d %d %d %d", &c1, &c2, &c3, &c4, &c5);
                      if (gotc >= 3) { p->cT = (short)c1; p->cS = (short)c2; p->w1 = (short)c3; }
                      if (gotc >= 5) { p->style = (unsigned char)c4; p->nick = (unsigned char)c5; } } }
            }
        }
    }
    fclose(f);
    if (ver < 2) { memset(&gSeason, 0, sizeof(gSeason)); CustomLoad(); return false; }   // 前の形のセーブ（48 人）は続けられない
    gSeason.active = gSeason.n > 0;
    gSeason.injLive = true;
    ReelLoad(ReelFile());   // この年の名場面
    if (gSeason.active) {   // 前の版のセーブ：年齢・申し出・目標を作る
        InitAges();
        if (!hasCar) { GenOffers(); PickGoal(); gSeason.bestRank = SeasonRank(SeasonYou()); }
        if (gSeason.youAge <= 0) { gSeason.youAge = 20 + gSeason.year; gSeason.careerId = gSeason.seed; PickRival(); }   // 前の版のセーブ：年齢・同期のライバルを作る
        if (gSeason.careerId == 0) gSeason.careerId = gSeason.seed ? gSeason.seed : 1u;
        for (int q = 0; q < gSeason.n; q++) if (gSeason.pl[q].style == PS_NONE && gSeason.pl[q].persona >= 0) AssignStyle(q);   // 前の版のセーブ：プレースタイル
    }
    if (gSeason.active) gSeasonOwnsCustom = true;
    return gSeason.active;
}
// セーブの一覧：0 = 空き、1 = あり（info に「9 週目・17 位・2,045 ポイント」など）
int SeasonSlotInfo(int slot, char *info, int n)
{
    const char *fname = SlotFile(slot);
    char fn[64]; snprintf(fn, sizeof(fn), "%s", fname);
    StoreRestore(fn);
    FILE *f = fopen(SaveFile(fn), "r");
    info[0] = 0;
    if (!f) return 0;
    char line[256]; int ver = 0, wk = 0, rk = 0, pts = 0, ti = 0, fin = 0, women = 0, got = 0, yr = 0;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "v=%d", &ver) == 1) continue;
        if (sscanf(line, "summary=%d %d %d %d %d %d", &wk, &rk, &pts, &ti, &fin, &yr) >= 5) got = 1;
        if (sscanf(line, "women=%d", &women) == 1) break;
    }
    fclose(f);
    if (ver < 2 || !got) { snprintf(info, n, "%s", TR("old save (cannot continue)", "古いセーブ（続けられない）")); return 0; }
    if (fin) snprintf(info, n, TR("%s - %d season complete, #%d", "%s・%d 年のシーズン終了・%d 位"), women ? TR("Women", "女子") : TR("Men", "男子"), 2027 + yr, rk);
    else snprintf(info, n, TR("%s - %d, week %d, #%d, %d pts, titles %d", "%s・%d 年 %d 週目・%d 位・%d ポイント・優勝 %d"), women ? TR("Women", "女子") : TR("Men", "男子"), 2027 + yr, wk + 1, rk, pts, ti);
    return 1;
}
bool SeasonSaveExists(void) { char tmp[96]; return SeasonSlotInfo(sSlot, tmp, sizeof(tmp)) == 1; }
void SeasonDelete(void) { char fn[64]; snprintf(fn, sizeof(fn), "%s", SEASON_FILE); remove(SaveFile(fn)); StorePersist(fn); remove(ReelFile()); ReelReset(); gSeason.active = false; }
// シーズンを離れる：自分の選手をふだんのもの（sweetspot_player.txt）に戻す
void SeasonLeave(void) { if (gSeasonOwnsCustom) { SeasonSave(); gSeasonOwnsCustom = false; CustomLoad(); } }

// ---- キャリアの画面（予定表・ニュース・戦績・体調・ランキング） ----
static const char *SurfName(int s) { return s == SURF_CLAY ? TR("CLAY", "クレー") : s == SURF_GRASS ? TR("GRASS", "芝") : TR("HARD", "ハード"); }
static const char *ResText(int ev)
{
    int r = gSeason.myRes[ev];
    if (r == SR_NONE || r == SR_PLAYING) return "";
    if (r == SR_SKIPPED) return TR("rested", "休み");
    if (r == SR_INJURED) return TR("injured", "けがで休み");
    if (r == SR_QUAL) return TR("lost in qualifying", "予選で負け");
    if (r == SR_RETIRED) return TR("retired injured", "けがで棄権");
    if (r == SR_RR) return TR("out in the round robin", "ラウンドロビンで敗退");
    if (r == SR_WON) return TR("CHAMPION", "優勝");
    if (r >= SR_ROUND0) {
        Tournament tmp = { 0 }; tmp.event = ev; tmp.size = EV[ev].size; tmp.rounds = EV[ev].tier == 3 ? 2 : tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3;
        return TextFormat(TR("lost in %s", "%sで負け"), TourRoundNameT(&tmp, r - SR_ROUND0));
    }
    return "";
}
// 1 週分のニュース（新しい週から）。lines に書いて、数を返す
// ======================= シーズンのハブ（release/mock/Main.dc.html の再現） =======================
//   座標・大きさ・色は HTML の値のまま（1600×900）。UiBegin が画面に合わせて縮める
#define SEASON_YEAR (2027 + gSeason.year)
#define C_BG      UiHex(0x0A111C)
#define C_TEXT    UiHex(0xE8EDF5)
#define C_MUTED   UiHex(0x8A97AB)
#define C_DIM     UiHex(0x6B788C)
#define C_LIME    UiHex(0xC9F04A)
#define C_CARD    UiHex(0x111B2A)
#define C_CARDB   UiHex(0x1E2B3F)
#define C_LINE    UiHex(0x2A3A52)
#define C_GOLD    UiHex(0xE8C24A)
#define C_BLUE    UiHex(0x2F6FE0)
#define C_CLAY    UiHex(0xD9733B)
#define C_GRASS   UiHex(0x3FA35B)
#define C_WARN    UiHex(0xF0907A)
enum { A_PLAY = 1, A_REST, A_RANKBTN, A_ALLSET, A_SET0, A_SET1, A_SET2, A_UP0 = 10, A_HIST0 = 20, A_NAV0 = 30, A_SUB0 = 40 };

static const char *Money(int v);
static const char *GoalNowText(int kind);
static Color SurfC(int s) { return s == SURF_CLAY ? C_CLAY : s == SURF_GRASS ? C_GRASS : C_BLUE; }
static const char *TierShort(int t) { return t == 0 ? TR("Grand Slam", "グランドスラム") : t == 1 ? "1000" : t == 2 ? "500" : TR("Finals", "ファイナル"); }
static const char *TierLong(int t) { return t == 0 ? TR("Grand Slam", "グランドスラム") : t == 1 ? TR("Masters 1000", "マスターズ 1000") : t == 2 ? "500" : TR("Finals", "ファイナル"); }
// 大会の名前を短く（カードに収まるように）
static const char *ShortName(const char *n)
{
    static char b[8][64]; static int k = 0; char *o = b[k++ & 7];
    snprintf(o, 64, "%s", n);
    const char *from[2] = { "INTERNATIONAL", "CHAMPIONSHIPS" }, *to[2] = { "INTL", "CHAMPS" };
    for (int i = 0; i < 2; i++) { char *p = strstr(o, from[i]); if (p) { char tail[64]; snprintf(tail, sizeof(tail), "%s", p + strlen(from[i])); snprintf(p, 64 - (p - o), "%s%s", to[i], tail); } }
    return o;
}
// 場所と月（「タンパベイ（アメリカ）  -  3 月」→「タンパベイ（アメリカ）」と「3月」）
static void PlaceMonth(int ev, char *place, int np, char *month, int nm)
{
    const char *s = SeasonEventPlace(ev), *d = strstr(s, "  -  ");
    if (!d) { snprintf(place, np, "%s", s); month[0] = 0; return; }
    snprintf(place, np, "%.*s", (int)(d - s), s);
    const char *m = d + 5; int k = 0;
    for (; *m && k < nm - 1; m++) if (!(gLang == LANG_JA && *m == ' ')) month[k++] = *m;   // 日本語は「3 月」→「3月」
    month[k] = 0;
    char *dot = strstr(month, "・"); if (dot) *dot = 0;   // 「11月・室内」→ 月だけ
}
// 順位の後ろの字：英語は 1st 2nd 3rd 4th（11〜13 は th）、日本語は「位」
static const char *OrdSuffix(int n)
{
    if (gLang == LANG_JA) return "位";
    int t = n % 100, o = n % 10;
    return (t >= 11 && t <= 13) ? "th" : o == 1 ? "st" : o == 2 ? "nd" : o == 3 ? "rd" : "th";
}
static const char *Thousands(int v)
{
    static char b[4][24]; static int k = 0; char *o = b[k++ & 3];
    if (v >= 1000) snprintf(o, 24, "%d,%03d", v / 1000, v % 1000); else snprintf(o, 24, "%d", v);
    return o;
}
static const char *LenName(int ev)
{
    return gSeason.lengthMode == 1 ? TR("1 set", "1セット") : gSeason.lengthMode == 2 ? TR("Tiebreak", "タイブレーク")
         : SeasonSetsToWin(ev) == 3 ? TR("Best of 5", "5セットマッチ") : TR("Best of 3", "3セットマッチ");
}
static const char *RoundShort(int ev)   // 今季の歩み：結果を短く
{
    int r = gSeason.myRes[ev];
    if (r == SR_WON) return TR("Champion", "優勝");
    if (r == SR_QUAL) return TR("Qualifying", "予選");
    if (r == SR_RETIRED) return TR("Retired", "棄権");
    if (r == SR_RR) return TR("Round robin", "ラウンドロビン");
    if (r >= SR_ROUND0) {
        Tournament tmp = { 0 }; tmp.event = ev; tmp.size = EV[ev].size; tmp.rounds = EV[ev].tier == 3 ? 2 : tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3;
        static char b[32]; const char *t = TourRoundNameT(&tmp, r - SR_ROUND0); int k = 0;
        for (; *t && k < 31; t++) if (!(gLang == LANG_JA && *t == ' ')) b[k++] = *t;   // 「1 回戦」→「1回戦」
        b[k] = 0; return b;
    }
    return "";
}

// 背景のコートの線（SVG：白・線の太さ 2・不透明度 0.06）
static void HubBackdrop(void)
{
    Color c = Fade(WHITE, 0.06f);
    float t = 2.0f * gUi.s;
    #define L(x0, y0, x1, y1, th) DrawLineEx((Vector2){ gUi.ox + (x0) * gUi.s, gUi.oy + (y0) * gUi.s }, (Vector2){ gUi.ox + (x1) * gUi.s, gUi.oy + (y1) * gUi.s }, (th), c)
    const float P1[4][2] = { { 380, 900 }, { 620, 420 }, { 980, 420 }, { 1220, 900 } }, P2[4][2] = { { 450, 900 }, { 650, 470 }, { 950, 470 }, { 1150, 900 } };
    for (int i = 0; i < 4; i++) { L(P1[i][0], P1[i][1], P1[(i + 1) % 4][0], P1[(i + 1) % 4][1], t); L(P2[i][0], P2[i][1], P2[(i + 1) % 4][0], P2[(i + 1) % 4][1], t); }
    L(800, 470, 800, 900, t); L(545, 700, 1055, 700, t); L(600, 560, 1000, 560, 2.0f * t);
    #undef L
}

// ヘッダー（ロゴ・ナビ・疲れ・ランキング）。クリックされたナビの番号を返す（なければ -1）
static int HubHeader(int tab, int myRank)
{
    int hit = -1;
    UiRect(0, 87, 1600, 1, UiHex(0x1C2738));
    UiText(UF_BC700, "SWEET SPOT", 56, 25.5f, 30, WHITE, 2);
    float lw = UiTextW(UF_BC700, "SWEET SPOT", 30, 2);
    const char *sy = TextFormat("SEASON %d", SEASON_YEAR);
    UiText(UF_BC500, sy, 56 + lw + 14, 35.5f, 20, C_MUTED, 1);
    UiText(UF_BC500, SHOW_VERSION ? TextFormat("v%s  %s", GAME_VERSION, BUILD_ID) : VersionLabel(), 56, 62, 12, C_DIM, 0);   // どの版で遊んでいるか（公開する版は短く）
    float x = 56 + lw + 14 + UiTextW(UF_BC500, sy, 20, 1) + 40;
    const char *NAV[5] = { TR("Home", "ホーム"), TR("Calendar", "カレンダー"), TR("Ranking", "ランキング"), TR("Player", "選手"), TR("Team", "チーム") };
    for (int i = 0; i < 5; i++) {
        bool on = i == tab;
        UiFontId f = on ? UF_JP700 : UF_JP400;
        float w = UiTextW(f, NAV[i], 16, 0) + 36;
        bool over = UiOver(x, 0, w, 87);
        float e = UiAnim(A_NAV0 + i, over && !on);
        Color tc = on ? WHITE : UiLift(C_MUTED, 0.45f * e);
        UiText(f, NAV[i], x + 18, on ? 30.0f : 31.5f, 16, tc, 0);
        if (on) UiRect(x, 84, w, 3, C_LIME);
        else if (e > 0.01f) UiRect(x + 18, 84, (w - 36) * e, 3, Fade(C_LIME, 0.35f * e));
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) hit = i;
        x += w + 6;
    }
    // 疲れ（右寄せ）とランキングの丸
    float f = gSeason.fatigue;
    Color fc = gSeason.injuryLeft > 0 ? C_WARN : f < 40.0f ? C_LIME : f < 65.0f ? C_GOLD : C_WARN;
    // 疲れは数字も出す（右の丸はランキング。丸の数字を疲れと見間違えないように）
    UiTextR(UF_BC600, gSeason.injuryLeft > 0 ? TextFormat(TR("%d wk", "あと %d 週"), gSeason.injuryLeft) : TextFormat("%d", (int)(f + 0.5f)), 1476, 25, 17, fc, 0);
    UiTextR(UF_JP400, gSeason.injuryLeft > 0 ? TR("Injured", "けが") : TR("Fatigue", "疲れ"), 1476 - UiTextW(UF_BC600, gSeason.injuryLeft > 0 ? TextFormat(TR("%d wk", "あと %d 週"), gSeason.injuryLeft) : TextFormat("%d", (int)(f + 0.5f)), 17, 0) - 8, 28, 13, C_MUTED, 0);
    UiRound(1316, 53, 160, 6, 3, UiHex(0x1C2738));
    float fw = fmaxf(160.0f * Clamp01(f / 100.0f), 6.0f);
    UiRound(1316, 53, fw, 6, 3, fc);
    {   // 所持金（どのタブでも見えるように、疲れの左に）
        const char *mt = Money(gSeason.money);
        float mw = UiTextW(UF_BC600, mt, 20, 0);
        UiTextR(UF_BC600, mt, 1290, 33, 20, gSeason.money >= 0 ? C_LIME : C_WARN, 0);
        UiTextR(UF_JP400, TR("Money", "所持金"), 1290 - mw - 8, 37, 13, C_MUTED, 0);
    }
    UiCard(1492, 17.5f, 52, 52, 26, UiHex(0x16233A), 2, C_LIME);
    const char *rk = TextFormat("%d", myRank);
    UiTextC(UF_BC700, rk, 1518, 24.5f, 19, C_TEXT, 0);
    UiTextC(UF_JP500, TR("RANK", "位"), 1518, 47.0f, 10, C_MUTED, 0);   // 丸はランキング
    return hit;
}

// フッターのキーの案内。items は「キー」「説明」の組
static void HubFooter(const char **keys, const char **labels, int n, const char *rightKey, const char *rightLabel)
{
    float x = 56;
    for (int i = 0; i < n; i++) {
        float w = UiKeyChip(keys[i], x, 862.6f, 13, C_MUTED, C_LINE, C_BG, 1, 6, 1);
        UiText(UF_JP400, labels[i], x + w + 6, 862.5f, 13, C_MUTED, 0);
        x += w + 6 + UiTextW(UF_JP400, labels[i], 13, 0) + 28;
    }
    if (!rightKey[0]) return;
    float lw = UiTextW(UF_JP400, rightLabel, 13, 0), kw = UiTextW(UF_BC500, rightKey, 13, 0) + 14;
    float rx = 1544 - lw - 6 - kw;
    UiKeyChip(rightKey, rx, 862.6f, 13, C_MUTED, C_LINE, C_BG, 1, 6, 1);
    UiText(UF_JP400, rightLabel, rx + kw + 6, 862.5f, 13, C_MUTED, 0);
}

// 枠線だけのボタン（ランキングを見る・すべての設定）。押されたら true
static bool LineButton(int id, float x, float y, float w, float h, float rad, const char *label, float px, const char *key, bool hot)
{
    bool over = UiOver(x, y, w, h);
    float e = UiAnim(id, over || hot);
    float k = 1.0f + 0.03f * e;
    UiPushScale(x + w / 2, y + h / 2, k);
    UiCard(x, y, w, h, rad, UiLift(C_CARD, 0.05f * e), 1, UiLift(C_LINE, 0.25f * e));
    UiText(UF_JP400, label, x + 1 + 18, y + (h - UiTextH(UF_JP400, px)) / 2, px, UiLift(C_TEXT, 0.4f * e), 0);
    float cw = UiTextW(UF_BC500, key, 14, 0) + 16;
    UiKeyChip(key, x + w - 1 - 18 - cw, y + (h - 20.8f) / 2, 14, UiLift(C_MUTED, 0.3f * e), C_LINE, UiLift(C_CARD, 0.05f * e), 1, 7, 1);
    UiPopScale();
    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// 左：世界ランキング
static int HubLeft(int me, int myRank, int ev)
{
    int act = 0;
    UiCard(56, 120, 340, 593, 16, C_CARD, 1, C_CARDB);
    UiText(UF_JP500, TR("World ranking", "世界ランキング"), 85, 149, 14, C_MUTED, 0);
    UiTextR(UF_JP400, TextFormat(TR("age %d  ・  %s", "%d 歳 ・ %s"), gSeason.youAge, SeasonNationName(gSeason.nation)), 367, 150, 13, gSeason.youAge > 30 ? C_GOLD : C_MUTED, 0);
    const char *rk = TextFormat("%d", myRank);
    UiTextLH(UF_BC700, rk, 85, 173, 136, 136, WHITE, 0);
    UiText(UF_BC500, OrdSuffix(myRank), 85 + UiTextW(UF_BC700, rk, 136, 0) + 8, 263, 32, C_MUTED, 0);
    UiText(UF_BC600, TextFormat("%s PTS", Thousands(SeasonTotal(me))), 85, 313, 28, C_LIME, 0);
    UiRect(85, 374.6f, 282, 1, C_CARDB);
    UiText(UF_JP400, TR("Titles this season", "今季の優勝"), 85, 404, 13, C_MUTED, 0);
    UiText(UF_BC700, TextFormat("%d", gSeason.titles), 85, 423, 40, C_TEXT, 0);
    UiText(UF_JP400, TR("Points to defend", "守るポイント"), 234, 404, 13, C_MUTED, 0);
    UiText(UF_BC700, TextFormat("%d", ev < SEASON_EVENTS ? gSeason.pl[me].pts[ev] : 0), 234, 423, 40, C_TEXT, 0);
    UiRect(85, 486, 282, 1, C_CARDB);
    if (ev < SEASON_EVENTS && !gSeason.finished) {   // この大会の結果で何位になりそうか（守るポイントが消える分も入れて）
        int lose = SeasonProjRankPts(ev, EV[ev].tier == 3 ? 0 : PointsFor(ev, 0)), win = SeasonProjRank(ev, 9);
        if (EV[ev].tier == 3) win = SeasonProjRankPts(ev, 1500);
        UiText(UF_JP400, TR("If out first round", "初戦で負けたら"), 85, 500, 13, C_MUTED, 0);
        UiText(UF_BC700, TextFormat(TR("~#%d", "%d位前後"), lose), 85, 518, 28, lose > myRank ? C_WARN : C_TEXT, 0);
        UiText(UF_JP400, TR("If champion", "優勝したら"), 234, 500, 13, C_MUTED, 0);
        UiText(UF_BC700, TextFormat(TR("~#%d", "%d位前後"), win), 234, 518, 28, C_LIME, 0);
    }
    UiText(UF_JP400, TR("Bank balance", "所持金"), 85, 566, 13, C_MUTED, 0);
    UiText(UF_BC600, Money(gSeason.money), 85, 584, 24, gSeason.money >= 0 ? C_TEXT : C_WARN, 0);
    if (gSeason.sponsor >= 0) UiTextR(UF_BC500, SP[gSeason.sponsor].name, 367, 589, UiFitPx(UF_BC500, SP[gSeason.sponsor].name, 15, 150, 10, 0), C_MUTED, 0);
    if (LineButton(A_RANKBTN, 85, 632, 282, 52, 10, TR("View ranking", "ランキングを見る"), 15, "R", false)) act = 1;
    return act;
}

// 真ん中：次の大会。戻り値 1 = 出る、2 = 休む／進む、4 = シーズンを終える
static bool sKeyFocus = false;   // ↑↓ で選んだ後だけ、選んでいるボタンを明るく（マウスだけのときは出さない）
static int HubCenter(int ev, int me, int myRank, int *sel)
{
    int act = 0;
    UiCard(420, 120, 720, 593, 16, UiHex(0x121E30), 2, C_LIME);
    UiRoundTopBand(422, 122, 716, 589, 14, 10, gSeason.finished ? C_LIME : EV[ev].tier == 0 ? C_GOLD : SurfC(EV[ev].surface));
    float x = 462, w = 636;
    // 見出しの行：次の大会・格・月と出場の形
    bool fin = gSeason.finished;
    const char *tag = fin ? TR("Season complete", "シーズン終了") : TR("Next event", "次の大会");
    UiText(UF_JP700, tag, x, 166, 14, C_LIME, 1);
    char place[96] = "", month[32] = "";
    int es = fin ? 0 : SeasonEntryStatus(ev);
    if (!fin) {
        int t = EV[ev].tier;
        const char *bt = t == 0 ? "GRAND SLAM" : t == 1 ? "MASTERS 1000" : t == 2 ? "500" : "FINALS";
        Color bb = t == 0 ? UiHex(0x3A3216) : t == 3 ? UiHex(0x2A1F45) : t == 2 ? UiHex(0x1C2A3A) : UiHex(0x1F3156);
        Color bc = t == 0 ? C_GOLD : t == 3 ? UiHex(0xC4A8FF) : t == 2 ? UiHex(0xA9B5C7) : UiHex(0x9CC0FF);
        float bx = x + UiTextW(UF_JP700, tag, 14, 1) + 12;
        float bw = UiTextW(UF_BC600, bt, 15, 1) + 20;
        UiRound(bx, 164, bw, 24, 4, bb);
        UiText(UF_BC600, bt, bx + 10, 167, 15, bc, 1);
        PlaceMonth(ev, place, sizeof(place), month, sizeof(month));
        const char *ent = es == 0 ? TR("main draw", "本戦から出場") : es == 1 ? TR("from qualifying", "予選から出場")
                        : es == 2 ? TR("top 8 only", "上位 8 人だけ") : TR("injured - must rest", "けがで休み");
        UiTextR(UF_JP400, month[0] ? TextFormat("%s ・ %s", month, ent) : ent, x + w, 166, 14, es <= 1 ? C_MUTED : C_WARN, 0);
    }
    // 大会の名前（2 行。最後の語を 2 行目に）
    char l1[64] = "", l2[64] = "";
    if (fin) { snprintf(l1, sizeof(l1), "%s", TR("FINAL RANK", "最終ランキング")); snprintf(l2, sizeof(l2), "#%d", myRank); }
    else {
        const char *nm = EV[ev].name, *sp = strrchr(nm, ' ');
        if (sp) { snprintf(l1, sizeof(l1), "%.*s", (int)(sp - nm), nm); snprintf(l2, sizeof(l2), "%s", sp + 1); } else snprintf(l1, sizeof(l1), "%s", nm);
    }
    float hp = fminf(UiFitPx(UF_BC700, l1, 76, w, 40, 1), UiFitPx(UF_BC700, l2, 76, w, 40, 1));
    float lh = hp * 0.95f;
    UiTextLH(UF_BC700, l1, x, 206, hp, lh, WHITE, 1);
    if (l2[0]) UiTextLH(UF_BC700, l2, x, 206 + lh, hp, lh, fin ? C_LIME : WHITE, 1);
    float y = 206 + lh * (l2[0] ? 2 : 1) + 12;
    if (!fin) UiText(UF_JP400, TextFormat("%s ・ %s", place, EV[ev].court), x, y, 16, UiHex(0xA9B5C7), 0);
    else UiText(UF_JP400, TextFormat(TR("%s pts ・ %d-%d", "%s ポイント ・ %d 勝 %d 敗"), Thousands(SeasonTotal(me)), gSeason.wins, gSeason.losses), x, y, 16, UiHex(0xA9B5C7), 0);
    y += UiTextH(UF_JP400, 16) + 32;
    // 4 つの枠
    float tw = (w - 36) / 4.0f;
    for (int i = 0; i < 4; i++) {
        float tx = x + i * (tw + 12);
        UiRound(tx, y, tw, 75, 10, UiHex(0x0E1726));
        const char *lab = "", *val = ""; Color vc = C_TEXT; bool dot = false;
        if (!fin) {
            if (i == 0) { lab = TR("Court", "コート"); val = SurfName(EV[ev].surface); dot = true; }
            if (i == 1) { lab = TR("Draw", "ドロー"); val = TextFormat(TR("%d players", "%d人"), EV[ev].size); }
            if (i == 2) { lab = TR("Matches", "試合"); val = LenName(ev); }
            if (i == 3) { lab = TR("Winner", "優勝"); val = TextFormat("+%d", PointsFor(ev, 9)); vc = C_LIME; }
        } else {
            if (i == 0) { lab = TR("Titles", "優勝"); val = TextFormat("%d", gSeason.titles); }
            if (i == 1) { lab = TR("Grand Slams", "グランドスラム"); val = TextFormat("%d", gSeason.slams); vc = C_GOLD; }
            if (i == 2) { lab = TR("Won-Lost", "勝敗"); val = TextFormat("%d-%d", gSeason.wins, gSeason.losses); }
            if (i == 3) { lab = TR("Points", "ポイント"); val = Thousands(SeasonTotal(me)); vc = C_LIME; }
        }
        UiText(UF_JP400, lab, tx + 16, y + 14, 12, C_MUTED, 0);
        float vx = tx + 16;
        if (dot) { UiRound(vx, y + 35.4f + 8, 10, 10, 5, SurfC(EV[ev].surface)); vx += 18; }
        UiText(UF_JP700, val, vx, y + 35.4f, UiFitPx(UF_JP700, val, 18, tw - 32 - (dot ? 18 : 0), 12, 0), vc, 0);
    }
    if (!fin) {   // 今年の目標
        const char *gt = TextFormat(TR("Goal for %d: %s  (%s)", "%d 年の目標：%s（%s）"), SEASON_YEAR, SeasonGoalText(gSeason.goalKind, gSeason.goalTarget), GoalNowText(gSeason.goalKind));
        UiText(UF_JP400, gt, x, 540, UiFitPx(UF_JP400, gt, 14, w, 10, 0), GoalMet(gSeason.goalKind, gSeason.goalTarget) ? C_LIME : C_MUTED, 0);
    }
    // 疲れの注意
    if (!fin && es <= 1 && gSeason.fatigue >= 65.0f) UiText(UF_JP400, TR("You are worn out - injury risk is high", "かなり疲れている - けがの危険が高い"), x, 572, 14, C_GOLD, 0);
    // ボタン
    bool canEnter = !fin && es <= 1 && !gSeason.inEvent;
    if (!canEnter) *sel = 0;
    float by = 611, bh = 64;
    float pw = canEnter ? w - 180 - 14 : w;
    const char *pl = fin ? TR("Season review", "シーズンの表彰へ") : gSeason.inEvent ? TR("Back to the event", "大会の続きへ") : canEnter ? TR("Enter", "出場する") : TR("Next week", "次の週へ");
    {   // 出場する（緑）
        bool over = UiOver(x, by, pw, bh);
        float e = UiAnim(A_PLAY, over || (sKeyFocus && *sel == 0));
        UiPushScale(x + pw / 2, by + bh / 2, 1.0f + 0.03f * e);
        UiRound(x, by, pw, bh, 12, UiLift(C_LIME, 0.22f * e));
        float tw2 = UiTextW(UF_JP700, pl, 20, 0), cw = UiTextW(UF_BC500, "ENTER", 14, 0) + 17;
        float gx = x + (pw - tw2 - 14 - cw) / 2;
        UiText(UF_JP700, pl, gx, by + (bh - UiTextH(UF_JP700, 20)) / 2, 20, C_BG, 0);
        UiKeyChip("ENTER", gx + tw2 + 14, by + (bh - 21.8f) / 2, 14, C_BG, C_BG, UiLift(C_LIME, 0.22f * e), 1.5f, 7, 1);
        UiPopScale();
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) act = fin ? 4 : (canEnter || gSeason.inEvent) ? 1 : 2;
        if (over && Vector2Length(GetMouseDelta()) > 0.0f) *sel = 0;
    }
    if (canEnter) {   // 休む
        float rx = x + pw + 14, rw = 180;
        bool over = UiOver(rx, by, rw, bh);
        float e = UiAnim(A_REST, over || (sKeyFocus && *sel == 1));
        UiPushScale(rx + rw / 2, by + bh / 2, 1.0f + 0.03f * e);
        UiCard(rx, by, rw, bh, 12, UiLift(UiHex(0x121E30), 0.06f * e), 1, UiLift(C_LINE, 0.3f * e));
        const char *rl = SeasonPracticeName(gSeason.practice);
        float tw2 = UiTextW(UF_JP400, rl, 18, 0), cw = UiTextW(UF_BC500, "S", 14, 0) + 16;
        float gx = rx + (rw - tw2 - 12 - cw) / 2;
        UiText(UF_JP400, rl, gx, by + (bh - UiTextH(UF_JP400, 18)) / 2, 18, UiLift(C_TEXT, 0.4f * e), 0);
        UiKeyChip("S", gx + tw2 + 12, by + (bh - 20.8f) / 2, 14, C_MUTED, C_LINE, UiLift(UiHex(0x121E30), 0.06f * e), 1, 7, 1);
        UiPopScale();
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) act = 2;
        if (over && Vector2Length(GetMouseDelta()) > 0.0f) *sel = 1;
    }
    return act;
}

// 右上：今季の歩み（最近の大会から 3 つ、古い順）
static void HubHistory(int ev)
{
    UiCard(1164, 120, 380, 271, 16, C_CARD, 1, C_CARDB);
    UiText(UF_JP500, TR("Season so far", "今季の歩み"), 1193, 149, 14, C_MUTED, 0);
    int last = gSeason.finished ? SEASON_EVENTS : ev;
    int first = last - 3; if (first < 0) first = 0;
    if (last == 0) { UiText(UF_JP400, TR("No events yet - your results will show here.", "まだ大会はありません。結果はここに出ます"), 1193, 197, 13, C_DIM, 0); return; }
    float y = 183.3f;
    for (int e = first; e < last; e++) {
        int k = e - first;
        bool lastRow = e == last - 1;
        bool over = UiOver(1193, y, 322, 67.5f);
        float a = UiAnim(A_HIST0 + k, over);
        if (a > 0.01f) UiRound(1185, y + 4, 338, 59.5f, 8, Fade(UiHex(0x16233A), 0.8f * a));
        bool slam = EV[e].tier == 0, won = gSeason.myRes[e] == SR_WON;
        UiRound(1193, y + 14 + 1.25f, 4, 36, 2, slam ? C_GOLD : SurfC(EV[e].surface));
        const char *nm = ShortName(EV[e].name);
        float np = UiFitPx(slam ? UF_JP700 : UF_JP500, nm, 15, 240, 11, 0);
        UiText(slam ? UF_JP700 : UF_JP500, nm, 1211, y + 14, np, slam ? C_GOLD : C_TEXT, 0);
        UiText(UF_JP400, TierLong(EV[e].tier), 1211, y + 14 + 21.5f, 12, C_MUTED, 0);
        int r = gSeason.myRes[e];
        if (r == SR_SKIPPED || r == SR_INJURED || r == SR_NONE) {
            UiTextR(UF_JP400, r == SR_INJURED ? TR("Injured", "けが") : TR("Rested", "休み"), 1515, y + 14 + (38.5f - 20.3f) / 2, 14, C_DIM, 0);
        } else {
            float ty = y + 14 + (38.5f - 39.5f) / 2;
            UiTextR(won ? UF_JP700 : UF_JP400, RoundShort(e), 1515, ty, 14, won ? C_GOLD : C_TEXT, 0);
            UiTextR(UF_BC500, TextFormat("+%d", gSeason.myPts[e]), 1515, ty + 20.3f, 16, C_LIME, 0);
        }
        if (!lastRow) UiRect(1193, y + 66.5f, 322, 1, C_CARDB);
        y += 67.5f;
    }
}

// 右下：設定（シーズンの設定はここで変える。ほかの設定は「すべての設定」から）。戻り値 5 = すべての設定を開く
static int HubSettings(void)
{
    int act = 0;
    float x = 1164, y = 415, w = 380, h = 298;
    UiCard(x, y, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 28, cw = w - 2 - 56, top = y + 1 + 24;
    UiText(UF_JP500, TR("Settings", "設定"), cx, top, 14, C_MUTED, 0);
    static const char *LV_EN[3] = { "Easy", "Normal", "Pro" }, *LV_JA[3] = { "やさしい", "ふつう", "プロ" };
    const char *lab[4] = { TR("AI level", "AI の強さ"), TR("Style", "難しさ"), TR("Match length", "試合の長さ"), TR("Play", "試合の進め方") };
    const char *val[4] = {
        gLang == LANG_JA ? LV_JA[gSeason.aiLevel % 3] : LV_EN[gSeason.aiLevel % 3],
        gSeason.style == STYLE_CASUAL ? TR("Casual", "カジュアル") : TR("Real", "リアル"),
        gSeason.lengthMode == 1 ? TR("1 set", "1セット") : gSeason.lengthMode == 2 ? TR("Tiebreak", "タイブレーク") : TR("Real (Bo3 / Bo5)", "現実（3・5セット）"),
        gSeason.quickPlay ? TR("Key points only", "見どころだけ") : TR("Every point", "全部プレイ"),
    };
    const char *keys[4] = { "L", "C", "M", "H" };
    float ry = top + 20.3f + 8;
    for (int i = 0; i < 4; i++) {
        float rh = 40;
        bool over = UiOver(cx - 8, ry, cw + 16, rh);
        float e = UiAnim(A_SET0 + i, over);
        if (e > 0.01f) UiRound(cx - 10, ry + 2, cw + 20, rh - 4, 8, Fade(UiHex(0x16233A), e));
        UiText(UF_JP400, lab[i], cx, ry + (rh - UiTextH(UF_JP400, 14)) / 2, 14, C_TEXT, 0);
        float kw = UiTextW(UF_BC500, keys[i], 13, 0) + 14;
        float kx = cx + cw - kw;
        UiKeyChip(keys[i], kx, ry + (rh - 19.6f) / 2, 13, C_MUTED, C_LINE, e > 0.01f ? UiLift(C_CARD, 0.0f) : C_CARD, 1, 6, 1);
        const char *v = val[i];
        float vw = UiTextW(UF_JP700, v, 14, 0);
        float ax = kx - 12;
        Color arr = UiLift(C_DIM, 0.5f * e);
        UiTextR(UF_BC600, ">", ax, ry + (rh - UiTextH(UF_BC600, 16)) / 2, 16, arr, 0);
        ax -= UiTextW(UF_BC600, ">", 16, 0) + 8;
        UiTextR(UF_JP700, v, ax, ry + (rh - UiTextH(UF_JP700, 14)) / 2, 14, UiLift(C_TEXT, 0.3f * e), 0);
        ax -= vw + 8;
        UiTextR(UF_BC600, "<", ax, ry + (rh - UiTextH(UF_BC600, 16)) / 2, 16, arr, 0);
        int ch = 0;
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ch = 1;
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) ch = -1;
        if (IsKeyPressed(i == 0 ? KEY_L : i == 1 ? KEY_C : i == 2 ? KEY_M : KEY_H)) ch = 1;
        if (ch) {
            if (i == 0) gSeason.aiLevel = (gSeason.aiLevel + 3 + ch) % 3;
            if (i == 1) gSeason.style = gSeason.style == STYLE_CASUAL ? STYLE_REAL : STYLE_CASUAL;
            if (i == 2) gSeason.lengthMode = (gSeason.lengthMode + 3 + ch) % 3;
            if (i == 3) gSeason.quickPlay = !gSeason.quickPlay;
            SeasonSave();
        }
        if (i < 3) UiRect(cx, ry + rh - 1, cw, 1, C_CARDB);
        ry += rh;
    }
    if (LineButton(A_ALLSET, cx, y + h - 1 - 24 - 44, cw, 44, 10, TR("All settings", "すべての設定"), 15, "P", false)) act = 5;
    if (IsKeyPressed(KEY_P)) act = 5;
    return act;
}

// 下：これからの大会（次の大会の後から 6 つ）
static void HubUpcoming(int ev)
{
    UiText(UF_JP500, TR("Coming up", "これからの大会"), 56, 741, 14, C_MUTED, 0);
    int from = gSeason.finished ? SEASON_EVENTS : ev + 1, n = 0, sc[3] = { 0 };
    for (int e = from; e < SEASON_EVENTS && n < 6; e++, n++) sc[EV[e].surface]++;
    if (n == 0) { UiText(UF_JP400, TR("No more events this season", "今季の大会はこれで終わり"), 56, 791, 14, C_DIM, 0); return; }
    int top = sc[SURF_CLAY] >= sc[SURF_GRASS] && sc[SURF_CLAY] >= sc[SURF_HARD] ? SURF_CLAY : sc[SURF_GRASS] >= sc[SURF_HARD] ? SURF_GRASS : SURF_HARD;
    const char *seasonName = top == SURF_CLAY ? TR("clay season", "クレーシーズン") : top == SURF_GRASS ? TR("grass season", "芝シーズン") : TR("hard court season", "ハードコートシーズン");
    UiText(UF_JP400, seasonName, 56 + UiTextW(UF_JP500, TR("Coming up", "これからの大会"), 14, 0) + 16, 742, 13, C_DIM, 0);
    float cw = (1488 - 14 * 5) / 6.0f;
    for (int k = 0; k < n; k++) {
        int e = from + k;
        float x = 56 + k * (cw + 14), y = 775.3f, h = 67.65f;
        bool slam = EV[e].tier == 0;
        bool over = UiOver(x, y, cw, h);
        float a = UiAnim(A_UP0 + k, over);
        UiPushScale(x + cw / 2, y + h / 2, 1.0f + 0.03f * a);
        float b = slam ? 1.0f : 0.0f;
        Color bg = slam ? UiHex(0x1A1810) : C_CARD;
        UiCard(x, y, cw, h, 10, UiLift(bg, 0.06f * a), b, UiLift(UiHex(0x5C4C1C), 0.15f * a));
        UiRoundTopBand(x + b, y + b, cw - 2 * b, h - 2 * b, 10 - b, 4, slam ? C_GOLD : SurfC(EV[e].surface));
        const char *nm = ShortName(EV[e].name);
        UiFontId nf = slam ? UF_JP700 : UF_JP500;
        UiText(nf, nm, x + b + 14, y + b + 16, UiFitPx(nf, nm, 14, cw - 28 - 2 * b, 10, 0), slam ? C_GOLD : UiLift(C_TEXT, 0.3f * a), 0);
        const char *sub = TextFormat("%s ・ %s", TierShort(EV[e].tier), SurfName(EV[e].surface));
        UiText(UF_JP400, sub, x + b + 14, y + b + 16 + 20.27f + 2, 12, slam ? UiHex(0xB8A266) : C_MUTED, 0);
        UiPopScale();
    }
}

// サブのタブ（カレンダー：予定表・ニュース、選手：戦績・体調）
static int SubTabsN(const char **L, int n, int cur)
{
    float x = 56; int hit = cur;
    for (int i = 0; i < n; i++) {
        float w = UiTextW(UF_JP500, L[i], 14, 0) + 32;
        bool on = cur == i, over = UiOver(x, 104, w, 32);
        float e = UiAnim(A_SUB0 + i, over && !on);
        if (on) UiRound(x, 104, w, 32, 16, UiHex(0x1F3156));
        else UiCard(x, 104, w, 32, 16, UiLift(C_BG, 0.04f * e), 1, UiLift(C_LINE, 0.3f * e));
        UiText(UF_JP500, L[i], x + 16, 104 + (32 - UiTextH(UF_JP500, 14)) / 2, 14, on ? UiHex(0x9CC0FF) : UiLift(C_MUTED, 0.4f * e), 0);
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) hit = i;
        x += w + 10;
    }
    UiText(UF_JP400, TR("Q / E: switch", "Q / E：切り替え"), x + 8, 110, 13, C_DIM, 0);
    return hit;
}
static int SubTabs(const char *a, const char *b, int cur) { const char *L[2] = { a, b }; return SubTabsN(L, 2, cur); }

// ======================= カレンダー・ランキング・選手（ホームと同じカード・行・字で） =======================
#define TAB_TOP  164.0f   // サブのタブがあるページのカードの上（ないページは 120）
#define TAB_BOT  843.0f   // カードの下（ホームの「これからの大会」の下と同じ）
enum { A_CAL0 = 100, A_RANK0 = 130, A_RES0 = 180 };

// 角丸の棒グラフ（地 #1C2738）
static void HubBar(float x, float y, float w, float h, float k, Color c)
{
    UiRound(x, y, w, h, h / 2, UiHex(0x1C2738));
    if (k > 0.0f) UiRound(x, y, fmaxf(w * Clamp01(k), h), h, h / 2, c);
}
// カードの見出し（左上の小さな灰色の字）。右に小さな補足
static void CardTitle(float x, float y, const char *t, const char *right, float rightX)
{
    UiText(UF_JP500, t, x, y, 14, C_MUTED, 0);
    if (right && right[0]) UiTextR(UF_JP400, right, rightX, y + 1, 13, C_DIM, 0);
}
static Color FatigueC(float f) { return gSeason.injuryLeft > 0 ? C_WARN : f < 40.0f ? C_LIME : f < 65.0f ? C_GOLD : C_WARN; }
static const char *FatigueName(float f)
{
    return gSeason.injuryLeft > 0 ? TR("Injured", "けが") : f < 25.0f ? TR("Fresh", "万全") : f < 45.0f ? TR("Good", "良好") : f < 65.0f ? TR("Tired", "疲れ気味") : f < 85.0f ? TR("Exhausted", "かなり疲れている") : TR("At the limit", "限界");
}
static int BestRank(int ev)
{
    int b = gSeason.rankStart > 0 ? gSeason.rankStart : 999;
    for (int w = 0; w < ev && w < SEASON_EVENTS; w++) if (gSeason.rankAfter[w] > 0 && gSeason.rankAfter[w] < b) b = gSeason.rankAfter[w];
    return b;
}

// ---- カレンダー：予定表（21 大会を 2 列に）----
static void TabSchedule(int ev, int me)
{
    float x = 56, y = TAB_TOP, w = 1488, h = TAB_BOT - TAB_TOP;
    UiCard(x, y, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 28, top = y + 1 + 28;
    CardTitle(cx, top, TextFormat(TR("%d season  -  %d events", "%d 年のシーズン ・ %d 大会"), SEASON_YEAR, SEASON_EVENTS), NULL, 0);
    {   // 凡例（右上）：コートの色とグランドスラム
        const char *L[4] = { TR("Hard", "ハード"), TR("Clay", "クレー"), TR("Grass", "芝"), TR("Grand Slam", "グランドスラム") };
        Color C[4] = { C_BLUE, C_CLAY, C_GRASS, C_GOLD };
        float lx = x + w - 1 - 28;
        for (int i = 3; i >= 0; i--) {
            lx -= UiTextW(UF_JP400, L[i], 13, 0);
            UiText(UF_JP400, L[i], lx, top + 1, 13, C_MUTED, 0);
            lx -= 8 + 10; UiRound(lx, top + 1 + 4.4f, 10, 10, 5, C[i]); lx -= 20;
        }
    }
    float colW = (w - 2 - 56 - 24) / 2.0f, rowH = 53.0f, y0 = top + 20.3f + 14;
    for (int e = 0; e < SEASON_EVENTS; e++) {
        int col = e < 11 ? 0 : 1, row = e < 11 ? e : e - 11;
        float rx = cx + col * (colW + 24), ry = y0 + row * rowH;
        bool cur = e == ev && !gSeason.finished, past = e < ev || gSeason.finished, slam = EV[e].tier == 0;
        bool over = UiOver(rx, ry, colW, rowH);
        float a = UiAnim(A_CAL0 + e, over);
        if (cur) UiCard(rx - 12, ry + 3, colW + 24, rowH - 6, 10, UiLift(UiHex(0x16233A), 0.04f * a), 1, Fade(C_LIME, 0.7f));
        else if (a > 0.01f) UiRound(rx - 12, ry + 3, colW + 24, rowH - 6, 10, Fade(UiHex(0x16233A), 0.85f * a));
        UiRound(rx, ry + (rowH - 32) / 2, 4, 32, 2, slam ? C_GOLD : SurfC(EV[e].surface));
        char place[96], month[32];
        PlaceMonth(e, place, sizeof(place), month, sizeof(month));
        UiFontId nf = slam ? UF_JP700 : UF_JP500;
        Color nc = slam ? C_GOLD : past ? UiHex(0xA9B5C7) : C_TEXT;
        UiText(nf, EV[e].name, rx + 18, ry + 8, UiFitPx(nf, EV[e].name, 15, colW * 0.62f, 11, 0), nc, 0);
        UiText(UF_JP400, TextFormat("%s ・ %s ・ %s ・ %s%s", month, TierLong(EV[e].tier), SurfName(EV[e].surface), TextFormat(TR("%d players", "%d人"), EV[e].size), SeasonIsHome(e) ? TR("  ・  HOME", " ・ 地元") : ""), rx + 18, ry + 8 + 21.5f, 12, SeasonIsHome(e) ? UiHex(0x7FD8C8) : C_MUTED, 0);
        float right = rx + colW;
        if (cur) {   // 今週
            const char *t = TR("This week", "今週");
            float tw = UiTextW(UF_JP700, t, 12, 0) + 20;
            UiRound(right - tw, ry + (rowH - 22) / 2, tw, 22, 11, C_LIME);
            UiText(UF_JP700, t, right - tw + 10, ry + (rowH - 17.4f) / 2, 12, C_BG, 0);
        } else if (past) {
            int r = gSeason.myRes[e];
            if (r == SR_SKIPPED || r == SR_INJURED || r == SR_NONE) UiTextR(UF_JP400, r == SR_INJURED ? TR("Injured", "けが") : r == SR_SKIPPED && gSeason.prac[e] > 0 ? SeasonPracticeName(gSeason.prac[e]) : TR("Rested", "休み"), right, ry + (rowH - 20.3f) / 2, 14, C_DIM, 0);
            else {
                bool won = r == SR_WON;
                float ty = ry + (rowH - 39.5f) / 2;
                UiTextR(won ? UF_JP700 : UF_JP400, RoundShort(e), right, ty, 14, won ? C_GOLD : C_TEXT, 0);
                UiTextR(UF_BC500, TextFormat("+%d", gSeason.myPts[e]), right, ty + 20.3f, 16, C_LIME, 0);
            }
        } else {   // これから：守るポイント
            int d = gSeason.pl[me].pts[e];
            float ty = ry + (rowH - 36.5f) / 2;
            UiTextR(UF_JP400, TR("Defending", "守るポイント"), right, ty, 12, C_DIM, 0);
            UiTextR(UF_BC600, TextFormat("%d", d), right, ty + 17.4f, 16, d > 0 ? C_TEXT : C_DIM, 0);
        }
        if (row < (col == 0 ? 10 : 9) && !cur && !(e + 1 == ev)) UiRect(rx, ry + rowH - 1, colW, 1, C_CARDB);
    }
}

// ---- カレンダー：ニュース（新しい週から。2 列に流す）----
// ======================= ニュース（型に名前・大会を入れて記事にする） =======================
//   週ごとに「結果」の記事（優勝・自分の結果・波乱・けが・ランキング）と、種から決まる「話題」の記事（不祥事・意見・コーチ・用具・連勝・展望）を作る
//   同じ週はいつ見ても同じ記事（セーブの種と週から乱数）。不祥事は架空の選手だけ（実在の選手がモデルの選手には付けない）
typedef enum { NK_YOU_TITLE, NK_YOU_RESULT, NK_YOU_INJURY, NK_YOU_RANK, NK_YOU_MILESTONE, NK_CHAMP, NK_UPSET, NK_INJURY,
               NK_SCANDAL, NK_OPINION, NK_COACH, NK_SPONSOR, NK_STREAK, NK_PREVIEW, NK_ABOUTYOU, NK_YOU_QUAL,
               NK_YOU_TITLE_LOW, NK_YOU_TITLE_TOP, NK_YOU_RESULT_LOW, NK_YOU_RESULT_TOP, NK_OPINION_TOP, NK_OPINION_LOW, NK_ABOUTYOU_BAD,
               NK_YOU_SMASH, NK_YOU_SWAT, NK_YOU_BOO, NK_YOU_WALKOFF, NK_YOU_REPBAD, NK_YOU_REPGOOD, NK_RIVAL_WIN, NK_RIVAL_LOSS, NK_YOU_MWIN, NK_YOU_MLOSS,
               NK_YOU_GIANT, NK_GIANT, NK_YOU_MARATHON, NK_YOU_WSTREAK, NK_YOU_FIRSTWIN, NK_YOU_SLUMP, NK_QRUN,
               NK_PRE_FIRST, NK_PRE_REVENGE, NK_PRE_LEAD, NK_PRE_EVEN, NK_PRE_FAV, NK_PRE_DOG, NK_PRE_FINAL,   // 試合前の予想（大会の途中、次の相手が決まっているとき）
               NK_YOU_REVENGE, NK_YOU_COMEBACK, NK_YOU_ROUT, NK_YOU_UPSETLOSS, NK_YOU_NEMESIS, NK_EVENT_LIVE,
               NK_PRESS_HUMBLE, NK_PRESS_CONFIDENT, NK_PRESS_TAUNT, NK_PRESS_PRAISE, NK_PRESS_COMPLAIN, NK_PRESS_SHORT,   // 記者会見（PC_* の順）
               NK_YOU_DEAL, NK_YOU_DEALEND, NK_YOU_TEAM, NK_YOU_BROKE, NK_RETIRE, NK_ROOKIE, NK_NEWYEAR,
               NK_YOU_MPSAVED, NK_YOU_MPMISSED, NK_YOU_BLOWN, NK_YOU_ROUTED, NK_YOU_RALLY,
               NK_YOU_BPWASTED, NK_YOU_BPSAVED, NK_YOU_BAGEL, NK_YOU_BAGELED, NK_YOU_MPSAVEDMANY, NK_YOU_MPMISSEDMANY,
               NK_DESTINY_INTRO, NK_DESTINY_TITLE, NK_DESTINY_RANK, NK_DESTINY_PASS, NK_HOME_PREVIEW, NK_HOME_GOOD, NK_HOME_BAD, NK_YOU_RETURN, NK_YOU_COMEBACKTITLE, NK_RECORD_CHASE, NK_RECORD_BROKEN, NK_AI_FIRSTTITLE, NK_AI_NICKNAME, NK_AI_RIVALRY, NK_COUNT } NewsKind;
#define IS_PRESS(k) ((k) >= NK_PRESS_HUMBLE && (k) <= NK_PRESS_SHORT)
#define IS_PRE(k) ((k) >= NK_PRE_FIRST && (k) <= NK_PRE_FINAL)
struct NewsItem { int kind, tpl, week, ev, a, b, n, m; };
static int sCardReq = -1;               // 次の画面の前に作る画像（0 = 新聞の一面、1 = キャリアカード）
static struct NewsItem sCardItem; static bool sCardItemOk = false;

typedef struct { const char *hEn, *hJa, *bEn, *bJa; } NewsTpl;
// 置き換え：{A} 主役 {B} 相手 {EV} 大会 {CITY} 街 {COURT} コート {SURF} コート種別 {N} {M} 数 {RA} {RB} 順位 {NEXT} 次の大会 {YOU} 自分
static const NewsTpl NT_YOU_TITLE[] = {
    { "{YOU} lifts the {EV} trophy", "{YOU}、{EV}で優勝",
      "{YOU} is the champion in {CITY}. Point by point, the {COURT} crowd watched a player grow into the moment.\n\"I just tried to hit my spot on every ball,\" {YOU} said with the trophy. \"This week means a lot.\"\nThe title is worth {N} points and lifts {YOU} to #{RA} in the world.",
      "{CITY}で{YOU}が優勝した。{COURT}の観客は、1 ポイントごとに大舞台に慣れていく姿を見届けた。\n「1 球 1 球、狙ったところに打つことだけ考えていた。この 1 週間は特別」と、トロフィーを手に{YOU}は話した。\nこの優勝で{N}ポイントを加え、世界ランキングは{RA}位に上がった。" },
    { "Champion {YOU}: \"I didn't expect this\"", "優勝の{YOU}「ここまで来られるとは思わなかった」",
      "Few picked {YOU} at the start of {EV}. Five days later, the name is on the honours board.\n\"Honestly, I came here to get matches. Now I am holding this,\" {YOU} laughed.\nWith {N} points, {YOU} climbs to #{RA}. Next stop: {NEXT}.",
      "{EV}の開幕前、{YOU}の優勝を予想した人はほとんどいなかった。それが大会の最後には、優勝者として名前が刻まれた。\n「正直、試合をこなしに来たつもりだった。それが今これを持っている」と{YOU}は笑った。\n{N}ポイントを加えて{RA}位へ。次は{NEXT}に向かう。" },
};
static const NewsTpl NT_YOU_RESULT[] = {
    { "{YOU} reaches the {ROUND} in {CITY}", "{YOU}、{EV}は{ROUND}まで",
      "{YOU}'s run at {EV} ended in the {ROUND}. {N} points go into the ranking, which now reads #{RA}.\nThe coach's verdict: \"Good signs. The level is there, we need to keep it for longer.\"",
      "{EV}での{YOU}の挑戦は{ROUND}で終わった。{N}ポイントを加え、ランキングは{RA}位。\nコーチは「いい兆しはある。レベルは出せている。あとはそれを長く続けること」と振り返った。" },
    { "Lessons from {CITY} for {YOU}", "{YOU}、{CITY}で得たもの",
      "It was not the week {YOU} wanted, but the {ROUND} at {EV} still brings {N} points (#{RA}).\n\"I will look at the video and learn,\" {YOU} said. \"The next event is soon.\"",
      "{YOU}にとって思い通りの週ではなかったが、{EV}の{ROUND}で{N}ポイントを手にした（{RA}位）。\n「映像を見直して次に生かす。次の大会はすぐ来る」と{YOU}は前を向いた。" },
};
static const NewsTpl NT_YOU_QUAL[] = {
    { "{YOU} falls in qualifying at {EV}", "{YOU}、{EV}は予選で敗退",
      "{YOU} could not get through qualifying in {CITY}. The main draw will have to wait.\n\"The level in qualifying is very high,\" {YOU} said. \"Every match is like a final.\"",
      "{YOU}は{CITY}の予選を突破できず、本戦入りはならなかった。\n「予選のレベルはとても高い。1 試合 1 試合が決勝のよう」と{YOU}は話した。" },
    { "No main draw for {YOU} in {CITY}", "{YOU}、{CITY}で本戦に届かず",
      "A tough day in qualifying for {YOU} at {EV}. With the ranking at #{RA}, {YOU} needs results to get direct entry soon.",
      "{EV}の予選で{YOU}は敗れた。ランキングは{RA}位。本戦にそのまま入れる順位まで、結果を積み重ねたい。" },
};
static const NewsTpl NT_YOU_INJURY[] = {
    { "{YOU} retires injured at {EV}", "{YOU}、{EV}でけがのため棄権",
      "{YOU} had to stop during the match at {EV}. The medical team advised rest, and {YOU} will miss the next two events.\n\"It hurts to stop like this,\" {YOU} said. \"I will come back stronger.\"",
      "{EV}の試合中、{YOU}はプレーを続けられなくなり棄権した。医療スタッフの判断で休養が必要となり、次の 2 大会は欠場する。\n「こんな形で終わるのは悔しい。強くなって戻ってくる」と{YOU}は話した。" },
};
static const NewsTpl NT_YOU_RANK[] = {
    { "{YOU} climbs to #{RA}", "{YOU}、ランキング{RA}位に上昇",
      "This week's ranking shows {YOU} up {N} places to #{RA}. The points from {EV} made the difference.",
      "今週のランキングで{YOU}は{N}つ順位を上げ、{RA}位になった。{EV}で取ったポイントが効いた。" },
};
static const NewsTpl NT_YOU_MILESTONE[] = {
    { "{YOU} enters the top {N}", "{YOU}、ついにトップ{N}入り",
      "A new career high: {YOU} is now #{RA} and inside the top {N} for the first time.\n\"I wrote this goal on my phone at the start of the year,\" {YOU} admitted. \"Now I need a new one.\"",
      "自己最高を更新した。{YOU}は{RA}位となり、初めてトップ{N}に入った。\n「年の初めにスマホのメモに書いた目標だった。新しい目標を書かないと」と{YOU}は照れくさそうに語った。" },
};
static const NewsTpl NT_CHAMP[] = {
    { "{A} wins {EV}", "{A}が{EV}で優勝",
      "{A} took the title in {CITY}, beating {B} in the final on {COURT}.\nThat makes {N} titles for {A} this season. \"The {SURF} here suited my game from the first day,\" said the champion.",
      "{CITY}の{COURT}で行われた決勝で、{A}が{B}を破り優勝した。\n{A}は今季{N}度目の優勝。「初日からここの{SURF}が自分のテニスに合っていた」と話した。" },
    { "{A} too strong for {B} in the {EV} final", "{EV}決勝、{A}が{B}を退ける",
      "The final in {CITY} went the way of {A}. {B} fought hard but could not find answers to the pressure from the baseline.\n\"{B} pushed me all the way,\" said {A}. \"I had to play my best tennis.\"",
      "{CITY}での決勝は{A}に軍配が上がった。{B}は粘ったが、ベースラインからの圧力に最後まで答えを見つけられなかった。\n「{B}に最後まで追い込まれた。最高のテニスをするしかなかった」と{A}は振り返った。" },
    { "{A} claims {EV} crown", "{A}、{EV}を制す",
      "Seeded players fell one by one in {CITY}, but {A} kept winning. In the final, {A} beat {B}.\nWith this title {A} now sits at #{RA} in the ranking.",
      "{CITY}ではシード選手が次々と姿を消すなか、{A}は勝ち続けた。決勝では{B}を下した。\nこの優勝で{A}のランキングは{RA}位となった。" },
};
static const NewsTpl NT_UPSET[] = {
    { "Shock in {CITY}: top seed {A} out", "波乱：第 1 シードの{A}が{EV}で早々に敗退",
      "Top seed {A} is already out of {EV}. Nobody expected it, least of all {A}.\n\"I felt slow on the {SURF},\" {A} said. \"Sometimes the week just does not start well.\"",
      "第 1 シードの{A}が{EV}で早くも姿を消した。誰も予想しなかった結果で、本人もその一人だった。\n「{SURF}で足が重かった。うまく入れない週もある」と{A}は肩を落とした。" },
};
static const NewsTpl NT_INJURY[] = {
    { "{A} withdraws from {EV} with injury", "{A}、けがで{EV}を欠場",
      "World #{RA} {A} has pulled out of {EV}. The team said it is a precaution after pain in practice.\n\"I want to be ready for the big events,\" {A} wrote to fans.",
      "世界{RA}位の{A}が{EV}を欠場する。練習中に痛みが出たため、大事を取ったとチームは説明している。\n「大きな大会に万全で臨みたい」と{A}はファンに伝えた。" },
    { "Injury blow for {A}", "{A}にけが、{EV}は欠場",
      "{A} (#{RA}) will miss {EV}. Doctors recommended a short rest.\nIt is a blow for the event, which loses one of its biggest names.",
      "{A}（{RA}位）が{EV}を欠場することになった。医師は短い休養を勧めた。\n大会にとっては、注目選手の一人を欠く痛手となった。" },
};
static const NewsTpl NT_SCANDAL[] = {
    { "{A} fined for racket abuse", "{A}、ラケット破壊で罰金",
      "{A} has been fined after smashing two rackets in a match last week. The umpire also gave a point penalty.\n\"I lost control. It is not an example for kids,\" {A} said in a statement. \"I apologise.\"",
      "{A}が先週の試合でラケットを 2 本たたき壊し、罰金処分を受けた。主審からはポイントペナルティーも科されていた。\n「感情を抑えられなかった。子どもたちの手本にならない。謝りたい」と{A}は声明を出した。" },
    { "{A} skips press conference, fined", "{A}、記者会見を欠席し罰金",
      "{A} did not attend the press conference after a loss and was fined by the tour.\nA spokesperson said {A} \"needed time alone\" and would speak to the media next week.",
      "{A}が敗戦後の記者会見を欠席し、ツアーから罰金を科された。\n関係者によると{A}は「一人で考える時間が必要だった」といい、来週には取材に応じるという。" },
    { "{A} and umpire in heated exchange", "{A}、主審と激しい口論",
      "Cameras caught a long argument between {A} and the chair umpire over a line call. {A} received a code violation.\n\"The ball was out. Everyone saw it,\" {A} insisted afterwards. The tour is reviewing the incident.",
      "ラインの判定をめぐって、{A}が主審と長く言い争う姿がカメラに映っていた。{A}には警告が出された。\n「あの球はアウトだった。みんな見ていた」と{A}は試合後も譲らなかった。ツアーはこの件を調べている。" },
    { "{A} late for match, warned", "{A}、試合に遅刻し警告",
      "{A} arrived on court twelve minutes late and was warned by the referee. {A} blamed traffic in {CITY}.\nFans were not impressed: the match had been delayed already by rain.",
      "{A}が試合に 12 分遅れてコートに現れ、レフェリーから警告を受けた。{A}は{CITY}の渋滞を理由に挙げた。\n雨ですでに開始が遅れていたこともあり、観客の反応は冷ややかだった。" },
    { "{A} apologises for social media post", "{A}、SNS の投稿を謝罪",
      "{A} deleted a post that mocked an opponent after a win and apologised hours later.\n\"It was meant as a joke between friends. It was wrong to post it,\" {A} wrote.",
      "{A}が、勝利の後に相手をからかう内容の投稿をし、数時間後に削除して謝罪した。\n「仲間内の冗談のつもりだった。投稿するべきではなかった」と{A}はつづった。" },
};
static const NewsTpl NT_OPINION[] = {
    { "{A}: \"The schedule is too long\"", "{A}「シーズンが長すぎる」",
      "World #{RA} {A} spoke out about the calendar: \"We play almost every week from January to November. Bodies are not machines.\"\n{A} suggested fewer mandatory events. Several players agreed in the locker room.",
      "世界{RA}位の{A}が日程について語った。「1 月から 11 月までほとんど毎週試合をしている。体は機械じゃない」\n{A}は出場義務のある大会を減らすべきだと訴えた。ロッカールームでは同意する選手も多い。" },
    { "{A} wants faster courts", "{A}「コートをもっと速く」",
      "\"Every court feels the same speed now,\" said {A} (#{RA}). \"I grew up on fast courts. Serve and volley should be rewarded.\"\nNot everyone agrees: baseliners like the long rallies.",
      "「今はどのコートも同じ速さに感じる」と{A}（{RA}位）。「自分は速いコートで育った。サーブ＆ボレーがもっと報われるべきだ」\nただ、ラリーを好むベースラインの選手からは反対の声もある。" },
    { "{A} on the new balls: \"They fly\"", "{A}、新しいボールに苦言「飛びすぎる」",
      "The balls used this week are livelier than usual, according to {A}. \"I hit a normal forehand and it lands at the back fence,\" {A} joked.\nThe tournament said the balls meet all the rules.",
      "今週の大会のボールはいつもより弾む、と{A}は話す。「普通にフォアを打っただけなのに、後ろのフェンスまで飛んでいく」と冗談まじりに語った。\n大会側は、ボールは規則どおりだとしている。" },
    { "{A}: \"The young players are coming\"", "{A}「若い選手が迫っている」",
      "\"Every week there is a new name that hits the ball unbelievably hard,\" said {A}. \"You cannot relax in a first round anymore.\"\nThe numbers back it up: more early upsets than last season.",
      "「毎週のように、信じられないほど強く打つ新しい名前が出てくる」と{A}。「もう 1 回戦でも気を抜けない」\n数字もそれを裏付けている。早いラウンドでの番狂わせは去年より多い。" },
};
static const NewsTpl NT_ABOUTYOU[] = {
    { "{A} on {YOU}: \"Dangerous player\"", "{A}、{YOU}を警戒「危険な存在」",
      "Asked about the rise of {YOU}, {A} did not hesitate: \"Very dangerous. Takes the ball early and does not give you time.\"\n{YOU} is now #{RB}. The two could meet soon.",
      "勢いに乗る{YOU}について問われた{A}は、迷わず答えた。「とても危険。早いタイミングで打ってきて、時間をくれない」\n{YOU}は現在{RB}位。二人が対戦する日は近いかもしれない。" },
    { "{A}: \"I watched {YOU}'s match\"", "{A}「{YOU}の試合を見ていた」",
      "\"Everyone is talking about {YOU} in the locker room,\" said {A}. \"Good timing, good head. I want to play against that.\"\nIt is a rare compliment from #{RA}.",
      "「ロッカールームでは皆が{YOU}の話をしている」と{A}。「タイミングがいいし、頭もいい。対戦してみたい」\n{RA}位の選手からの珍しい賛辞だ。" },
};
static const NewsTpl NT_COACH[] = {
    { "{A} splits with coach", "{A}、コーチと契約を解消",
      "{A} (#{RA}) has ended a three-year partnership with the coach. \"We achieved a lot together, but I need a new voice,\" {A} said.\nA new coach is expected to be named before {NEXT}.",
      "{A}（{RA}位）が 3 年間組んできたコーチとの契約を解消した。「一緒に多くのことを成し遂げたが、新しい声が必要だった」と{A}。\n{NEXT}までに新しいコーチが発表される見通しだ。" },
    { "{A} adds a former champion to the team", "{A}、元王者をチームに迎える",
      "{A} has hired a former Grand Slam champion as a part-time coach. The focus: the serve and the net game.\n\"I want more free points,\" {A} explained.",
      "{A}が、元グランドスラム王者をパートタイムのコーチとして迎えた。テーマはサーブとネットプレーだという。\n「もっと楽にポイントを取りたい」と{A}は理由を語った。" },
};
static const NewsTpl NT_SPONSOR[] = {
    { "{A} switches rackets", "{A}、ラケットを変更",
      "{A} is using a new racket this week: a heavier frame with more power. \"It took two weeks to get used to it,\" {A} said.\nThe change shows: {A}'s first serve was the fastest of the week.",
      "{A}が今週から新しいラケットを使っている。重めで、パワーの出るフレームだ。「慣れるまで 2 週間かかった」と{A}。\nその効果か、{A}のファーストサーブは今週いちばん速かった。" },
    { "{A} signs new apparel deal", "{A}、新しいウェア契約",
      "{A} (#{RA}) has signed a multi-year clothing deal. The first new outfit will be seen at {NEXT}.\n\"I helped choose the colours,\" {A} said. \"Fans will like it.\"",
      "{A}（{RA}位）が複数年のウェア契約を結んだ。新しいウェアは{NEXT}でお披露目となる。\n「色は自分も一緒に選んだ。ファンも気に入ってくれると思う」と{A}は話した。" },
};
static const NewsTpl NT_STREAK[] = {
    { "{A} on a roll: {N} titles this season", "{A}が好調、今季{N}勝目",
      "Nobody is winning like {A} right now. This season {A} has already won {N} titles, the most on tour.\n\"I don't think about the streak,\" {A} said. \"Only the next match.\"",
      "今いちばん勝っているのは{A}だ。今季すでに{N}大会で優勝し、ツアー最多となった。\n「連勝のことは考えていない。次の試合のことだけ」と{A}は言う。" },
};
static const NewsTpl NT_PREVIEW[] = {
    { "Preview: {NEXT}", "展望：{NEXT}",
      "Next up is {NEXT} on {SURF}. The favourites are {A} (#{RA}) and {B} (#{RB}).\n\"Whoever adapts first to the conditions will win,\" said a former champion.",
      "次は{SURF}コートの{NEXT}。優勝候補は{A}（{RA}位）と{B}（{RB}位）だ。\n「先に環境に慣れた方が勝つ」と元王者は予想する。" },
};
// ---- 型の追加：順位で変わる記事・コートでの態度の記事 ----
static const NewsTpl NT_YOU_TITLE_LOW[] = {
    { "Cinderella story: #{RB} {YOU} wins {EV}", "大躍進：{RB}位の{YOU}が{EV}優勝",
      "Ranked #{RB} at the start of the week, {YOU} was not on anyone's list. Now {YOU} is the champion of {EV}.\n\"A month ago I was playing in front of twenty people,\" {YOU} said. \"Today the whole {COURT} was singing my name.\"\nThe ranking jumps to #{RA}.",
      "大会前のランキングは{RB}位。誰の予想にも入っていなかった{YOU}が、{EV}を制した。\n「1 か月前は 20 人の前で試合をしていた。今日は{COURT}の観客全員が名前を呼んでくれた」と{YOU}。\nランキングは{RA}位へ一気に上がった。" },
};
static const NewsTpl NT_YOU_TITLE_TOP[] = {
    { "{YOU} delivers as the favourite at {EV}", "本命の{YOU}、{EV}で順当に優勝",
      "There was pressure on {YOU} as one of the top players, and {YOU} handled it. The {EV} title adds {N} points.\n\"When you are ranked this high, everyone plays their best tennis against you,\" {YOU} said. \"I had to earn every match.\"",
      "上位選手として重圧のかかる中、{YOU}はしっかり結果を出した。{EV}の優勝で{N}ポイントを加えた。\n「この順位にいると、相手は皆いちばんいいテニスをしてくる。1 試合 1 試合を勝ち取るしかなかった」と{YOU}。" },
};
static const NewsTpl NT_YOU_RESULT_LOW[] = {
    { "Unknown {YOU} makes noise in {CITY}", "無名の{YOU}、{CITY}で存在感",
      "Few in {CITY} knew the name {YOU} before this week. The run to the {ROUND} changed that. {N} points move {YOU} to #{RA}.\n\"Every point here is bigger than what I play for at home,\" {YOU} smiled.",
      "今週まで{CITY}で{YOU}の名前を知る人は少なかった。{ROUND}まで勝ち進んだことで、それが変わった。{N}ポイントを加え{RA}位に。\n「ここでの 1 ポイントは、ふだん戦っている大会とは重みが違う」と{YOU}は笑った。" },
};
static const NewsTpl NT_YOU_RESULT_TOP[] = {
    { "Early exit for {YOU} at {EV}", "{YOU}、{EV}は{ROUND}で姿を消す",
      "More was expected from {YOU}, one of the top names in {CITY}. The {ROUND} was as far as it went.\n\"It is not a disaster, but I am not happy,\" {YOU} said. \"At this level you pay for every bad ten minutes.\"",
      "{CITY}で注目選手の一人だった{YOU}だが、{ROUND}で敗れた。期待はもっと大きかった。\n「最悪ではないが、満足はしていない。このレベルでは、悪い 10 分がそのまま結果に出る」と{YOU}は語った。" },
};
static const NewsTpl NT_OPINION_TOP[] = {
    { "World #{RA} {A}: \"We must protect the sport\"", "世界{RA}位の{A}「テニスを守る責任がある」",
      "As one of the faces of the tour, {A} spoke about fans and young players: \"Kids are watching us. We have to behave on court.\"\n{A} also asked for longer breaks between big events.",
      "ツアーの顔の一人として、{A}はファンや若い選手について語った。「子どもたちが見ている。コートでの振る舞いには責任がある」\nまた、大きな大会の間にもっと休みを取れるようにしてほしいとも訴えた。" },
    { "{A}: \"Being #{RA} is not the goal\"", "{A}「{RA}位が目標ではない」",
      "\"The ranking is a result. My goal is to play better tennis every week,\" said {A}.\nAsked about rivals, {A} smiled: \"Everybody wants to beat me. That keeps me awake.\"",
      "「ランキングは結果にすぎない。目標は毎週いいテニスをすること」と{A}。\nライバルについて聞かれると「皆が自分に勝ちたがっている。それが自分を眠らせない」と笑った。" },
};
static const NewsTpl NT_OPINION_LOW[] = {
    { "#{RA} {A}: \"Life outside the top 50 is hard\"", "{RA}位の{A}「トップ 50 の外は厳しい」",
      "\"I pay for my coach, my flights and my hotels. Some weeks I lose money,\" said {A}, ranked #{RA}.\n{A} wants more prize money for the early rounds and qualifying.",
      "「コーチも飛行機もホテルも自分で払う。赤字の週もある」と、{RA}位の{A}は話す。\n早いラウンドや予選の賞金をもっと増やしてほしいと訴えた。" },
    { "{A}: \"Qualifying is the toughest tournament\"", "{A}「予選こそいちばん厳しい大会」",
      "\"In qualifying everybody is hungry. Nobody gives you a free match,\" {A} (#{RA}) explained.\n\"If you get through, you are already tired for the main draw. That is our reality.\"",
      "「予選では全員が必死。楽な試合は一つもない」と{A}（{RA}位）は言う。\n「勝ち抜いても、本戦ではもう疲れている。それが自分たちの現実」" },
};
static const NewsTpl NT_ABOUTYOU_BAD[] = {
    { "{A} on {YOU}: \"Needs to control the temper\"", "{A}、{YOU}に苦言「感情を抑えるべき」",
      "Asked about {YOU}'s behaviour this season, {A} did not hold back: \"Talent is not the problem. The attitude is.\"\n\"Breaking rackets does not win points,\" added {A}.",
      "今季の{YOU}の振る舞いについて問われた{A}は、はっきり言った。「才能の問題じゃない。態度の問題だ」\n「ラケットを折ってもポイントは取れない」と付け加えた。" },
    { "Locker room cools on {YOU}", "{YOU}、ロッカールームで孤立？",
      "Several players are unhappy with {YOU}'s conduct. \"We all get angry. Not everybody shows it like that,\" said {A}.\nThe tour has not commented.",
      "{YOU}の態度に不満を持つ選手が少なくないという。「怒るのは皆同じ。でもあんな出し方はしない」と{A}。\nツアーはコメントしていない。" },
};
static const NewsTpl NT_YOU_SMASH[] = {
    { "{YOU} breaks {N} racket(s), fined", "{YOU}、ラケット{N}本を破壊し罰金",
      "{YOU} smashed {N} racket(s) during {EV}. The umpire handed out warnings{PEN}.\nThe tour fined {YOU}. \"I was angry with myself, not with anybody else,\" {YOU} said afterwards.",
      "{YOU}が{EV}の試合中にラケットを{N}本たたき壊した。主審からは警告{PEN}。\nツアーは{YOU}に罰金を科した。試合後{YOU}は「誰かにではなく、自分に怒っていた」と話した。" },
    { "Rackets fly as {YOU} loses control", "{YOU}、またもラケットに怒りをぶつける",
      "It happened again: {N} racket(s) destroyed by {YOU} in {CITY}{PEN}. Fans booed, and the clip spread fast online.\nSponsors are said to be watching closely.",
      "またしても、{YOU}が{CITY}でラケットを{N}本壊した{PEN}。観客からはブーイングが起き、その映像はネットで一気に広がった。\nスポンサーも注視しているという。" },
};
static const NewsTpl NT_YOU_SWAT[] = {
    { "{YOU} hits ball into the crowd", "{YOU}、球を観客席に打ち込む",
      "Frustrated after a lost point, {YOU} hit a ball into the stands at {EV}{PEN}. Nobody was hurt.\n\"That cannot happen,\" said a tour official. \"Players must think about the people sitting there.\"",
      "ポイントを失った後、{YOU}が{EV}で球を観客席に打ち込んだ{PEN}。けが人はいなかった。\n「あってはならないこと。そこに座っている人のことを考えなければ」とツアーの関係者は話した。" },
};
static const NewsTpl NT_YOU_BOO[] = {
    { "{CITY} crowd turns on {YOU}", "{CITY}の観客、{YOU}にブーイング",
      "{YOU}'s gestures toward the crowd at {EV} did not go down well. The boos grew louder with every point.\n\"I wanted energy,\" {YOU} explained. \"Maybe I went too far.\"",
      "{EV}で観客をあおる{YOU}のしぐさは受け入れられなかった。ポイントが進むごとにブーイングが大きくなった。\n「盛り上げたかった。やりすぎたかもしれない」と{YOU}は話した。" },
};
static const NewsTpl NT_YOU_WALKOFF[] = {
    { "{YOU} walks off mid-match at {EV}", "{YOU}、{EV}で試合途中に突然棄権",
      "Without a word to the umpire, {YOU} stopped playing and left the court at {EV}. No injury was reported.\nThe crowd in {CITY} booed. The tour said it will look into the incident.",
      "{EV}で{YOU}が主審に何も告げずにプレーをやめ、コートを去った。けがの報告はなかった。\n{CITY}の観客からはブーイングが起き、ツアーはこの件を調べるとしている。" },
};
static const NewsTpl NT_YOU_REPBAD[] = {
    { "{YOU}: the new bad boy of the tour?", "{YOU}、ツアーの新しい「悪童」か",
      "Broken rackets, warnings, boos: {YOU} has become one of the most talked-about players on tour, and not always for the tennis.\nSome fans love the passion. Others want to see more calm.",
      "壊したラケット、警告、ブーイング。{YOU}はツアーでいちばん話題の選手の一人になった。テニスの内容だけが理由ではない。\n情熱を愛するファンもいれば、もっと落ち着いた姿を見たいという声もある。" },
};
static const NewsTpl NT_YOU_REPGOOD[] = {
    { "{YOU} wins hearts on and off court", "{YOU}、コートの内外で人気上昇",
      "Fair, focused and friendly with fans: {YOU} is becoming a crowd favourite. Kids lined up for autographs after practice in {CITY}.\n\"I just try to enjoy it and show respect,\" {YOU} said.",
      "フェアで集中していて、ファンにも優しい。{YOU}は観客の人気者になりつつある。{CITY}では練習の後、サインを求める子どもたちの列ができた。\n「楽しむこと、相手を尊重することを心がけているだけ」と{YOU}は話した。" },
};

static const NewsTpl NT_RIVAL_WIN[] = {
    { "Revenge for {YOU}: {B} beaten at {EV}", "{YOU}、因縁の{B}に雪辱",
      "{WHY}. This time {YOU} came out on top against {B} in {CITY}.\n\"I had this match in my head for weeks,\" {YOU} admitted. \"Today I was ready.\"\nThe head to head now reads {N}-{M}.",
      "{WHY}。今回は{CITY}で{YOU}が{B}を破った。\n「この試合のことは何週間も頭にあった。今日は準備ができていた」と{YOU}は明かした。\n対戦成績は{YOU}の{N}勝{M}敗となった。" },
    { "{YOU} settles the score with {B}", "{YOU}、{B}との因縁の一戦を制す",
      "The crowd at {COURT} knew the story: {WHY}. {YOU} answered on court and beat {B}.\n{B} was short with the press afterwards: \"Well played. Next time.\"",
      "{COURT}の観客は二人の因縁を知っていた。{WHY}。{YOU}はコートで答えを出し、{B}を下した。\n試合後の{B}の言葉は短かった。「おめでとう。次は負けない」" },
};
static const NewsTpl NT_RIVAL_LOSS[] = {
    { "{B} beats {YOU} again", "{B}、またも{YOU}を退ける",
      "{WHY}. In {CITY}, {B} won the rematch as well. The head to head is now {N}-{M} for {YOU}.\n\"{B} knows my game too well,\" {YOU} said. \"I need something new.\"",
      "{WHY}。{CITY}での再戦も{B}が制した。対戦成績は{YOU}の{N}勝{M}敗。\n「{B}は自分のテニスを知り尽くしている。何か新しいものが必要」と{YOU}は話した。" },
    { "No revenge for {YOU} at {EV}", "{YOU}、{EV}で雪辱ならず",
      "Everyone was waiting for this one: {WHY}. But {B} stayed in control and won again.\n\"The rivalry is good for the tour,\" said {B}. \"For me too, today.\"",
      "誰もが待っていた一戦だった。{WHY}。しかし{B}が主導権を渡さず、再び勝った。\n「このライバル関係はツアーにとっていいこと。今日は自分にとってもね」と{B}は笑った。" },
};

// 1 試合ごと（本戦）：{MR} そのラウンド {SCORE} スコア {B} 相手
static const NewsTpl NT_YOU_MWIN[] = {
    { "{YOU} through at {EV}: {MR} win over {B}", "{YOU}、{EV}の{MR}で{B}に勝利",
      "{YOU} beat {B} {SCORE} in the {MR} at {EV}.\n\"I stayed with my plan and the important points went my way,\" {YOU} said in {CITY}.\nThe draw keeps going - one more step at a time.",
      "{EV}の{MR}で、{YOU}が{B}を{SCORE}で破った。\n「作戦どおりにやれた。大事なポイントを取れたのが大きい」と{YOU}は{CITY}で話した。\n次の試合へ、一歩ずつ勝ち上がる。" },
    { "{YOU} moves on in {CITY}", "{YOU}、{CITY}で勝ち上がる",
      "Another win for {YOU}: {SCORE} against {B} in the {MR} of {EV}.\nThe {COURT} crowd warmed to the rally game, and {YOU} looked comfortable on the {SURF}.\n\"I feel better with every match here,\" {YOU} said.",
      "{EV}の{MR}、{YOU}は{B}に{SCORE}で勝利した。\n{COURT}の観客もラリーに沸き、{YOU}は{SURF}のコートで落ち着いて見えた。\n「試合をするたびに感じがよくなっている」と{YOU}。" },
    { "{B} falls to {YOU} at {EV}", "{B}、{EV}で{YOU}に敗れる",
      "{B} could not find an answer to {YOU} in the {MR}. Final score: {SCORE}.\n\"{YOU} was better today,\" {B} admitted. \"I have to accept it.\"",
      "{MR}の{B}は、{YOU}に打つ手を見つけられなかった。スコアは{SCORE}。\n「今日は{YOU}の方が上だった。受け入れるしかない」と{B}は認めた。" },
    { "{YOU} into the next round at {EV}", "{YOU}、{EV}で次のラウンドへ",
      "{YOU} beat world #{OPR} {B} {SCORE} in the {MR}.\nIt was not always pretty, but {YOU} won the points that mattered.",
      "{YOU}が{MR}で世界{OPR}位の{B}を{SCORE}で下した。\nきれいな内容ばかりではなかったが、大事なポイントは取り切った。" },
    { "Steady {YOU} handles {B}", "落ち着いた{YOU}、{B}を退ける",
      "{SCORE}: {YOU} kept the errors low and let {B} make the mistakes in the {MR} of {EV}.\n\"Patience was the key,\" {YOU} said.",
      "{EV}の{MR}、{YOU}はミスを抑えて{B}のミスを誘い、{SCORE}で勝った。\n「我慢が大事だった」と{YOU}。" },
    { "{YOU} books a place in the next round of {EV}", "{YOU}、{EV}で次戦進出を決める",
      "{YOU} beat {B} {SCORE} in the {MR}. The first set was tight, then {YOU} pulled away.\n\"I found my range on the return after a few games,\" {YOU} explained.",
      "{YOU}が{MR}で{B}を{SCORE}で下した。第 1 セットは競ったが、そこから{YOU}が抜け出した。\n「何ゲームかしてリターンの感覚がつかめた」と{YOU}は説明した。" },
    { "Serve leads the way for {YOU}", "サーブがさえた{YOU}、{B}に勝利",
      "The serve carried {YOU} past {B} in the {MR} of {EV}: {SCORE}.\nFew break points were faced, and none in the big moments.",
      "{EV}の{MR}、{YOU}はサーブで主導権を握り、{B}に{SCORE}で勝った。\nブレークのピンチはほとんどなく、大事な場面では一度もなかった。" },
    { "{YOU} grinds past {B}", "粘りの{YOU}、{B}を振り切る",
      "Long rallies, heavy legs, and in the end a win for {YOU}: {SCORE} against {B}.\n\"I was ready to stay out there all day,\" {YOU} said in {CITY}.",
      "長いラリーが続き、脚も重くなったが、最後は{YOU}が{B}に{SCORE}で勝ち切った。\n「一日中でもコートにいるつもりだった」と{YOU}は{CITY}で語った。" },
    { "Forehand fires {YOU} into the next round", "フォアが火を噴いた{YOU}、{B}を下す",
      "{YOU}'s forehand did the damage in a {SCORE} win over {B} at {EV}.\n{B} admitted: \"I couldn't find a way to keep the ball away from it.\"",
      "{EV}で{YOU}のフォアハンドがさえ、{B}に{SCORE}で勝った。\n{B}は「あのフォアから球を遠ざける方法が見つからなかった」と認めた。" },
    { "Quiet confidence: {YOU} beats {B}", "淡々と勝利、{YOU}が{B}を退ける",
      "No drama, no fuss. {YOU} beat world #{OPR} {B} {SCORE} in the {MR} and walked off with a small nod to the crowd.",
      "派手さはないが、危なげもない。{YOU}は{MR}で世界{OPR}位の{B}を{SCORE}で下し、観客に軽く会釈してコートを後にした。" },
    { "{CITY} crowd behind {YOU} in win over {B}", "{CITY}の声援を背に、{YOU}が{B}に勝利",
      "The {COURT} crowd adopted {YOU} this week, and {YOU} rewarded them with a {SCORE} win over {B}.\n\"I could hear my name on every point,\" {YOU} smiled.",
      "{COURT}の観客は今週すっかり{YOU}の味方だ。その声援に応えるように、{YOU}は{B}に{SCORE}で勝った。\n「毎ポイント名前が聞こえた」と{YOU}は笑顔を見せた。" },
    { "{YOU} adapts to the {SURF} and beats {B}", "{SURF}コートに合わせた{YOU}、{B}に勝つ",
      "{YOU} changed the plan for the {SURF} court in {CITY}: more height, more patience. It worked, {SCORE} against {B}.",
      "{YOU}は{CITY}の{SURF}コートに合わせて作戦を変えた。球を高く、我慢強く。それが当たり、{B}に{SCORE}で勝った。" },
    { "Big points go to {YOU} against {B}", "大事な場面で強い{YOU}、{B}を破る",
      "The match turned on a handful of points, and {YOU} won almost all of them. {SCORE} over {B} in the {MR} of {EV}.",
      "勝負を分けたのはわずかなポイント。その多くを{YOU}が取った。{EV}の{MR}で{B}に{SCORE}の勝利。" },
};
static const NewsTpl NT_YOU_MLOSS[] = {
    { "{YOU} out of {EV} in the {MR}", "{YOU}、{EV}の{MR}で敗退",
      "{B} ended {YOU}'s week in {CITY}, winning {SCORE} in the {MR}.\n\"Not my day,\" {YOU} said. \"I will reset and go again at the next event.\"",
      "{CITY}での{YOU}の週は、{MR}で終わった。{B}が{SCORE}で勝利した。\n「今日は自分の日ではなかった。切り替えて次の大会に向かう」と{YOU}は話した。" },
    { "{B} stops {YOU} at {EV}", "{B}、{EV}で{YOU}を下す",
      "{B} was too solid for {YOU} in the {MR} of {EV}: {SCORE}.\nThe {COURT} crowd gave {YOU} warm applause on the way out.",
      "{EV}の{MR}、{B}が{SCORE}で{YOU}を退けた。\n{COURT}を去る{YOU}に、観客はあたたかい拍手を送った。" },
    { "{YOU}'s run ends against {B}", "{YOU}の挑戦、{B}の前に終わる",
      "{B} (#{OPR}) was too good in the {MR} of {EV}, winning {SCORE}.\n\"I learned a lot this week,\" {YOU} said. \"I will be back.\"",
      "{EV}の{MR}、{OPR}位の{B}が{SCORE}で{YOU}を上回った。\n「今週は多くを学んだ。また戻ってくる」と{YOU}。" },
    { "Close but not enough for {YOU}", "あと一歩及ばず、{YOU}が{MR}で敗退",
      "{YOU} had chances against {B}, but the big points went the other way: {SCORE}.\nThe coach: \"The level is there. The details will come.\"",
      "{YOU}にもチャンスはあったが、大事なポイントは{B}に渡った。スコアは{SCORE}。\nコーチは「レベルは足りている。細かいところはこれから」と話した。" },
    { "{B} edges {YOU} in the {MR}", "{YOU}、{MR}で{B}に惜敗",
      "{YOU} pushed {B} hard, but {B} held on to win {SCORE} at {EV}.\n\"A couple of points decided it,\" {YOU} said. \"I take positives.\"",
      "{YOU}は{B}を追い詰めたが、{EV}の{MR}は{B}が{SCORE}で逃げ切った。\n「数ポイントの差だった。収穫はある」と{YOU}。" },
    { "Tough day for {YOU} against {B}", "{YOU}、{B}の前に苦しい一日",
      "Nothing quite worked for {YOU} in the {MR}. {B} took it {SCORE}.\nThe coach: \"We will reset. The next event is a new chance.\"",
      "{MR}の{YOU}は何をしてもかみ合わなかった。{B}が{SCORE}で勝利。\nコーチは「切り替える。次の大会は新しいチャンス」と話した。" },
    { "{B} too consistent for {YOU} in {CITY}", "{B}の安定感、{YOU}を上回る",
      "{B} made almost no errors and beat {YOU} {SCORE} in the {MR} of {EV}.\n{YOU}: \"I had to take too many risks. That's credit to {B}.\"",
      "{B}はほとんどミスをせず、{EV}の{MR}で{YOU}を{SCORE}で下した。\n「リスクを取りすぎるしかなかった。それだけ{B}が良かった」と{YOU}。" },
};
// 大物食い・激闘・連勝・初勝利・スランプ・予選上がりの快進撃
//   {MYR} {OPR}：その試合のときの順位（自分・相手。ほかの選手の大物食いは勝った方・負けた方） {WIN} 勝った方 {SETS} セット数
static const NewsTpl NT_YOU_GIANT[] = {
    { "GIANT KILLING! World #{MYR} {YOU} stuns #{OPR} {B}", "大金星！世界{MYR}位の{YOU}が{OPR}位の{B}を撃破",
      "Nobody saw this coming. {YOU}, ranked #{MYR}, knocked out #{OPR} {B} {SCORE} in the {MR} of {EV}.\nThe {COURT} crowd was on its feet for the last point, and social media exploded within minutes.\n\"I just told myself: there is nothing to lose,\" said {YOU}. \"I still cannot believe it.\"\n{B} was gracious: \"{YOU} played without fear. Today the better player won.\"",
      "誰も予想しなかった。世界{MYR}位の{YOU}が、{EV}の{MR}で{OPR}位の{B}を{SCORE}で破った。\n最後のポイントが決まると{COURT}の観客は総立ちになり、SNS は数分で大騒ぎになった。\n「失うものは何もない、と自分に言い聞かせた。まだ信じられない」と{YOU}。\n敗れた{B}は「{YOU}は恐れずに打ってきた。今日はいい方が勝った」と相手をたたえた。" },
    { "Upset of the year? {YOU} topples {B} in {CITY}", "今季最大の番狂わせ？{YOU}、{CITY}で{B}を倒す",
      "#{MYR} beats #{OPR}. {YOU} took down {B} {SCORE} at {EV} and the tennis world is talking about one name tonight.\nBetting sites had {YOU} as a huge outsider. \"My phone has not stopped,\" {YOU} laughed after the {MR}.",
      "{MYR}位が{OPR}位を倒した。{EV}で{YOU}が{B}を{SCORE}で下し、今夜のテニス界はこの名前で持ちきりだ。\n戦前の予想では{YOU}は大穴扱いだった。「携帯が鳴りやまない」と{MR}のあと{YOU}は笑った。" },
    { "David beats Goliath: {YOU} downs {B}", "{YOU}、{B}を倒す大番狂わせ",
      "A #{MYR} player beating #{OPR}? It happened in {CITY}. {YOU} won {SCORE} in the {MR}.\nAt the press conference, {YOU} could not stop smiling: \"Tell my family I am OK, I am just shaking.\"",
      "{MYR}位が{OPR}位を倒す。それが{CITY}で起きた。{YOU}が{MR}で{SCORE}の勝利。\n会見の{YOU}は笑顔が止まらなかった。「家族には大丈夫と伝えて。手が震えているだけ」" },
};
static const NewsTpl NT_GIANT[] = {
    { "Shock in {CITY}: #{MYR} {A} knocks out #{OPR} {B}", "大波乱：世界{MYR}位の{A}が{OPR}位の{B}を破る",
      "{A}, ranked #{MYR}, beat seeded {B} (#{OPR}) {SCORE} in the {MR} of {EV}.\n\"I have watched {B} on TV for years,\" {A} said. \"Today I just played my game.\"\n{B} left {COURT} without speaking to the press.",
      "{EV}の{MR}で、世界{MYR}位の{A}がシード選手の{B}（{OPR}位）を{SCORE}で破った。\n「{B}はずっとテレビで見ていた選手。今日は自分のテニスをするだけだった」と{A}。\n{B}は会見に応じず{COURT}を後にした。" },
    { "{B} stunned by {A} at {EV}", "{B}、{EV}でまさかの敗退",
      "Seeded {B} is out of {EV} after a {SCORE} loss to world #{MYR} {A} in the {MR}.\nIt is the biggest win of {A}'s career so far.",
      "シードの{B}が、{MR}で世界{MYR}位の{A}に{SCORE}で敗れ、{EV}から姿を消した。\n{A}にとってはキャリア最大の勝利となった。" },
    { "{A} pulls off the upset of the week against {B}", "{A}、今週最大の番狂わせ",
      "{A} (#{MYR}) needed {SCORE} to send seed {B} (#{OPR}) home from {EV}.\nThe tour is buzzing about the newcomer.",
      "{MYR}位の{A}が、シードの{B}（{OPR}位）を{SCORE}で破り、{EV}から追い出した。\nツアーはこの新顔の話題で持ちきりだ。" },
};
static const NewsTpl NT_YOU_MARATHON[] = {
    { "{SETS}-set epic: {WIN} survives in the {MR} at {EV}", "{SETS}セットの死闘、{EV}の{MR}は{WIN}に軍配",
      "{YOU} and {B} fought for every point in the {MR} of {EV}. In the end it was {WIN}, {SCORE}.\nThe {COURT} crowd gave both players a standing ovation. \"My legs are gone,\" {WIN} admitted.",
      "{EV}の{MR}、{YOU}と{B}は 1 ポイントずつ激しく競り合い、最後は{WIN}が{SCORE}で制した。\n{COURT}の観客は二人に総立ちの拍手を送った。「もう脚が動かない」と{WIN}は苦笑いした。" },
    { "Marathon in {CITY}: {WIN} outlasts the other", "{CITY}のマラソンマッチ、粘り勝ちは{WIN}",
      "{SETS} sets, endless rallies, and one winner: {WIN} ({SCORE}).\n\"I don't think I can walk tomorrow,\" {YOU} joked after the {MR}.",
      "{SETS}セット、終わらないラリー。勝ったのは{WIN}（{SCORE}）。\n「明日は歩けないかも」と{MR}のあと{YOU}は冗談を言った。" },
    { "Thriller at {EV}: {YOU} and {B} go the distance", "{EV}で大熱戦、{YOU}と{B}がフルセット",
      "The {MR} between {YOU} and {B} went all the way. {WIN} won {SCORE}.\nThe organisers called it the match of the tournament.",
      "{YOU}と{B}の{MR}はフルセットにもつれ、{WIN}が{SCORE}で勝った。\n大会関係者は「今大会のベストマッチ」と評した。" },
};
static const NewsTpl NT_YOU_WSTREAK[] = {
    { "{YOU} on a roll: {N} wins in a row", "{YOU}、破竹の{N}連勝",
      "{YOU} has now won {N} matches in a row. Confidence is high and the ranking is moving (#{RA}).\n\"I am not thinking about the streak,\" {YOU} insisted. \"Only the next ball.\"",
      "{YOU}が{N}連勝。自信は深まり、ランキングも{RA}位まで来た。\n「連勝のことは考えていない。次の 1 球だけ」と{YOU}は話した。" },
};
static const NewsTpl NT_YOU_FIRSTWIN[] = {
    { "First tour win for {YOU}", "{YOU}、ツアー初勝利",
      "{YOU} has a first main-draw win on the tour, at {EV}.\n\"I will remember this one for the rest of my life,\" {YOU} said. Family and friends were in the stands.",
      "{YOU}が{EV}でツアー本戦の初勝利を挙げた。\n「この 1 勝は一生忘れない」と{YOU}。客席には家族や友人の姿があった。" },
};
static const NewsTpl NT_YOU_SLUMP[] = {
    { "{YOU} searching for answers after {N} early exits", "{YOU}、{N}大会続けて初戦敗退",
      "It has been a difficult stretch: {YOU} has lost the first match at {N} events in a row.\n\"I know the level is there. I need one win to start again,\" {YOU} said. The coach is planning extra practice weeks.",
      "苦しい時期が続く。{YOU}は{N}大会続けて初戦で敗れた。\n「力はあるはず。もう一度始めるための 1 勝がほしい」と{YOU}。コーチは練習の時間を増やすつもりだという。" },
};
static const NewsTpl NT_QRUN[] = {
    { "Qualifier {A} reaches the {MR} at {EV}", "予選上がりの{A}、{EV}で{MR}進出の快進撃",
      "{A} came through qualifying in {CITY} and has not stopped winning since. The run ends only at the {MR} stage or later.\n\"A week ago nobody here knew my name,\" {A} smiled.",
      "{CITY}で予選から勝ち上がった{A}が、本戦でも勝ち続けて{MR}まで進んだ。\n「1 週間前は誰も自分の名前を知らなかった」と{A}は笑顔を見せた。" },
};
#include "news_text.h"
#include "news_career.h"
static const NewsTpl *KindTpl(int k, int *n)
{
    #define T(a) *n = (int)(sizeof(a) / sizeof(a[0])); return a
    switch (k) {
        case NK_YOU_TITLE: T(NT_YOU_TITLE); case NK_YOU_RESULT: T(NT_YOU_RESULT); case NK_YOU_INJURY: T(NT_YOU_INJURY); case NK_YOU_RANK: T(NT_YOU_RANK);
        case NK_YOU_MILESTONE: T(NT_YOU_MILESTONE); case NK_CHAMP: T(NT_CHAMP); case NK_UPSET: T(NT_UPSET); case NK_INJURY: T(NT_INJURY);
        case NK_SCANDAL: T(NT_SCANDAL); case NK_OPINION: T(NT_OPINION); case NK_COACH: T(NT_COACH); case NK_SPONSOR: T(NT_SPONSOR);
        case NK_STREAK: T(NT_STREAK); case NK_PREVIEW: T(NT_PREVIEW); case NK_YOU_QUAL: T(NT_YOU_QUAL);
        case NK_YOU_TITLE_LOW: T(NT_YOU_TITLE_LOW); case NK_YOU_TITLE_TOP: T(NT_YOU_TITLE_TOP); case NK_YOU_RESULT_LOW: T(NT_YOU_RESULT_LOW); case NK_YOU_RESULT_TOP: T(NT_YOU_RESULT_TOP);
        case NK_OPINION_TOP: T(NT_OPINION_TOP); case NK_OPINION_LOW: T(NT_OPINION_LOW); case NK_ABOUTYOU_BAD: T(NT_ABOUTYOU_BAD);
        case NK_YOU_SMASH: T(NT_YOU_SMASH); case NK_YOU_SWAT: T(NT_YOU_SWAT); case NK_YOU_BOO: T(NT_YOU_BOO); case NK_YOU_WALKOFF: T(NT_YOU_WALKOFF);
        case NK_YOU_REPBAD: T(NT_YOU_REPBAD); case NK_YOU_REPGOOD: T(NT_YOU_REPGOOD); case NK_RIVAL_WIN: T(NT_RIVAL_WIN); case NK_RIVAL_LOSS: T(NT_RIVAL_LOSS); case NK_YOU_MWIN: T(NT_YOU_MWIN); case NK_YOU_MLOSS: T(NT_YOU_MLOSS);
        case NK_YOU_GIANT: T(NT_YOU_GIANT); case NK_GIANT: T(NT_GIANT); case NK_YOU_MARATHON: T(NT_YOU_MARATHON); case NK_YOU_WSTREAK: T(NT_YOU_WSTREAK);
        case NK_YOU_FIRSTWIN: T(NT_YOU_FIRSTWIN); case NK_YOU_SLUMP: T(NT_YOU_SLUMP); case NK_QRUN: T(NT_QRUN);
        case NK_PRE_FIRST: T(NT_PRE_FIRST); case NK_PRE_REVENGE: T(NT_PRE_REVENGE); case NK_PRE_LEAD: T(NT_PRE_LEAD); case NK_PRE_EVEN: T(NT_PRE_EVEN);
        case NK_PRE_FAV: T(NT_PRE_FAV); case NK_PRE_DOG: T(NT_PRE_DOG); case NK_PRE_FINAL: T(NT_PRE_FINAL);
        case NK_YOU_REVENGE: T(NT_YOU_REVENGE); case NK_YOU_COMEBACK: T(NT_YOU_COMEBACK); case NK_YOU_ROUT: T(NT_YOU_ROUT);
        case NK_YOU_UPSETLOSS: T(NT_YOU_UPSETLOSS); case NK_YOU_NEMESIS: T(NT_YOU_NEMESIS); case NK_EVENT_LIVE: T(NT_EVENT_LIVE);
        case NK_PRESS_HUMBLE: T(NT_PRESS_HUMBLE); case NK_PRESS_CONFIDENT: T(NT_PRESS_CONFIDENT); case NK_PRESS_TAUNT: T(NT_PRESS_TAUNT);
        case NK_PRESS_PRAISE: T(NT_PRESS_PRAISE); case NK_PRESS_COMPLAIN: T(NT_PRESS_COMPLAIN); case NK_PRESS_SHORT: T(NT_PRESS_SHORT);
        case NK_YOU_DEAL: T(NT_YOU_DEAL); case NK_YOU_DEALEND: T(NT_YOU_DEALEND); case NK_YOU_TEAM: T(NT_YOU_TEAM); case NK_YOU_BROKE: T(NT_YOU_BROKE);
        case NK_RETIRE: T(NT_RETIRE); case NK_ROOKIE: T(NT_ROOKIE); case NK_NEWYEAR: T(NT_NEWYEAR);
        case NK_YOU_MPSAVED: T(NT_YOU_MPSAVED); case NK_YOU_MPMISSED: T(NT_YOU_MPMISSED); case NK_YOU_BLOWN: T(NT_YOU_BLOWN); case NK_YOU_ROUTED: T(NT_YOU_ROUTED); case NK_YOU_RALLY: T(NT_YOU_RALLY);
        case NK_YOU_BPWASTED: T(NT_YOU_BPWASTED); case NK_YOU_BPSAVED: T(NT_YOU_BPSAVED); case NK_YOU_BAGEL: T(NT_YOU_BAGEL); case NK_YOU_BAGELED: T(NT_YOU_BAGELED);
        case NK_YOU_MPSAVEDMANY: T(NT_YOU_MPSAVEDMANY); case NK_YOU_MPMISSEDMANY: T(NT_YOU_MPMISSEDMANY);
        case NK_DESTINY_INTRO: T(NT_DESTINY_INTRO); case NK_DESTINY_TITLE: T(NT_DESTINY_TITLE); case NK_DESTINY_RANK: T(NT_DESTINY_RANK); case NK_DESTINY_PASS: T(NT_DESTINY_PASS);
        case NK_HOME_PREVIEW: T(NT_HOME_PREVIEW); case NK_HOME_GOOD: T(NT_HOME_GOOD); case NK_HOME_BAD: T(NT_HOME_BAD);
        case NK_YOU_RETURN: T(NT_YOU_RETURN); case NK_YOU_COMEBACKTITLE: T(NT_YOU_COMEBACKTITLE); case NK_RECORD_CHASE: T(NT_RECORD_CHASE); case NK_RECORD_BROKEN: T(NT_RECORD_BROKEN);
        case NK_AI_FIRSTTITLE: T(NT_AI_FIRSTTITLE); case NK_AI_NICKNAME: T(NT_AI_NICKNAME); case NK_AI_RIVALRY: T(NT_AI_RIVALRY);
        default: T(NT_ABOUTYOU);
    }
    #undef T
}
static const char *KindTag(int k)
{
    switch (k) {
        case NK_YOU_TITLE: case NK_YOU_RESULT: case NK_YOU_RANK: case NK_YOU_MILESTONE: case NK_YOU_QUAL:
        case NK_YOU_TITLE_LOW: case NK_YOU_TITLE_TOP: case NK_YOU_RESULT_LOW: case NK_YOU_RESULT_TOP: return TR("YOU", "あなた");
        case NK_YOU_SMASH: case NK_YOU_SWAT: case NK_YOU_WALKOFF: return TR("CONTROVERSY", "不祥事");
        case NK_YOU_BOO: return TR("CROWD", "観客");
        case NK_YOU_REPBAD: case NK_YOU_REPGOOD: return TR("REPUTATION", "評判");
        case NK_RIVAL_WIN: case NK_RIVAL_LOSS: return TR("RIVALRY", "因縁");
        case NK_YOU_MWIN: case NK_YOU_MLOSS: return TR("MATCH", "試合");
        case NK_YOU_GIANT: case NK_GIANT: return TR("GIANT KILLING", "大金星");
        case NK_YOU_MARATHON: return TR("EPIC", "激闘");
        case NK_YOU_WSTREAK: case NK_YOU_FIRSTWIN: return TR("YOU", "あなた");
        case NK_YOU_SLUMP: return TR("SLUMP", "不振");
        case NK_QRUN: return TR("CINDERELLA", "快進撃");
        case NK_PRE_FIRST: case NK_PRE_REVENGE: case NK_PRE_LEAD: case NK_PRE_EVEN: case NK_PRE_FAV: case NK_PRE_DOG: return TR("MATCH PREVIEW", "直前予想");
        case NK_PRE_FINAL: return TR("FINAL PREVIEW", "決勝展望");
        case NK_YOU_REVENGE: return TR("REVENGE", "リベンジ");
        case NK_YOU_COMEBACK: return TR("COMEBACK", "逆転");
        case NK_YOU_ROUT: return TR("ROUT", "圧勝");
        case NK_YOU_UPSETLOSS: return TR("SHOCK", "波乱");
        case NK_YOU_NEMESIS: return TR("NEMESIS", "天敵");
        case NK_EVENT_LIVE: return TR("LIVE", "途中経過");
        case NK_PRESS_HUMBLE: case NK_PRESS_CONFIDENT: case NK_PRESS_TAUNT: case NK_PRESS_PRAISE: case NK_PRESS_COMPLAIN: case NK_PRESS_SHORT: return TR("PRESS ROOM", "記者会見");
        case NK_YOU_DEAL: case NK_YOU_DEALEND: return TR("SPONSOR", "スポンサー");
        case NK_YOU_TEAM: return TR("TEAM", "チーム");
        case NK_YOU_BROKE: return TR("MONEY", "お金");
        case NK_RETIRE: return TR("RETIREMENT", "引退");
        case NK_ROOKIE: return TR("NEW FACE", "新人");
        case NK_NEWYEAR: return TR("NEW SEASON", "新シーズン");
        case NK_YOU_MPSAVED: case NK_YOU_MPSAVEDMANY: return TR("ESCAPE", "大逆転");
        case NK_YOU_MPMISSED: case NK_YOU_MPMISSEDMANY: return TR("HEARTBREAK", "痛恨");
        case NK_YOU_BLOWN: return TR("COMEBACK LOSS", "逆転負け");
        case NK_YOU_ROUTED: return TR("HEAVY DEFEAT", "完敗");
        case NK_YOU_RALLY: return TR("COMEBACK", "逆転");
        case NK_YOU_BPWASTED: return TR("MISSED CHANCES", "好機逸す");
        case NK_DESTINY_INTRO: case NK_DESTINY_TITLE: case NK_DESTINY_RANK: case NK_DESTINY_PASS: return TR("RIVAL", "同期のライバル");
        case NK_HOME_PREVIEW: case NK_HOME_GOOD: case NK_HOME_BAD: return TR("HOME", "地元");
        case NK_YOU_RETURN: case NK_YOU_COMEBACKTITLE: return TR("COMEBACK", "復活");
        case NK_RECORD_CHASE: case NK_RECORD_BROKEN: return TR("HISTORY", "歴代記録");
        case NK_AI_FIRSTTITLE: return TR("FIRST TITLE", "初優勝");
        case NK_AI_NICKNAME: return TR("STAR", "異名");
        case NK_AI_RIVALRY: return TR("RIVALRY", "名勝負");
        case NK_YOU_BPSAVED: return TR("ESCAPE", "粘り");
        case NK_YOU_BAGEL: return TR("BAGEL", "ベーグル");
        case NK_YOU_BAGELED: return TR("BAGELED", "0-6");
        case NK_OPINION_TOP: case NK_OPINION_LOW: case NK_ABOUTYOU_BAD: return TR("OPINION", "意見");
        case NK_YOU_INJURY: case NK_INJURY: return TR("INJURY", "けが");
        case NK_CHAMP: return TR("RESULT", "結果");
        case NK_UPSET: return TR("UPSET", "波乱");
        case NK_SCANDAL: return TR("CONTROVERSY", "不祥事");
        case NK_OPINION: case NK_ABOUTYOU: return TR("OPINION", "意見");
        case NK_COACH: return TR("COACH", "コーチ");
        case NK_SPONSOR: return TR("GEAR", "用具・契約");
        case NK_STREAK: return TR("FORM", "好調");
        default: return TR("PREVIEW", "展望");
    }
}
static Color KindColor(int k)
{
    switch (k) {
        case NK_YOU_TITLE: case NK_YOU_TITLE_LOW: case NK_YOU_TITLE_TOP: return UiHex(0xE8C24A);
        case NK_YOU_RESULT_LOW: case NK_YOU_RESULT_TOP: case NK_YOU_REPGOOD: return UiHex(0xC9F04A);
        case NK_YOU_SMASH: case NK_YOU_SWAT: case NK_YOU_WALKOFF: case NK_YOU_BOO: case NK_YOU_REPBAD: return UiHex(0xD9733B);
        case NK_OPINION_TOP: case NK_OPINION_LOW: case NK_ABOUTYOU_BAD: return UiHex(0x9CC0FF);
        case NK_RIVAL_WIN: case NK_RIVAL_LOSS: return UiHex(0xE86A9A);
        case NK_YOU_MWIN: return UiHex(0xC9F04A);
        case NK_YOU_MLOSS: return UiHex(0x8A97AB);
        case NK_YOU_GIANT: case NK_GIANT: return UiHex(0xFF5A5A);
        case NK_YOU_MARATHON: return UiHex(0xE8C24A);
        case NK_YOU_WSTREAK: case NK_YOU_FIRSTWIN: return UiHex(0xC9F04A);
        case NK_YOU_SLUMP: return UiHex(0x8A97AB);
        case NK_QRUN: return UiHex(0x7FD8C8);
        case NK_PRE_FIRST: case NK_PRE_REVENGE: case NK_PRE_LEAD: case NK_PRE_EVEN: case NK_PRE_FAV: case NK_PRE_DOG: return UiHex(0x7FB8FF);
        case NK_PRE_FINAL: return UiHex(0xE8C24A);
        case NK_YOU_REVENGE: return UiHex(0xE86A9A);
        case NK_YOU_COMEBACK: case NK_YOU_ROUT: return UiHex(0xC9F04A);
        case NK_YOU_UPSETLOSS: return UiHex(0xD9733B);
        case NK_YOU_NEMESIS: return UiHex(0x8A97AB);
        case NK_EVENT_LIVE: return UiHex(0x7FD8C8);
        case NK_PRESS_HUMBLE: case NK_PRESS_PRAISE: return UiHex(0xC9F04A);
        case NK_PRESS_CONFIDENT: return UiHex(0xE8C24A);
        case NK_PRESS_TAUNT: case NK_PRESS_COMPLAIN: case NK_YOU_DEALEND: case NK_YOU_BROKE: return UiHex(0xD9733B);
        case NK_PRESS_SHORT: return UiHex(0x8A97AB);
        case NK_YOU_DEAL: case NK_YOU_TEAM: return UiHex(0x9CC0FF);
        case NK_RETIRE: return UiHex(0xC4A8FF);
        case NK_ROOKIE: return UiHex(0x7FD8C8);
        case NK_NEWYEAR: return UiHex(0xE8C24A);
        case NK_YOU_MPSAVED: case NK_YOU_MPSAVEDMANY: return UiHex(0xE8C24A);
        case NK_YOU_MPMISSEDMANY: return UiHex(0xD9733B);
        case NK_YOU_RALLY: return UiHex(0xC9F04A);
        case NK_YOU_MPMISSED: case NK_YOU_BLOWN: return UiHex(0xD9733B);
        case NK_YOU_ROUTED: return UiHex(0x8A97AB);
        case NK_YOU_BPSAVED: case NK_YOU_BAGEL: return UiHex(0xC9F04A);
        case NK_YOU_BPWASTED: return UiHex(0xD9733B);
        case NK_DESTINY_INTRO: case NK_DESTINY_TITLE: case NK_DESTINY_RANK: case NK_DESTINY_PASS: return UiHex(0xE86A9A);
        case NK_HOME_PREVIEW: case NK_HOME_GOOD: return UiHex(0x7FD8C8);
        case NK_HOME_BAD: return UiHex(0x8A97AB);
        case NK_YOU_RETURN: case NK_YOU_COMEBACKTITLE: return UiHex(0xC9F04A);
        case NK_RECORD_CHASE: case NK_RECORD_BROKEN: return UiHex(0xE8C24A);
        case NK_AI_FIRSTTITLE: return UiHex(0x7FD8C8);
        case NK_AI_NICKNAME: return UiHex(0xC4A8FF);
        case NK_AI_RIVALRY: return UiHex(0xE86A9A);
        case NK_YOU_BAGELED: return UiHex(0x8A97AB);
        case NK_YOU_RESULT: case NK_YOU_RANK: case NK_YOU_MILESTONE: case NK_YOU_QUAL: return UiHex(0xC9F04A);
        case NK_YOU_INJURY: case NK_INJURY: return UiHex(0xF0907A);
        case NK_UPSET: case NK_SCANDAL: return UiHex(0xD9733B);
        case NK_OPINION: case NK_ABOUTYOU: return UiHex(0x9CC0FF);
        case NK_CHAMP: case NK_STREAK: return UiHex(0xE8EDF5);
        default: return UiHex(0x8A97AB);
    }
}
static unsigned NRand(unsigned *s) { *s = *s * 1103515245u + 12345u; return (*s >> 16) & 0x7fff; }
static int TitlesUpTo(int pi, int w) { int c = 0; for (int e = 0; e <= w && e < SEASON_EVENTS; e++) if (gSeason.champ[e] == pi) c++; return c; }
// 本戦の 1 試合ごとの記事（新しい試合から）。done：大会が終わった週（最後の試合は結果の記事があるので出さない）
static int ScoreSets(const char *sc) { int k = 0; for (const char *p = sc; *p; p++) if (*p == '-') k++; return k; }
static bool ScoreLastTB(const char *sc) { const char *l = strrchr(sc, ' '); l = l ? l + 1 : sc; return !strncmp(l, "7-6", 3) || !strncmp(l, "6-7", 3); }
// 1 試合の記事の種類：大物食い・激闘・ふつう
static int ScoreLoserGames(const char *sc) { int g = 0, a, b, u; for (const char *p = sc; *p; ) { if (sscanf(p, "%d-%d%n", &a, &b, &u) == 2) { g += b; p += u; } else p++; } return g; }
static bool ScoreFirstSetLost(const char *sc) { int a, b; return sscanf(sc, "%d-%d", &a, &b) == 2 && a < b; }   // 勝った方から見たスコアで、第 1 セットを落としていた
// 1 試合の記事の種類：状況で変える（大物食い・リベンジ・激闘・逆転・圧勝 / 格下に負け・天敵・激闘）
static int MatchKind(int w, int j)
{
    bool won = gSeason.mWon[w][j];
    int myr = gSeason.mMyRank[w][j], opr = gSeason.mOppRank[w][j], last = gSeason.mPrevLast[w][j];
    const char *sc = gSeason.mScore[w][j]; int ns = ScoreSets(sc);
    bool epic = ns >= 5 || (ns == 3 && SeasonSetsToWin(w) == 2 && ScoreLastTB(sc));
    int fl = gSeason.mFlow[w][j];   // 試合の流れ（1 相手のマッチポイントをしのいだ 2 自分のマッチポイントを逃した 4 大きく離された 8 大きく離した）
    int need = SeasonSetsToWin(w) > 0 ? SeasonSetsToWin(w) : 1;
    bool straight = ns == need;
    const unsigned char *bp = gSeason.mBP[w][j];   // ブレークポイント：自分の数・取った数、相手の数・取った数
    int bagelFor = 0, bagelAgainst = 0;            // 6-0 のセット（自分が取った・取られた）。タイブレークだけの試合は数えない
    if (gSeason.lengthMode != 2) { int a, b, u; for (const char *p = sc; *p; ) { if (sscanf(p, "%d-%d%n", &a, &b, &u) == 2) { if (a >= 6 && b == 0) bagelFor++; if (a == 0 && b >= 6) bagelAgainst++; p += u; } else p++; } }
    bool bpWasted = bp[0] >= 5 && bp[1] * 4 <= bp[0];   // 5 本以上あって、取れたのは 4 本に 1 本以下
    bool bpSaved  = bp[2] >= 5 && bp[3] * 4 <= bp[2];   // 相手のを 5 本以上、4 本に 3 本以上しのいだ
    if (won) {
        if (opr > 0 && opr <= 20 && myr - opr >= 25) return NK_YOU_GIANT;
        if (gSeason.mMP[w][j][1] >= 3) return NK_YOU_MPSAVEDMANY;   // マッチポイントを何度も（3 本以上）しのいだ
        if (fl & 1) return NK_YOU_MPSAVED;      // マッチポイントをしのいで勝った
        if (bagelFor) return NK_YOU_BAGEL;      // 6-0 のセット
        if (bpSaved) return NK_YOU_BPSAVED;     // ブレークポイントを何本もしのいだ
        if (last == 0) return NK_YOU_REVENGE;   // 前回負けた相手に勝った
        if (epic) return NK_YOU_MARATHON;
        if (ns >= 2 && ScoreFirstSetLost(sc)) return NK_YOU_COMEBACK;   // 1 セットダウンから
        if (fl & 4) return NK_YOU_RALLY;        // 大きく離されてから
        if (straight && ScoreLoserGames(sc) <= ns * 2) return NK_YOU_ROUT;   // ぼろ勝ち（1 セットごとに 2 ゲーム以下。タイブレークだけなら 2 点以下）
        return NK_YOU_MWIN;
    }
    if (gSeason.mMP[w][j][0] >= 3) return NK_YOU_MPMISSEDMANY;   // マッチポイントを何度も（3 本以上）しのがれた
    if (fl & 2) return NK_YOU_MPMISSED;          // マッチポイントを逃して負けた
    if (bagelAgainst) return NK_YOU_BAGELED;     // 0-6 のセットを取られた
    if (bpWasted) return NK_YOU_BPWASTED;        // ブレークポイントを何本も凌がれた
    if (myr > 0 && myr <= 40 && opr - myr >= 25) return NK_YOU_UPSETLOSS;
    {   // 自分から見たスコア（負け）：第 1 セットを取っていた・大きくリードしていた → 逆転負け。ほとんどゲームが取れなかった → 完敗
        int a, b, myG = 0, u; for (const char *p = sc; *p; ) { if (sscanf(p, "%d-%d%n", &a, &b, &u) == 2) { myG += a; p += u; } else p++; }
        bool firstWon = sscanf(sc, "%d-%d", &a, &b) == 2 && a > b && ns >= 2;
        if (firstWon || (fl & 8)) return NK_YOU_BLOWN;
        if (straight && myG <= ns * 2) return NK_YOU_ROUTED;
    }
    if (last == 0 && gSeason.mPrevL[w][j] >= 1) return NK_YOU_NEMESIS;   // 前回も負けた相手にまた負けた
    if (epic) return NK_YOU_MARATHON;
    return NK_YOU_MLOSS;
}
static int MatchItems(int w, NewsItem *out, int max, bool done)
{
    int n = 0, me = SeasonYou(), cnt = gSeason.nM[w] < 8 ? gSeason.nM[w] : 8;
    unsigned s = (gSeason.seed ? gSeason.seed : 12345u) ^ (unsigned)(w * 104729 + 4242);
    for (int j = cnt - 1; j >= 0 && n < max; j--) {
        int o = gSeason.mOpp[w][j];
        if (o < 0 || o >= gSeason.n) continue;
        int k = MatchKind(w, j), nt; KindTpl(k, &nt);
        bool plain = k == NK_YOU_MWIN || k == NK_YOU_MLOSS;
        bool rivalKind = plain || k == NK_YOU_REVENGE || k == NK_YOU_NEMESIS;
        if (done && plain && j == cnt - 1) continue;   // 終わった週の最後の試合は結果の記事がある（大物食い・激闘は別に出す）
        if (done && rivalKind && gSeason.rivalOpp[w] == o) continue;   // 因縁の試合は別の記事がある
        // 型：同じ週の試合は順に違う型になるように（週ごとに始まりをずらす）
        out[n++] = (NewsItem){ k, (int)(((s >> 16) + (unsigned)j) % (unsigned)nt), w, w, me, o, gSeason.mRound[w][j], j };
    }
    return n;
}
// 週 w の追加の記事：初勝利・連勝・スランプ・ほかの選手の大物食い・予選上がりの快進撃（大会が終わった週）
static bool Played(int r) { return r != SR_NONE && r != SR_SKIPPED && r != SR_INJURED && r != SR_PLAYING; }
static int WinsIn(int e) { int c = 0; for (int j = 0; j < gSeason.nM[e] && j < 8; j++) c += gSeason.mWon[e][j]; return c; }
static int ExtraItems(int w, NewsItem *out, int max)
{
    int n = 0, me = SeasonYou();
    unsigned s = (gSeason.seed ? gSeason.seed : 12345u) ^ (unsigned)(w * 6151 + 99);
    #define PUSHX(K, A, B, N, M) do { if (n < max) { int nt; KindTpl(K, &nt); s = s * 1103515245u + 12345u; out[n++] = (NewsItem){ K, (int)((s >> 16) % nt), w, w, A, B, N, M }; } } while (0)
    if (gSeason.giantW[w] >= 0 && gSeason.giantL[w] >= 0) PUSHX(NK_GIANT, gSeason.giantW[w], gSeason.giantL[w], gSeason.giantR[w], 0);
    if (gSeason.qrunP[w] >= 0 && gSeason.qrunP[w] != gSeason.champ[w]) PUSHX(NK_QRUN, gSeason.qrunP[w], -1, gSeason.qrunR[w], 0);
    // 初勝利：本戦の初めての勝ちがこの週
    int before = 0; for (int e = 0; e < w; e++) before += WinsIn(e);
    if (before == 0 && WinsIn(w) > 0) PUSHX(NK_YOU_FIRSTWIN, me, -1, 0, 0);
    // 連勝：5・10・15・20 を越えた週（予選の負けで止まる）
    int st = 0, stBefore = 0;
    for (int e = 0; e <= w; e++) {
        if (e == w) stBefore = st;
        if (gSeason.myRes[e] == SR_QUAL || gSeason.myRes[e] == SR_RETIRED) st = 0;
        for (int j = 0; j < gSeason.nM[e] && j < 8; j++) st = gSeason.mWon[e][j] ? st + 1 : 0;
    }
    for (int T = 5; T <= 20; T += 5) if (stBefore < T && st >= T) { PUSHX(NK_YOU_WSTREAK, me, -1, st, 0); break; }
    // スランプ：出た大会で 3 回（5 回）続けて本戦の勝ちなし
    if (Played(gSeason.myRes[w]) && WinsIn(w) == 0) {
        int c = 0;
        for (int e = w; e >= 0; e--) { if (!Played(gSeason.myRes[e])) continue; if (WinsIn(e) > 0) break; c++; }
        if (c == 3 || c == 5) PUSHX(NK_YOU_SLUMP, me, -1, c, 0);
    }
    #undef PUSHX
    return n;
}
// 試合のあとに出す見出し（組み合わせ表に出す）。なければ ""
const char *SeasonLatestMatchHeadline(void)
{
    static char head[256];
    int w = gSeason.week;
    if (w < 0 || w >= SEASON_EVENTS || gSeason.nM[w] == 0) return "";
    NewsItem it; if (MatchItems(w, &it, 1, false) != 1) return "";
    int nt; const NewsTpl *tp = KindTpl(it.kind, &nt);
    NewsFill(&it, gLang == LANG_JA ? tp[it.tpl % nt].hJa : tp[it.tpl % nt].hEn, head, sizeof(head));
    return head;
}
// 週 w のニュース（新しい順に並べる前の 1 週分）。out に足して、足した数を返す
static int WeekItems(int w, NewsItem *out, int max)
{
    int n = 0, me = SeasonYou();
    unsigned s = (gSeason.seed ? gSeason.seed : 12345u) ^ (unsigned)(w * 7919 + 17);
    #define PUSH(K, A, B, N, M) do { if (n < max) { int nt; KindTpl(K, &nt); out[n] = (NewsItem){ K, (int)(NRand(&s) % nt), w, w, A, B, N, M }; n++; } } while (0)
    int r = gSeason.myRes[w];
    int rkBefore = w > 0 ? gSeason.rankAfter[w - 1] : gSeason.rankStart;   // 大会の前の順位（期待の大きさで記事が変わる）
    bool low = rkBefore > 60, top = rkBefore > 0 && rkBefore <= 10;
    if (r == SR_WON) PUSH(low ? NK_YOU_TITLE_LOW : top ? NK_YOU_TITLE_TOP : NK_YOU_TITLE, me, me, gSeason.myPts[w], rkBefore);
    else if (r == SR_RETIRED) PUSH(NK_YOU_INJURY, me, -1, 0, 0);
    else if (r == SR_QUAL) PUSH(NK_YOU_QUAL, me, -1, gSeason.myPts[w], 0);
    else if (r != SR_NONE && r != SR_SKIPPED && r != SR_INJURED && r != SR_PLAYING) PUSH(low && r >= SR_ROUND0 + 1 ? NK_YOU_RESULT_LOW : top && r < SR_ROUND0 + 3 ? NK_YOU_RESULT_TOP : NK_YOU_RESULT, me, -1, gSeason.myPts[w], r);
    // コートでの態度
    if (gSeason.cWalk[w]) PUSH(NK_YOU_WALKOFF, me, -1, 0, 0);
    if (gSeason.cSmash[w]) PUSH(NK_YOU_SMASH, me, -1, gSeason.cSmash[w], gSeason.cPen[w]);
    if (gSeason.cSwat[w]) PUSH(NK_YOU_SWAT, me, -1, gSeason.cSwat[w], gSeason.cPen[w]);
    if (gSeason.cBoo[w] >= 2) PUSH(NK_YOU_BOO, me, -1, gSeason.cBoo[w], 0);
    {   // 評判の節目
        int rb = w > 0 ? gSeason.repAfter[w - 1] : 0, ra = gSeason.repAfter[w];
        if ((rb > -20 && ra <= -20) || (rb > -50 && ra <= -50)) PUSH(NK_YOU_REPBAD, me, -1, ra, 0);
        else if ((rb < 20 && ra >= 20) || (rb < 50 && ra >= 50)) PUSH(NK_YOU_REPGOOD, me, -1, ra, 0);
    }
    {   // 記者会見（目立つ答えから 2 本まで）・スポンサー・チーム
        int pc = 0;
        for (int j = (gSeason.nM[w] < 8 ? gSeason.nM[w] : 8) - 1; j >= 0 && pc < 2; j--) {
            int c = gSeason.press[w][j];
            if (c < 0 || c >= PC_COUNT) continue;
            if ((c == PC_HUMBLE || c == PC_PRAISE) && pc > 0) continue;
            PUSH(NK_PRESS_HUMBLE + c, me, gSeason.mOpp[w][j], gSeason.mRound[w][j], j); pc++;
        }
        if (gSeason.dealWeek == w && gSeason.dealEndWeek != w && gSeason.sponsor >= 0) PUSH(NK_YOU_DEAL, me, -1, gSeason.sponsor, 0);
        if (gSeason.dealEndWeek == w && gSeason.dealEnded >= 0) PUSH(NK_YOU_DEALEND, me, -1, gSeason.dealEnded, 0);
        if (gSeason.teamNews[w] & 4) PUSH(NK_YOU_BROKE, me, -1, 0, 0);
        else if (gSeason.teamNews[w] & 3) PUSH(NK_YOU_TEAM, me, -1, gSeason.teamNews[w] & 3, 0);
    }
    {   // 同期のライバル・地元・復帰・歴代記録
        int rv = gSeason.rival;
        if (rv >= 0 && rv < gSeason.n && gSeason.champ[w] == rv) PUSH(NK_DESTINY_TITLE, rv, me, TitlesUpTo(rv, w), 0);
        if (rv >= 0 && rv < gSeason.n && w > 0 && gSeason.rivalRankAfter[w - 1] > 0 && gSeason.rivalRankAfter[w] > 0) {
            int rb = gSeason.rivalRankAfter[w - 1], ra = gSeason.rivalRankAfter[w];
            static const int RM[4] = { 50, 20, 10, 1 };
            for (int q = 3; q >= 0; q--) if (rb > RM[q] && ra <= RM[q]) { PUSH(NK_DESTINY_RANK, rv, me, RM[q], 0); break; }
            int mb = gSeason.rankAfter[w - 1], ma = gSeason.rankAfter[w];
            if (mb > 0 && ma > 0) {
                if (mb > rb && ma < ra) { PUSH(NK_DESTINY_PASS, me, rv, ma, ra); out[n - 1].tpl = 0; }        // 自分が抜いた
                else if (mb < rb && ma > ra) { PUSH(NK_DESTINY_PASS, me, rv, ma, ra); out[n - 1].tpl = 1; }   // 抜かれた
            }
        }
        if (SeasonIsHome(w) && Played(r) && r != SR_QUAL) PUSH(r == SR_WON || WinsIn(w) >= 2 ? NK_HOME_GOOD : NK_HOME_BAD, me, -1, 0, 0);
        if (gSeason.returnWeek == w) PUSH(NK_YOU_RETURN, me, -1, 0, 0);
        if (r == SR_WON && gSeason.returnWeek >= 0 && w > gSeason.returnWeek - 1 && w - gSeason.returnWeek <= 5) PUSH(NK_YOU_COMEBACKTITLE, me, -1, 0, 0);
        int rc = gSeason.recNews[w];
        if (rc) { int rec = gSeason.recVal[w] / 16, left = gSeason.recVal[w] % 16; PUSH(rc >= 3 ? NK_RECORD_BROKEN : NK_RECORD_CHASE, me, -1, left, rec); out[n - 1].m = rec; out[n - 1].n = left; out[n - 1].tpl = 0; out[n - 1].b = (rc == 2 || rc == 4) ? -2 : -1; }
    }
    bool incident = gSeason.cWalk[w] || gSeason.cSmash[w] || gSeason.cSwat[w];
    if (gSeason.rivalOpp[w] >= 0) { int o = gSeason.rivalOpp[w]; PUSH(gSeason.rivalWon[w] ? NK_RIVAL_WIN : NK_RIVAL_LOSS, me, o, gSeason.h2h[o].w, gSeason.h2h[o].l); }
    if (gSeason.champ[w] >= 0 && gSeason.champ[w] != me) {
        if (gSeason.finalPair[w] >= 0 && gSeason.finalPair[w] < gSeason.nfp) PUSH(NK_AI_RIVALRY, gSeason.champ[w], gSeason.runner[w], gSeason.finalPair[w], 0);   // 決勝で何度も当たる 2 人
        else if (gSeason.aiFirst[w] == gSeason.champ[w]) PUSH(NK_AI_FIRSTTITLE, gSeason.champ[w], gSeason.runner[w], 1, 0);                                      // 初優勝
        else PUSH(NK_CHAMP, gSeason.champ[w], gSeason.runner[w], TitlesUpTo(gSeason.champ[w], w), 0);
    }
    if (gSeason.aiNick[w] >= 0 && gSeason.aiNick[w] < gSeason.n) PUSH(NK_AI_NICKNAME, gSeason.aiNick[w], -1, gSeason.pl[gSeason.aiNick[w]].cT, 0);   // 異名がついた
    if (gSeason.upset[w] >= 0 && gSeason.upset[w] != gSeason.giantL[w]) PUSH(NK_UPSET, gSeason.upset[w], -1, 0, 0);
    if (gSeason.injNews[w] >= 0) PUSH(NK_INJURY, gSeason.injNews[w], -1, 0, 0);
    int before = w > 0 ? gSeason.rankAfter[w - 1] : gSeason.rankStart, after = gSeason.rankAfter[w];
    static const int MS[] = { 1, 5, 10, 20, 50 };
    int ms = 0; for (int i = 0; i < 5; i++) if (after > 0 && after <= MS[i] && before > MS[i]) { ms = MS[i]; break; }
    if (ms) PUSH(NK_YOU_MILESTONE, me, -1, ms, 0);
    else if (after > 0 && before > 0 && before - after >= 5) PUSH(NK_YOU_RANK, me, -1, before - after, 0);
    // 話題（種から）：不祥事は架空の選手だけ、意見は上位の誰でも
    int ord[SEASON_POOL]; StrengthOrder(ord);   // 話題の選手は強さの順で選ぶ（ランキングが動いても、前の週の記事は変わらない）
    if (NRand(&s) % 100 < 30) {
        int cand[SEASON_POOL], nc = 0;
        for (int k = 0; k < gSeason.n && k < 80; k++) if (ord[k] != me) cand[nc++] = ord[k];   // 誰にでも起きる（選手の区別なし）
        if (nc) PUSH(NK_SCANDAL, cand[NRand(&s) % nc], -1, 0, 0);
    }
    if (NRand(&s) % 100 < 55) {   // 意見：話す選手の順位で中身が変わる（上位はツアーの顔として、下位は生活の話）
        int band = (int)(NRand(&s) % 100), k;
        if (band < 40) k = (int)(NRand(&s) % 10); else if (band < 75) k = 10 + (int)(NRand(&s) % 40); else k = 50 + (int)(NRand(&s) % (gSeason.n > 50 ? gSeason.n - 50 : 1));
        if (k >= gSeason.n) k = gSeason.n - 1;
        if (ord[k] == me) k = k > 0 ? k - 1 : 1;
        bool goodRun = r == SR_WON || (r >= SR_ROUND0 + 2 && r < 20);
        bool aboutYou = ((after > 0 && after <= 40 && goodRun) || incident || gSeason.repAfter[w] <= -20) && NRand(&s) % 100 < 65;
        if (aboutYou) PUSH(gSeason.repAfter[w] <= -20 || incident ? NK_ABOUTYOU_BAD : NK_ABOUTYOU, ord[k < 20 ? k : (int)(NRand(&s) % 20)], me, 0, 0);
        else PUSH(k < 10 ? NK_OPINION_TOP : k < 50 ? NK_OPINION : NK_OPINION_LOW, ord[k], -1, 0, 0);
    }
    if (NRand(&s) % 100 < 12) { int k = 5 + (int)(NRand(&s) % 40); if (ord[k] != me) PUSH(NK_COACH, ord[k], -1, 0, 0); }
    if (NRand(&s) % 100 < 12) { int k = (int)(NRand(&s) % 30); if (ord[k] != me) PUSH(NK_SPONSOR, ord[k], -1, 0, 0); }
    if (gSeason.champ[w] >= 0 && gSeason.champ[w] != me && TitlesUpTo(gSeason.champ[w], w) >= 3 && NRand(&s) % 100 < 70) PUSH(NK_STREAK, gSeason.champ[w], -1, TitlesUpTo(gSeason.champ[w], w), 0);
    #undef PUSH
    {   // 試合の記事・大物食いなどは、その週の結果の記事のすぐ後ろに並べる（話題の記事より上）
        NewsItem tmp[24]; int m = 0;
        m += MatchItems(w, tmp + m, 24 - m, true);
        m += ExtraItems(w, tmp + m, 24 - m);
        int at = n > 0 && out[0].a == me ? 1 : 0;
        if (m > max - n) m = max - n;
        if (m > 0) { memmove(out + at + m, out + at, (size_t)(n - at) * sizeof(NewsItem)); memcpy(out + at, tmp, (size_t)m * sizeof(NewsItem)); n += m; }
    }
    return n;
}
// 一覧（新しい順）：いちばん上に次の大会の展望
// 記事が「その週のいつ」の出来事か（大きいほど後）。大会の前 → 1 試合ずつ（記者会見は試合の直後）→ 大会の結果 → 順位・話題
static int ItemTime(const NewsItem *it)
{
    int k = it->kind, m = it->m >= 0 && it->m < 8 ? it->m : 0;
    if (IS_PRE(k)) return 950;                         // 次の試合の直前予想（いちばん新しい）
    switch (k) {
        case NK_EVENT_LIVE: return 940;
        case NK_NEWYEAR: case NK_ROOKIE: case NK_RETIRE: case NK_DESTINY_INTRO: return -10;   // 年の初め（その年のいちばん古い記事）
        case NK_PREVIEW: case NK_HOME_PREVIEW: return 5;
        case NK_INJURY: return 3;                       // ほかの選手の欠場（大会の前）
        case NK_YOU_DEAL: case NK_YOU_TEAM: return 2;   // 契約・チーム（大会の前に決める）
        case NK_YOU_RETURN: return 8;
        case NK_YOU_MWIN: case NK_YOU_MLOSS: case NK_YOU_GIANT: case NK_YOU_MARATHON: case NK_YOU_REVENGE: case NK_YOU_COMEBACK: case NK_YOU_ROUT:
        case NK_YOU_UPSETLOSS: case NK_YOU_NEMESIS: case NK_YOU_MPSAVED: case NK_YOU_MPMISSED: case NK_YOU_BLOWN: case NK_YOU_ROUTED: case NK_YOU_RALLY:
        case NK_YOU_BPWASTED: case NK_YOU_BPSAVED: case NK_YOU_BAGEL: case NK_YOU_BAGELED: case NK_YOU_MPSAVEDMANY: case NK_YOU_MPMISSEDMANY:
            return 100 + 10 * m;                        // 試合の順
        case NK_PRESS_HUMBLE: case NK_PRESS_CONFIDENT: case NK_PRESS_TAUNT: case NK_PRESS_PRAISE: case NK_PRESS_COMPLAIN: case NK_PRESS_SHORT:
            return 105 + 10 * m;                        // その試合の直後
        case NK_YOU_SMASH: case NK_YOU_SWAT: case NK_YOU_BOO: case NK_YOU_WALKOFF: return 190;   // 大会の中の態度
        case NK_YOU_TITLE: case NK_YOU_TITLE_LOW: case NK_YOU_TITLE_TOP: case NK_YOU_RESULT: case NK_YOU_RESULT_LOW: case NK_YOU_RESULT_TOP: case NK_YOU_QUAL: case NK_YOU_INJURY:
        case NK_CHAMP: case NK_AI_RIVALRY: case NK_AI_FIRSTTITLE: case NK_RIVAL_WIN: case NK_RIVAL_LOSS: case NK_UPSET: case NK_GIANT: case NK_QRUN:
        case NK_DESTINY_TITLE: case NK_HOME_GOOD: case NK_HOME_BAD: case NK_YOU_COMEBACKTITLE: case NK_RECORD_CHASE: case NK_RECORD_BROKEN:
            return 1000;                                // 大会の結果
        case NK_YOU_RANK: case NK_YOU_MILESTONE: case NK_DESTINY_RANK: case NK_DESTINY_PASS: case NK_AI_NICKNAME: case NK_YOU_WSTREAK: case NK_YOU_FIRSTWIN: case NK_YOU_SLUMP:
        case NK_YOU_REPBAD: case NK_YOU_REPGOOD: case NK_YOU_DEALEND: case NK_YOU_BROKE:
            return 1100;                                // 週の終わり：順位・評判・お金
        default: return 60;                             // 話題（意見・不祥事・コーチ・用具・好調）：週の途中の出来事として、大会の前の記事と試合の間に
    }
}
static int BuildNews(int ev, NewsItem *out, int max)
{
    int n = 0;
    int last = ev < SEASON_EVENTS ? ev : SEASON_EVENTS;
    {   // 次の試合の直前予想（大会の途中で、次の相手が決まっているとき）
        int nr; bool nrr; int no = NextMatch(&nr, &nrr);
        if (no >= 0 && n < max) {
            int k = PreKind(no, nr), nt; KindTpl(k, &nt);
            unsigned sd = (gSeason.seed ? gSeason.seed : 1u) ^ (unsigned)(ev * 31 + nr * 7 + no * 131);
            sd = sd * 1103515245u + 12345u;
            out[n++] = (NewsItem){ k, (int)((sd >> 16) % nt), ev, ev, SeasonYou(), no, nr, -1 };
        }
    }
    if (!gSeason.finished && ev < SEASON_EVENTS && SeasonIsHome(ev) && gSeason.nM[ev] == 0 && n < max) { int nt; KindTpl(NK_HOME_PREVIEW, &nt); out[n++] = (NewsItem){ NK_HOME_PREVIEW, 0, ev, ev, SeasonYou(), -1, 0, 0 }; }   // 地元の大会の前
    if (!gSeason.finished && ev < SEASON_EVENTS && gSeason.nM[ev] > 0) n += MatchItems(ev, out + n, max - n, false);   // 今の大会：ここまでの試合
    if (!gSeason.finished && ev < SEASON_EVENTS && n < max) {   // 展望（出る前）・途中経過（大会の途中）：優勝候補の 2 人
        int ord[SEASON_POOL]; RankOrder(ord);
        int me = SeasonYou(), a = -1, b = -1, kind = NK_PREVIEW, stage = 0;
        bool live = gSeason.inEvent && sTourKeep.event == ev;
        if (live) {   // 大会の途中：勝ち残っている選手から。もう決着がついていれば出さない（「どうせ〜が勝つ」は試合の前だけ）
            const Tournament *t = &sTourKeep;
            bool decided = t->playerOut || t->champion || (!t->rr && t->round >= t->rounds);
            if (!decided) {
                kind = NK_EVENT_LIVE; stage = t->rr ? 50 : t->round;
                int need = t->rr ? 0 : t->round, cnt = t->rr ? t->nEnt : t->size;
                for (int k = 0; k < gSeason.n && b < 0; k++) {
                    int pi = ord[k]; if (pi == me) continue;
                    for (int i = 0; i < cnt; i++) if (t->pool[i] == pi && TourEntrantWins(t, i) >= need) { if (a < 0) a = pi; else b = pi; break; }
                }
            }
        } else {   // 出場する前：けがで休む選手は外す。500 は上位があまり出ない
            int skipTop = EV[ev].tier == 2 ? 2 : 0;
            for (int k = 0; k < gSeason.n && b < 0; k++) {
                int pi = ord[k]; if (pi == me || gSeason.pl[pi].injUntil >= ev) continue;
                if (skipTop > 0) { skipTop--; continue; }
                if (a < 0) a = pi; else b = pi;
            }
        }
        if (a >= 0 && b >= 0) {
            int nt; KindTpl(kind, &nt);
            out[n++] = (NewsItem){ kind, (int)(((gSeason.seed ? gSeason.seed : 12345u) + ev * 3 + stage) % nt), ev, ev, a, b, kind == NK_EVENT_LIVE ? stage : 0, 0 };
        }
    }
    if (!gSeason.finished && ev < SEASON_EVENTS) {   // 今の大会の記者会見
        int pc = 0;
        for (int j = (gSeason.nM[ev] < 8 ? gSeason.nM[ev] : 8) - 1; j >= 0 && pc < 2 && n < max; j--) {
            int c = gSeason.press[ev][j]; if (c < 0 || c >= PC_COUNT) continue;
            int nt; KindTpl(NK_PRESS_HUMBLE + c, &nt);
            out[n++] = (NewsItem){ NK_PRESS_HUMBLE + c, (int)(((gSeason.seed ? gSeason.seed : 1u) + (unsigned)(ev * 5 + j)) % (unsigned)nt), ev, ev, SeasonYou(), gSeason.mOpp[ev][j], gSeason.mRound[ev][j], j };
            pc++;
        }
    }
    for (int w = last - 1; w >= 0 && n < max; w--) n += WeekItems(w, out + n, max - n);
    if (gSeason.year == 0 && gSeason.rival >= 0 && n < max) out[n++] = (NewsItem){ NK_DESTINY_INTRO, 0, 0, 0, SeasonYou(), gSeason.rival, 0, 0 };   // 同期のライバルの紹介（1 年目のいちばん古い記事）
    if (gSeason.year > 0) {   // 新しい年の始まり：開幕・新人・引退（いちばん古い記事として下に）
        unsigned sd = (gSeason.seed ? gSeason.seed : 3u) ^ 0xBEEFu;
        #define PUSHY(K, A, N) do { if (n < max) { int nt; KindTpl(K, &nt); sd = sd * 1103515245u + 12345u; out[n++] = (NewsItem){ K, (int)((sd >> 16) % (unsigned)nt), 0, 0, A, -1, N, 0 }; } } while (0)
        for (int i = 0; i < gSeason.nRookie && i < 2; i++) PUSHY(NK_ROOKIE, gSeason.rookie[i], 0);
        for (int i = 0; i < gSeason.nLeft && i < 3; i++) { PUSHY(NK_RETIRE, -1, i); if (gSeason.leftTitles[i] == 0) out[n - 1].tpl = 0; }   // 優勝のない選手は「昨季の優勝は 0 回」と書かない
        PUSHY(NK_NEWYEAR, SeasonYou(), gSeason.rankStart);
        #undef PUSHY
    }
    {   // 時系列に並べる（種類ごとにまとめない）：新しい週が上、同じ週の中も起きた順の新しいものが上
        for (int i = 1; i < n; i++) {   // 安定な挿入ソート（同じ時刻なら作った順のまま）
            NewsItem x = out[i]; int kx = ItemTime(&x), j = i - 1;
            while (j >= 0 && (out[j].week < x.week || (out[j].week == x.week && ItemTime(&out[j]) < kx))) { out[j + 1] = out[j]; j--; }
            out[j + 1] = x;
        }
    }
    return n;
}
// その選手が今までの記事であなたを批判したか（因縁の理由）
static int NewsCriticOf(int pi)
{
    NewsItem tmp[24];
    for (int w = 0; w < gSeason.week && w < SEASON_EVENTS; w++) {
        int n = WeekItems(w, tmp, 24);
        for (int i = 0; i < n; i++) if (tmp[i].kind == NK_ABOUTYOU_BAD && tmp[i].a == pi) return 1;
    }
    return 0;
}
// ---- 試合前・試合後の「生きた」情報：対戦成績・予想勝率・調子・コート別の成績 ----
// その記事の時点の対戦成績（自分から見た）。試合前の記事は今の成績、試合後の記事はその試合のあと
static void ItemH2H(const NewsItem *it, int *w, int *l)
{
    int o = it->b >= 0 && it->b < gSeason.n ? it->b : 0;
    *w = gSeason.h2h[o].w; *l = gSeason.h2h[o].l;
    if (IS_PRE(it->kind)) return;
    int wk = it->week, j = it->m;
    if (wk >= 0 && wk < SEASON_EVENTS && j >= 0 && j < gSeason.nM[wk] && gSeason.mPrevLast[wk][j] != -2) {
        *w = gSeason.mPrevW[wk][j] + (gSeason.mWon[wk][j] ? 1 : 0); *l = gSeason.mPrevL[wk][j] + (gSeason.mWon[wk][j] ? 0 : 1);
    }
}
// 予想勝率（自分）：順位の比・対戦成績・最近の調子から
static int PredPct(int opp)
{
    if (opp < 0 || opp >= gSeason.n) return 50;
    int me = SeasonYou();
    float mr = (float)SeasonRank(me), orr = (float)SeasonRank(opp);
    float p = 1.0f / (1.0f + powf(mr / orr, 1.1f));
    p += 0.04f * (gSeason.h2h[opp].w - gSeason.h2h[opp].l);
    int fl = (int)strlen(gSeason.form), fw = 0, fn = 0;
    for (int i = fl - 5 < 0 ? 0 : fl - 5; i < fl; i++) { fn++; if (gSeason.form[i] == 'W') fw++; }
    if (fn > 0) p += 0.03f * (fw - fn * 0.5f);
    if (p < 0.08f) p = 0.08f;
    if (p > 0.92f) p = 0.92f;
    return (int)(p * 100.0f + 0.5f);
}
// 次の試合（大会の途中で、次の相手が決まっているとき）。相手の番号を返す（なければ -1）
static int NextMatch(int *round, bool *rr)
{
    const Tournament *t = &sTourKeep;
    if (!gSeason.inEvent || t->event != gSeason.week || t->playerOut || t->champion || t->qualOpp >= 0) return -1;
    int o = TourOpponentPool(t);
    if (o < 0 || o >= gSeason.n || o == SeasonYou()) return -1;
    *round = t->rr ? 50 : t->round; *rr = t->rr;
    return o;
}
static int PreKind(int opp, int round)
{
    int me = SeasonYou(), w = gSeason.h2h[opp].w, l = gSeason.h2h[opp].l, mr = SeasonRank(me), orr = SeasonRank(opp);
    const Tournament *t = &sTourKeep;
    if (round < 50 && round == t->rounds - 1) return NK_PRE_FINAL;
    if (w + l > 0 && !gSeason.h2h[opp].lastWon) return NK_PRE_REVENGE;
    if (orr <= mr - 20 || (orr <= 10 && mr > orr + 10)) return NK_PRE_DOG;
    if (mr <= orr - 20) return NK_PRE_FAV;
    if (w > l) return NK_PRE_LEAD;
    if (w + l > 0) return NK_PRE_EVEN;
    return NK_PRE_FIRST;
}
int SeasonPredPct(int opp) { return PredPct(opp); }
// 組み合わせ表の 1 行：予想勝率・対戦成績
const char *SeasonPreMatchLine(int opp, int round, bool rr)
{
    (void)round; (void)rr;
    if (opp < 0 || opp >= gSeason.n || opp == SeasonYou()) return "";
    static char b[200]; int p = PredPct(opp), w = gSeason.h2h[opp].w, l = gSeason.h2h[opp].l;
    char nm[64]; snprintf(nm, sizeof(nm), "%s", SeasonPlayerName(opp));
    (void)w; (void)l;
    snprintf(b, sizeof(b), TR("Win chance  %s %d%% - %d%% %s   ・   Ranking #%d vs #%d", "予想勝率  %s %d%% - %d%% %s   ・   世界ランキング %d 位 対 %d 位"), SeasonYouName(), p, 100 - p, nm, SeasonRank(SeasonYou()), SeasonRank(opp));
    return b;
}
// 試合後の記事の最後に付ける「今の状況」（対戦成績・連勝・次の相手）
static void MatchContext(const NewsItem *it, char *out, int cap)
{
    out[0] = 0;
    int k = 0, wk = it->week, j = it->m, me = SeasonYou();
    if (wk < 0 || wk >= SEASON_EVENTS || j < 0 || j >= gSeason.nM[wk]) return;
    switch (it->kind) {   // 1 試合の記事だけ
        case NK_YOU_MWIN: case NK_YOU_MLOSS: case NK_YOU_GIANT: case NK_YOU_MARATHON: case NK_YOU_REVENGE: case NK_YOU_COMEBACK:
        case NK_YOU_ROUT: case NK_YOU_UPSETLOSS: case NK_YOU_NEMESIS: case NK_YOU_MPSAVED: case NK_YOU_MPMISSED: case NK_YOU_BLOWN: case NK_YOU_ROUTED: case NK_YOU_RALLY:
        case NK_YOU_BPWASTED: case NK_YOU_BPSAVED: case NK_YOU_BAGEL: case NK_YOU_BAGELED: case NK_YOU_MPSAVEDMANY: case NK_YOU_MPMISSEDMANY: break;
        default: return;
    }
    bool won = gSeason.mWon[wk][j];
    char you[64], opp[64]; snprintf(you, sizeof(you), "%s", SeasonYouName()); snprintf(opp, sizeof(opp), "%s", SeasonPlayerName(gSeason.mOpp[wk][j]));
    int w, l; ItemH2H(it, &w, &l);
    if (it->kind != NK_YOU_NEMESIS) {   // 対戦成績（天敵の記事は本文に書いてある）
        if (w + l >= 2) {
            if (w == l) k += snprintf(out + k, cap - k, TR("The head to head is now level at %d-%d. ", "これで対戦成績は %d 勝 %d 敗の五分。"), w, l);
            else if (gLang == LANG_JA) k += snprintf(out + k, cap - k, "これで対戦成績は%sの %d 勝 %d 敗。", you, w, l);
            else k += snprintf(out + k, cap - k, "Head to head: %s %d-%d. ", you, w, l);
        } else if (w + l == 1 && won) k += snprintf(out + k, cap - k, "%s", TR("A winning start in this match-up. ", "初対戦を制した。"));
    }
    if (won) {   // 連勝
        int st = 0;
        for (int e = 0; e <= wk; e++) {
            if (gSeason.myRes[e] == SR_QUAL || gSeason.myRes[e] == SR_RETIRED) st = 0;
            for (int q = 0; q < gSeason.nM[e] && q < 8 && !(e == wk && q > j); q++) st = gSeason.mWon[e][q] ? st + 1 : 0;
        }
        if (st >= 3 && k < cap - 80) k += snprintf(out + k, cap - k, TR("%s has now won %d in a row. ", "%sはこれで %d 連勝。"), you, st);
    }
    int nr; bool nrr;
    if (won && wk == gSeason.week && j == gSeason.nM[wk] - 1) {   // 大会の途中：次の相手
        int no = NextMatch(&nr, &nrr);
        if (no >= 0 && k < cap - 160) {
            NewsItem t = *it; t.n = nr; char rn[64]; NewsFill(&t, "{MR}", rn, sizeof(rn));
            k += snprintf(out + k, cap - k, TR("Next up in the %s: world #%d %s (win chance %d%%).", "次の%sでは世界 %d 位の%sと対戦する（予想勝率 %d%%）。"), rn, SeasonRank(no), SeasonPlayerName(no), PredPct(no));
        }
    }
    (void)me; (void)opp;
}
// 記事のスコア（勝った方から見た）
static const char *ItemScore(const NewsItem *it)
{
    int w = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0;
    if (it->kind == NK_GIANT) return gSeason.giantScore[w];
    if (it->kind == NK_CHAMP || it->kind == NK_STREAK || it->kind == NK_AI_RIVALRY) return gSeason.finalScore[w];
    if (it->m >= 0 && it->m < 8 && it->m < gSeason.nM[w]) return gSeason.mScore[w][it->m];
    return "";
}
// 自分から見たスコアに直す（"6-4 3-6" → "4-6 6-3"）
static void FlipScore(const char *in, char *out, int cap)
{
    int k = 0;
    for (const char *p = in; *p && k < cap - 8; ) {
        int a, b, used = 0;
        if (sscanf(p, "%d-%d%n", &a, &b, &used) == 2 && used > 0) { k += snprintf(out + k, cap - k, "%d-%d", b, a); p += used; }
        else out[k++] = *p++;
    }
    out[k] = 0;
}
// 記事の下に付けるスコア：自分の大会の記事は全試合、決勝・大物食いは 1 行
static void ScoreBox(const NewsItem *it, char *out, int cap)
{
    out[0] = 0;
    int w = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0, k = 0;
    switch (it->kind) {
        case NK_YOU_TITLE: case NK_YOU_TITLE_LOW: case NK_YOU_TITLE_TOP: case NK_YOU_RESULT: case NK_YOU_RESULT_LOW: case NK_YOU_RESULT_TOP:
        case NK_YOU_INJURY: case NK_RIVAL_WIN: case NK_RIVAL_LOSS: case NK_YOU_SMASH: case NK_YOU_SWAT: case NK_YOU_WALKOFF: {
            if (gSeason.nM[w] == 0) return;
            k += snprintf(out + k, cap - k, "%s", TR("RESULTS THIS WEEK", "今大会の成績"));
            for (int j = 0; j < gSeason.nM[w] && j < 8 && k < cap - 120; j++) {
                NewsItem t = *it; t.n = gSeason.mRound[w][j]; t.ev = w;
                char rn[64]; NewsFill(&t, "{MR}", rn, sizeof(rn));
                char my[40]; if (gSeason.mWon[w][j]) snprintf(my, sizeof(my), "%s", gSeason.mScore[w][j]); else FlipScore(gSeason.mScore[w][j], my, sizeof(my));
                k += snprintf(out + k, cap - k, "\n%s  %s  %s %s  (#%d)  %s", rn, gSeason.mWon[w][j] ? TR("W", "勝") : TR("L", "負"), TR("vs", "対"),
                              SeasonPlayerName(gSeason.mOpp[w][j]), gSeason.mOppRank[w][j], my);
            }
            return;
        }
        case NK_CHAMP: case NK_STREAK:
            if (gSeason.finalScore[w][0] && gSeason.champ[w] >= 0 && gSeason.runner[w] >= 0) {
                char a[64]; snprintf(a, sizeof(a), "%s", SeasonPlayerName(gSeason.champ[w]));
                snprintf(out, cap, "%s  %s  d.  %s  %s", TR("FINAL", "決勝"), a, SeasonPlayerName(gSeason.runner[w]), gSeason.finalScore[w]);
            }
            return;
        case NK_PRE_FIRST: case NK_PRE_REVENGE: case NK_PRE_LEAD: case NK_PRE_EVEN: case NK_PRE_FAV: case NK_PRE_DOG: case NK_PRE_FINAL: {
            int o = it->b, p = PredPct(o);
            char a[64]; snprintf(a, sizeof(a), "%s", SeasonYouName());
            k += snprintf(out + k, cap - k, TR("PREVIEW", "試合前のデータ"));
            k += snprintf(out + k, cap - k, TR("\nWin chance   %s %d%%  -  %d%% %s", "\n予想勝率   %s %d%%  -  %d%% %s"), a, p, 100 - p, SeasonPlayerName(o));
            k += snprintf(out + k, cap - k, TR("\nRanking   #%d  vs  #%d", "\n世界ランキング   %d 位  対  %d 位"), SeasonRank(SeasonYou()), SeasonRank(o));
            int w = gSeason.h2h[o].w, l = gSeason.h2h[o].l;
            if (w + l > 0) {
                int le = gSeason.h2h[o].lastEv;
                k += snprintf(out + k, cap - k, TR("\nHead to head   %d-%d   (last: %s, %s %s)", "\n対戦成績   %d 勝 %d 敗   （前回：%s、%s %s）"), w, l,
                              le >= 0 && le < SEASON_EVENTS ? EV[le].name : "-", gSeason.h2h[o].lastWon ? a : SeasonPlayerName(o), gSeason.h2h[o].lastScore);
            } else k += snprintf(out + k, cap - k, "%s", TR("\nHead to head   first meeting", "\n対戦成績   初対戦"));
            return;
        }
        case NK_GIANT: {
            NewsItem t = *it; char rn[64]; NewsFill(&t, "{MR}", rn, sizeof(rn));
            char a[64]; snprintf(a, sizeof(a), "%s", SeasonPlayerName(gSeason.giantW[w]));
            snprintf(out, cap, "%s  %s (#%d)  d.  %s (#%d)  %s", rn, a, gSeason.giantWr[w], SeasonPlayerName(gSeason.giantL[w]), gSeason.giantLr[w], gSeason.giantScore[w]);
            return;
        }
        default: return;
    }
}
// 型の {…} を置き換える
static void NewsFill(const NewsItem *it, const char *tpl, char *out, int cap)
{
    int k = 0;
    int nextEv = it->week + 1 < SEASON_EVENTS ? it->week + 1 : SEASON_EVENTS - 1;   // 記事の週の次の大会
    for (const char *p = tpl; *p && k < cap - 1; ) {
        if (*p == '{') {
            const char *e = strchr(p, '}');
            if (e) {
                char key[12] = { 0 }; int kl = (int)(e - p - 1); if (kl > 10) kl = 10; memcpy(key, p + 1, kl);
                const char *v = "";
                char tmp[256];
                int ev = it->ev >= 0 && it->ev < SEASON_EVENTS ? it->ev : 0;
                if (!strcmp(key, "A")) v = it->a >= 0 ? SeasonPlayerName(it->a) : "";
                else if (!strcmp(key, "B")) v = it->b >= 0 ? SeasonPlayerName(it->b) : "";
                else if (!strcmp(key, "YOU")) v = SeasonYouName();
                else if (!strcmp(key, "EV")) v = EV[ev].name;
                else if (!strcmp(key, "CITY")) {
                    if (gLang == LANG_JA) { const char *pj = EV[ev].placeJa, *cut = strstr(pj, "（"); int l = cut ? (int)(cut - pj) : (int)strlen(pj); if (l > 90) l = 90; memcpy(tmp, pj, l); tmp[l] = 0; }
                    else { snprintf(tmp, sizeof(tmp), "%s", SeasonEventCity(ev)); for (char *c = tmp + 1; *c; c++) *c = (char)(c[-1] == ' ' || c[-1] == '\'' ? *c : tolower((unsigned char)*c)); }
                    v = tmp;
                }
                else if (!strcmp(key, "COURT")) v = EV[ev].court;
                else if (!strcmp(key, "SURF")) v = SurfName(EV[ev].surface);
                else if (!strcmp(key, "NEXT")) v = EV[it->kind == NK_PREVIEW ? ev : nextEv].name;
                else if (!strcmp(key, "N")) { snprintf(tmp, sizeof(tmp), "%d", it->n); v = tmp; }
                else if (!strcmp(key, "M")) { snprintf(tmp, sizeof(tmp), "%d", it->m); v = tmp; }
                else if (!strcmp(key, "RA")) { snprintf(tmp, sizeof(tmp), "%d", it->a >= 0 ? ((it->kind <= NK_YOU_MILESTONE || it->kind == NK_YOU_QUAL || (it->kind >= NK_YOU_TITLE_LOW && it->kind <= NK_YOU_RESULT_TOP)) && it->week < SEASON_EVENTS && gSeason.rankAfter[it->week] > 0 ? gSeason.rankAfter[it->week] : SeasonRank(it->a)) : 0); v = tmp; }
                else if (!strcmp(key, "RB")) { snprintf(tmp, sizeof(tmp), "%d", (it->kind == NK_YOU_TITLE_LOW || it->kind == NK_YOU_TITLE_TOP) ? it->m : it->b >= 0 ? SeasonRank(it->b) : 0); v = tmp; }
                else if (!strcmp(key, "WHY")) {
                    int why = it->week >= 0 && it->week < SEASON_EVENTS ? gSeason.rivalWhy[it->week] : 0;
                    v = why == RV_CRITIC ? TR("This was the player who had criticised {YOU} in the press", "相手は記者会見で{YOU}を批判していた")
                      : why == RV_FINAL ? TR("The two had met in a final before", "二人は以前、決勝で対戦していた")
                      : why == RV_TAUNT ? TR("Words had been exchanged in the press room before this one", "この一戦の前には、記者会見での発言が火種になっていた")
                      : why == RV_DESTINY ? TR("The two started on tour in the same year", "2 人は同じ年にツアーに入った同期のライバルだ")
                      : why == RV_REVENGE ? TR("{B} had beaten {YOU} at their last meeting", "前回の対戦では{B}が{YOU}を破っていた")
                      : TR("It was another chapter of a growing rivalry", "今季何度も当たっているライバル同士の一戦だった");
                    char sub[200]; NewsItem cp = *it; NewsFill(&cp, v, sub, sizeof(sub)); snprintf(tmp, sizeof(tmp), "%s", sub); v = tmp;
                }
                else if (!strcmp(key, "PEN")) { if (it->m > 0) snprintf(tmp, sizeof(tmp), TR(" and %d point penalt%s", "と%d回のポイントペナルティー"), it->m, it->m > 1 ? "ies" : "y"); else snprintf(tmp, sizeof(tmp), "%s", TR("", "が出た")); v = tmp; }
                else if (!strcmp(key, "MR")) {   // 1 試合の記事：そのラウンド
                    if (it->n >= 50) snprintf(tmp, sizeof(tmp), "%s", TR("round robin", "ラウンドロビン"));
                    else { Tournament tt = { 0 }; tt.event = ev; tt.size = EV[ev].size; tt.rounds = EV[ev].tier == 3 ? 2 : tt.size == 32 ? 5 : tt.size == 16 ? 4 : 3;
                        const char *t = TourRoundNameT(&tt, it->n); int q = 0; for (; *t && q < 60; t++) if (!(gLang == LANG_JA && *t == ' ')) tmp[q++] = *t; tmp[q] = 0; }
                    v = tmp;
                }
                else if (!strcmp(key, "SCORE")) v = ItemScore(it);
                else if (!strcmp(key, "GAMESW")) { int g = ScoreLoserGames(ItemScore(it)); v = gSeason.lengthMode == 2 ? TR(g == 1 ? "point" : "points", "ポイント") : TR(g == 1 ? "game" : "games", "ゲーム"); }
                else if (!strcmp(key, "GAMES")) { snprintf(tmp, sizeof(tmp), "%d", ScoreLoserGames(ItemScore(it))); v = tmp; }
                else if (!strcmp(key, "PRED") || !strcmp(key, "OPCT")) { int p = PredPct(it->b >= 0 ? it->b : it->a); snprintf(tmp, sizeof(tmp), "%d", key[0] == 'P' ? p : 100 - p); v = tmp; }
                else if (!strcmp(key, "H2H")) { int w, l; ItemH2H(it, &w, &l); snprintf(tmp, sizeof(tmp), TR("%d-%d", "%d勝%d敗"), w, l); v = tmp; }
                else if (!strcmp(key, "H2HS")) {   // 対戦成績の文
                    int w, l; ItemH2H(it, &w, &l); char bn[64]; snprintf(bn, sizeof(bn), "%s", it->b >= 0 ? SeasonPlayerName(it->b) : "");
                    if (w + l == 0) snprintf(tmp, sizeof(tmp), "%s", TR("They have never met before.", "二人は初対戦。"));
                    else if (w > l) snprintf(tmp, sizeof(tmp), TR("%s leads the head to head %d-%d.", "対戦成績は%sの %d 勝 %d 敗。"), SeasonYouName(), w, l);
                    else if (w < l) snprintf(tmp, sizeof(tmp), TR("%s leads the head to head %d-%d.", "対戦成績は%sから見て %d 勝 %d 敗と、%sがリードしている。"), gLang == LANG_JA ? SeasonYouName() : bn, gLang == LANG_JA ? w : l, gLang == LANG_JA ? l : w, bn);
                    else snprintf(tmp, sizeof(tmp), TR("The head to head is level at %d-%d.", "対戦成績は %d 勝 %d 敗の五分。"), w, l);
                    v = tmp;
                }
                else if (!strcmp(key, "PREVS")) {   // 前回の対戦の文
                    int o = it->b >= 0 && it->b < gSeason.n ? it->b : 0, le = gSeason.h2h[o].lastEv, lr = gSeason.h2h[o].lastRound;
                    if (gSeason.h2h[o].w + gSeason.h2h[o].l == 0 || le < 0 || le >= SEASON_EVENTS) tmp[0] = 0;
                    else {
                        char rn[64]; NewsItem t2 = *it; t2.ev = le; t2.n = lr; if (lr < 0) snprintf(rn, sizeof(rn), "%s", TR("qualifying", "予選")); else NewsFill(&t2, "{MR}", rn, sizeof(rn));
                        char wn[64]; snprintf(wn, sizeof(wn), "%s", gSeason.h2h[o].lastWon ? SeasonYouName() : SeasonPlayerName(o));
                        snprintf(tmp, sizeof(tmp), TR("Last time, in the %s of %s, %s won %s.", "前回は%sの%sで対戦し、%sが%sで勝っている。"),
                                 gLang == LANG_JA ? EV[le].name : rn, gLang == LANG_JA ? rn : EV[le].name, wn, gSeason.h2h[o].lastScore);
                    }
                    v = tmp;
                }
                else if (!strcmp(key, "FORMS")) {   // 直近 5 試合
                    int fl = (int)strlen(gSeason.form), st = fl - 5 < 0 ? 0 : fl - 5, fw = 0; char mk[64] = { 0 }; int q = 0;
                    for (int i = st; i < fl; i++) {
                        if (i > st && gLang == LANG_JA) { memcpy(mk + q, "・", 3); q += 3; }
                        const char *m2 = gSeason.form[i] == 'W' ? TR("W", "勝") : TR("L", "負"); int ml = (int)strlen(m2); memcpy(mk + q, m2, ml); q += ml; if (gSeason.form[i] == 'W') fw++;
                    }
                    if (fl == 0) tmp[0] = 0;
                    else if (gLang == LANG_JA) snprintf(tmp, sizeof(tmp), "直近 %d 試合の%sは %d 勝 %d 敗（%s）。", fl - st, SeasonYouName(), fw, fl - st - fw, mk);
                    else snprintf(tmp, sizeof(tmp), "%s's last %d matches: %s (%d-%d).", SeasonYouName(), fl - st, mk, fw, fl - st - fw);
                    v = tmp;
                }
                else if (!strcmp(key, "SRECS")) {   // このコートでの今季の成績
                    int sf = EV[ev].surface, w = gSeason.surfW[sf], l = gSeason.surfL[sf];
                    if (w + l == 0) snprintf(tmp, sizeof(tmp), TR("It is %s's first %s-court match of the season.", "%sにとって今季初めての%sコートでの試合になる。"), SeasonYouName(), SurfName(sf));
                    else snprintf(tmp, sizeof(tmp), TR("On %s this season, %s is %d-%d.", "%sコートでの%sは今季 %d 勝 %d 敗。"), SurfName(sf), SeasonYouName(), w, l);
                    v = tmp;
                }
                else if (!strcmp(key, "PREDS")) {   // 予想勝率の文
                    int p = PredPct(it->b); char bn[64]; snprintf(bn, sizeof(bn), "%s", it->b >= 0 ? SeasonPlayerName(it->b) : "");
                    snprintf(tmp, sizeof(tmp), TR("Win chance by the numbers: %s %d%%, %s %d%%.", "データ上の勝率予想は%s %d%%、%s %d%%。"), SeasonYouName(), p, bn, 100 - p);
                    v = tmp;
                }
                else if (!strcmp(key, "OTITLES")) {   // 相手の今季の優勝
                    int o = it->b >= 0 && it->b < gSeason.n ? it->b : 0, tt = TitlesUpTo(o, gSeason.week - 1), r = SeasonRank(o);
                    char bn[64]; snprintf(bn, sizeof(bn), "%s", SeasonPlayerName(o));
                    if (tt > 0) snprintf(tmp, sizeof(tmp), TR("%s has won %d title%s this season.", "%sは今季すでに %d 度優勝している。"), bn, tt, tt > 1 ? "s" : "");
                    else if (r <= 10) snprintf(tmp, sizeof(tmp), TR("%s has no title yet this season, but is world #%d.", "%sは今季まだ優勝がないが、世界 %d 位の実力者だ。"), bn, r);
                    else snprintf(tmp, sizeof(tmp), TR("%s is still looking for a first title this season.", "%sは今季まだタイトルがない。"), bn);
                    v = tmp;
                }
                else if (!strcmp(key, "MYR") || !strcmp(key, "OPR")) {
                    bool my = key[0] == 'M'; int wk = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0, mm = it->m >= 0 && it->m < 8 ? it->m : 0;
                    int r = it->kind == NK_GIANT ? (my ? gSeason.giantWr[wk] : gSeason.giantLr[wk]) : IS_PRE(it->kind) ? SeasonRank(my ? SeasonYou() : (it->b >= 0 ? it->b : 0)) : (my ? gSeason.mMyRank[wk][mm] : gSeason.mOppRank[wk][mm]);
                    snprintf(tmp, sizeof(tmp), "%d", r); v = tmp;
                }
                else if (!strcmp(key, "WIN")) { int wk = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0, mm = it->m >= 0 && it->m < 8 ? it->m : 0; v = gSeason.mWon[wk][mm] ? SeasonYouName() : (it->b >= 0 ? SeasonPlayerName(it->b) : ""); snprintf(tmp, sizeof(tmp), "%s", v); v = tmp; }
                else if (!strcmp(key, "SETS")) { int wk = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0, mm = it->m >= 0 && it->m < 8 ? it->m : 0; snprintf(tmp, sizeof(tmp), "%d", ScoreSets(gSeason.mScore[wk][mm])); v = tmp; }
                else if (!strcmp(key, "GOAL")) { int rk = SeasonRank(SeasonYou()); v = rk > 50 ? TR("the top 50", "トップ50") : rk > 10 ? TR("the top 10", "トップ10") : rk > 1 ? TR("world No.1", "世界1位") : TR("staying No.1", "1位キープ"); }
                else if (!strcmp(key, "MYG") || !strcmp(key, "MYGW")) {   // 負けた試合で自分が取ったゲーム（タイブレークだけの試合は点）
                    const char *sc = ItemScore(it); int a, b, u, g = 0; for (const char *q = sc; *q; ) { if (sscanf(q, "%d-%d%n", &a, &b, &u) == 2) { g += a; q += u; } else q++; }
                    if (key[3] == 'W') v = gSeason.lengthMode == 2 ? TR(g == 1 ? "point" : "points", "ポイント") : TR(g == 1 ? "game" : "games", "ゲーム");
                    else { snprintf(tmp, sizeof(tmp), "%d", g); v = tmp; }
                }
                else if (!strcmp(key, "NICK")) { snprintf(tmp, sizeof(tmp), "%s", it->a >= 0 ? SeasonNickname(it->a) : ""); if (!tmp[0] && it->a >= 0) snprintf(tmp, sizeof(tmp), "%s", SeasonStyleName(gSeason.pl[it->a].style)); v = tmp; }
                else if (!strcmp(key, "STYLE")) { v = it->a >= 0 && it->a < gSeason.n ? SeasonStyleName(gSeason.pl[it->a].style) : ""; if (!v[0]) v = TR("player", "選手"); }
                else if (!strcmp(key, "FPM") || !strcmp(key, "FPH")) {   // 決勝で何度目か・決勝での対戦成績（a から見て）
                    int k2 = it->n >= 0 && it->n < gSeason.nfp ? it->n : 0;
                    int meet = gSeason.fpair[k2].meet, aw = gSeason.fpair[k2].aw, aWins = gSeason.fpair[k2].a == it->a ? aw : meet - aw;
                    if (key[2] == 'M') snprintf(tmp, sizeof(tmp), "%d", meet);
                    else { char an[64]; snprintf(an, sizeof(an), "%s", it->a >= 0 ? SeasonPlayerName(it->a) : ""); snprintf(tmp, sizeof(tmp), TR("%s %d-%d", "%sの %d 勝 %d 敗"), an, aWins, meet - aWins); }
                    v = tmp;
                }
                else if (!strcmp(key, "RIV")) v = gSeason.rival >= 0 ? SeasonPlayerName(gSeason.rival) : "-";
                else if (!strcmp(key, "RH2H")) { int r = gSeason.rival >= 0 ? gSeason.rival : 0; snprintf(tmp, sizeof(tmp), TR("%d-%d", "%d 勝 %d 敗（%s から見て）"), gSeason.h2h[r].w, gSeason.h2h[r].l, SeasonYouName()); v = tmp; }
                else if (!strcmp(key, "YAGE")) { snprintf(tmp, sizeof(tmp), "%d", gSeason.youAge - gSeason.year); v = tmp; }
                else if (!strcmp(key, "NAT")) v = SeasonNationName(gSeason.nation);
                else if (!strcmp(key, "RECW")) v = it->b == -2 ? TR("Grand Slam titles", "グランドスラム優勝") : TR("titles", "優勝");
                else if (!strcmp(key, "MPS") || !strcmp(key, "MPM")) {   // しのいだ相手のマッチポイント・逃した自分のマッチポイントの数
                    int wk = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0, mm = it->m >= 0 && it->m < 8 ? it->m : 0;
                    snprintf(tmp, sizeof(tmp), "%d", gSeason.mMP[wk][mm][key[2] == 'S' ? 1 : 0]); v = tmp;
                }
                else if (!strncmp(key, "BP", 2) || !strncmp(key, "OBP", 3) || !strncmp(key, "BAGEL", 5)) {   // ブレークポイント・ベーグルの数
                    int wk = it->week >= 0 && it->week < SEASON_EVENTS ? it->week : 0, mm = it->m >= 0 && it->m < 8 ? it->m : 0;
                    const unsigned char *bq = gSeason.mBP[wk][mm]; int val = 0;
                    if (!strcmp(key, "BPN")) val = bq[0]; else if (!strcmp(key, "BPW")) val = bq[1];
                    else if (!strcmp(key, "OBPN")) val = bq[2]; else if (!strcmp(key, "OBPW")) val = bq[3]; else if (!strcmp(key, "OBPS")) val = bq[2] - bq[3];
                    else {   // BAGELN：6-0 のセットの数（勝った記事は取った分、負けた記事は取られた分）。BAGELS：英語の複数形
                        int a, b, u; bool mine = it->kind == NK_YOU_BAGEL;
                        for (const char *q = gSeason.mScore[wk][mm]; *q; ) { if (sscanf(q, "%d-%d%n", &a, &b, &u) == 2) { if (mine ? (a >= 6 && b == 0) : (a == 0 && b >= 6)) val++; q += u; } else q++; }
                        if (!strcmp(key, "BAGELS")) { v = val == 1 ? "" : "s"; goto filled; }
                    }
                    snprintf(tmp, sizeof(tmp), "%d", val); v = tmp;
                    filled:;
                }
                else if (!strcmp(key, "SP")) v = SeasonSponsorName(it->n);
                else if (!strcmp(key, "GOALS")) { int sp = it->kind == NK_NEWYEAR ? -1 : it->n; snprintf(tmp, sizeof(tmp), "%s", sp >= 0 && sp < SP_COUNT ? SeasonGoalText(SP[sp].goal, SP[sp].target) : SeasonGoalText(gSeason.goalKind, gSeason.goalTarget)); v = tmp; }
                else if (!strcmp(key, "COACH")) { const char *c = (it->n & 2) ? TR("elite coach", "名コーチ") : (it->n & 1) ? TR("tour coach", "ツアーコーチ") : TR("physio", "トレーナー"); v = c; }
                else if (!strcmp(key, "LEFT")) v = it->n >= 0 && it->n < SEASON_LEAVERS ? gSeason.leftName[it->n] : "";
                else if (!strcmp(key, "LT")) { snprintf(tmp, sizeof(tmp), "%d", it->n >= 0 && it->n < SEASON_LEAVERS ? gSeason.leftTitles[it->n] : 0); v = tmp; }
                else if (!strcmp(key, "S")) v = (it->n >= 0 && it->n < SEASON_LEAVERS && gSeason.leftTitles[it->n] == 1) ? "" : "s";
                else if (!strcmp(key, "AGE")) { snprintf(tmp, sizeof(tmp), "%d", it->kind == NK_RETIRE ? (it->n >= 0 && it->n < SEASON_LEAVERS ? gSeason.leftAge[it->n] : 0) : (it->a >= 0 && it->a < gSeason.n ? gSeason.pl[it->a].age : 0)); v = tmp; }
                else if (!strcmp(key, "NO1")) v = gSeason.yNo1Name[0] ? gSeason.yNo1Name : "-";
                else if (!strcmp(key, "YEAR")) { snprintf(tmp, sizeof(tmp), "%d", SEASON_YEAR); v = tmp; }
                else if (!strcmp(key, "PREV")) { snprintf(tmp, sizeof(tmp), "%d", SEASON_YEAR - 1); v = tmp; }
                else if (!strcmp(key, "ROUND")) { const char *rt = ResText(ev); const char *rn = rt; static char rb[48]; snprintf(rb, sizeof(rb), "%s", RoundShort(ev)); v = rb; (void)rn; }
                int vl = (int)strlen(v); if (k + vl >= cap - 1) vl = cap - 1 - k;
                memcpy(out + k, v, vl); k += vl;
                p = e + 1;
                continue;
            }
        }
        out[k++] = *p++;
    }
    out[k] = 0;
}
// 折り返して描く（日本語は字ごと、英語は空白で）。描いた高さを返す
static float WrapText(UiFontId f, const char *t, float x, float y, float px, float maxW, float lineH, Color c, bool draw)
{
    char line[512]; int ll = 0, lastSp = -1; float yy = y;
    const char *p = t;
    while (*p) {
        if (*p == '\n') { line[ll] = 0; if (draw) UiText(f, line, x, yy, px, c, 0); yy += lineH * 1.5f; ll = 0; lastSp = -1; p++; continue; }
        int cl = ((unsigned char)*p < 0x80) ? 1 : ((unsigned char)*p < 0xE0) ? 2 : ((unsigned char)*p < 0xF0) ? 3 : 4;
        if (ll + cl >= (int)sizeof(line) - 1) break;
        memcpy(line + ll, p, cl); line[ll + cl] = 0;
        if (*p == ' ') lastSp = ll;
        if (UiTextW(f, line, px, 0) > maxW && ll > 0) {
            if (*p == ' ') {   // ちょうど空白ではみ出した：ここで切って、空白は飛ばす（前は残りの長さが -1 になり、memmove が壊れて止まっていた）
                line[ll] = 0; if (draw) UiText(f, line, x, yy, px, c, 0); yy += lineH; ll = 0; lastSp = -1; p++;
                continue;
            }
            if (cl == 1 && lastSp > 0 && lastSp < ll) {   // 英語：最後の空白で切る
                line[lastSp] = 0; if (draw) UiText(f, line, x, yy, px, c, 0); yy += lineH;
                int rest = ll - lastSp - 1; memmove(line, line + lastSp + 1, rest); ll = rest; lastSp = -1;
                continue;
            }
            line[ll] = 0; if (draw) UiText(f, line, x, yy, px, c, 0); yy += lineH; ll = 0; lastSp = -1;
            continue;
        }
        ll += cl; p += cl;
    }
    line[ll] = 0; if (ll && draw) UiText(f, line, x, yy, px, c, 0);
    return yy + (ll ? lineH : 0) - y;
}

// ---- ニュースの写真：ゲームの 3D で描いた絵（コート・コートの選手・記者会見）。記事を選んだら 1 回だけ描いて取っておく ----
enum { PH_COURT, PH_PLAYER, PH_PRESS };
#define PHOTO_W 880
#define PHOTO_H 300
static RenderTexture2D sPhotoRT;
static unsigned sPhotoKey = 0xffffffffu, sWantKey = 0xffffffffu;
static NewsItem sWantItem;
static int PhotoKind(const NewsItem *it)
{
    switch (it->kind) {
        case NK_OPINION: case NK_ABOUTYOU: case NK_SCANDAL: case NK_COACH: case NK_SPONSOR: case NK_YOU_QUAL:
        case NK_OPINION_TOP: case NK_OPINION_LOW: case NK_ABOUTYOU_BAD: case NK_YOU_REPBAD: case NK_YOU_REPGOOD: case NK_YOU_WALKOFF: return PH_PRESS;
        case NK_RIVAL_WIN: case NK_RIVAL_LOSS: case NK_YOU_MLOSS: return PH_COURT;
        case NK_YOU_MWIN: case NK_YOU_GIANT: case NK_GIANT: case NK_YOU_WSTREAK: case NK_YOU_FIRSTWIN: case NK_QRUN: return PH_PLAYER;
        case NK_YOU_SLUMP: return PH_PRESS;
        case NK_PRESS_HUMBLE: case NK_PRESS_CONFIDENT: case NK_PRESS_TAUNT: case NK_PRESS_PRAISE: case NK_PRESS_COMPLAIN: case NK_PRESS_SHORT:
        case NK_YOU_DEAL: case NK_YOU_DEALEND: case NK_YOU_TEAM: case NK_YOU_BROKE: return PH_PRESS;
        case NK_ROOKIE: case NK_YOU_MPSAVED: case NK_YOU_RALLY: case NK_YOU_BPSAVED: case NK_YOU_BAGEL: case NK_YOU_MPSAVEDMANY: return PH_PLAYER;
        case NK_YOU_MPMISSEDMANY: return PH_COURT;
        case NK_DESTINY_INTRO: case NK_HOME_PREVIEW: case NK_YOU_RETURN: return PH_PRESS;
        case NK_DESTINY_TITLE: case NK_DESTINY_RANK: case NK_HOME_GOOD: case NK_YOU_COMEBACKTITLE: case NK_RECORD_CHASE: case NK_RECORD_BROKEN: case NK_AI_FIRSTTITLE: case NK_AI_NICKNAME: return PH_PLAYER;
        case NK_AI_RIVALRY: return PH_COURT;
        case NK_YOU_MPMISSED: case NK_YOU_BLOWN: case NK_YOU_ROUTED: case NK_YOU_BPWASTED: case NK_YOU_BAGELED: return PH_COURT;
        case NK_PRE_FIRST: case NK_PRE_REVENGE: case NK_PRE_LEAD: case NK_PRE_EVEN: case NK_PRE_FAV: case NK_PRE_DOG: return PH_PRESS;
        case NK_PRE_FINAL: case NK_YOU_UPSETLOSS: case NK_YOU_NEMESIS: return PH_COURT;
        case NK_YOU_REVENGE: case NK_YOU_COMEBACK: case NK_YOU_ROUT: return PH_PLAYER;
        case NK_YOU_SMASH: case NK_YOU_SWAT: case NK_YOU_BOO: case NK_YOU_TITLE_LOW: case NK_YOU_TITLE_TOP: case NK_YOU_RESULT_LOW: case NK_YOU_RESULT_TOP: return PH_PLAYER;
        case NK_YOU_TITLE: case NK_STREAK: case NK_INJURY: case NK_YOU_INJURY: case NK_CHAMP: case NK_YOU_RESULT: return PH_PLAYER;
        default: return PH_COURT;
    }
}
static unsigned PhotoKey(const NewsItem *it) { return ((unsigned)(it->kind * 1000003 + it->week * 7919 + (it->a + 2) * 101 + (it->b + 2) * 31 + it->m * 13 + it->tpl) ^ (gLang == LANG_JA ? 0x55u : 0u)) + gSeason.seed * 2654435761u; }   // セーブの種も入れる（前のシーズンの写真を使わない）
// 選手の見た目を入れる（架空の選手は名前の種、自分は自分の見た目）。シャツの色を返す
static Color PhotoLook(SwingAnim *a, int pi)
{
    memset(a, 0, sizeof(*a)); a->swingT = -1.0f;
    int p = SeasonPlayerPersona(pi);
    if (p < 0) { gOppLookSeed = -1; ApplyLook(a, -1); return YouShirt(); }
    gOppLookSeed = p == 0 ? NameSeed(SeasonPlayerName(pi)) : -1;
    ApplyLook(a, p);
    return PersonaShirt(p);
}
static void RenderPhoto(const NewsItem *it)
{
    if (!sPhotoRT.id) { sPhotoRT = LoadRenderTexture(PHOTO_W, PHOTO_H); SetTextureFilter(sPhotoRT.texture, TEXTURE_FILTER_BILINEAR); }
    int ev = it->ev >= 0 && it->ev < SEASON_EVENTS ? it->ev : 0;
    SurfaceType keepS = gSurface; int keepC = gCourtEvent; bool keepW = gAllWhite; int keepSeed = gOppLookSeed;
    gSurface = (SurfaceType)EV[ev].surface; gCourtEvent = ev; gAllWhite = EV[ev].tier == 0 && EV[ev].surface == SURF_GRASS;
    int kind = PhotoKind(it);
    if (kind != PH_PRESS) CourtPrepare();   // 街の名前の絵（別のテクスチャに描くので、写真を描き始める前に）
    int pi = it->a >= 0 ? it->a : SeasonYou();
    SwingAnim a; Color shirt = PhotoLook(&a, pi);
    BeginTextureMode(sPhotoRT);
    if (kind == PH_PRESS) {   // 記者会見：大会名の入った背景の壁、机とマイク、選手
        ClearBackground(UiHex(0x14213A));
        const char *nm = EV[ev].name;
        for (int row = 0; row < 7; row++) for (int col = -1; col < 6; col++) {
            int x = col * 200 + (row % 2) * 100, y = row * 46 + 4;
            DrawText(nm, x, y, 14, Fade(WHITE, 0.35f));
            DrawText(SeasonEventCity(ev), x + 40, y + 20, 12, Fade(UiHex(0xC9F04A), 0.45f));
        }
        Camera3D cam = { 0 }; cam.position = (Vector3){ 0.35f, 1.42f, 2.3f }; cam.target = (Vector3){ 0, 1.28f, 0 }; cam.up = (Vector3){ 0, 1, 0 }; cam.fovy = 30; cam.projection = CAMERA_PERSPECTIVE;
        BeginMode3D(cam);
        a.celebKind = CELEB_PRESS; a.celebDur = 3.0f; a.celebT = 1.5f; a.holdBall = false;   // ラケットを持たず、手は机の上
        DrawFigure((Vector3){ 0, 0, -0.05f }, false, shirt, &a, 0.0f);   // カメラの方を向く（机で腰から下は隠れる）
        DrawCube((Vector3){ 0, 0.95f, 0.55f }, 2.6f, 0.06f, 0.7f, UiHex(0xE8EDF5));          // 机（白い布）
        DrawCube((Vector3){ 0, 0.47f, 0.89f }, 2.6f, 0.94f, 0.04f, UiHex(0x2F6FE0));         // 机の前の幕
        DrawCube((Vector3){ 0, 0.86f, 0.915f }, 2.6f, 0.05f, 0.02f, UiHex(0xC9F04A));        // 幕の線
        for (int m = -1; m <= 1; m++) {   // マイク
            Vector3 b = { m * 0.18f, 0.98f, 0.50f }, t2 = { m * 0.12f, 1.25f, 0.22f };
            DrawCylinderEx(b, t2, 0.012f, 0.012f, 6, DARKGRAY);
            DrawSphere(t2, 0.04f, m == 0 ? UiHex(0xC9F04A) : (Color){ 30, 30, 34, 255 });
        }
        EndMode3D();
        DrawRectangle(0, PHOTO_H - 30, PHOTO_W, 30, Fade(BLACK, 0.45f));
        DrawText(TR("PRESS CONFERENCE", "記者会見"), 14, PHOTO_H - 24, 16, Fade(WHITE, 0.9f));
    } else {
        ClearBackground((Color){ 120, 170, 220, 255 });
        Camera3D cam = { 0 }; cam.up = (Vector3){ 0, 1, 0 }; cam.projection = CAMERA_PERSPECTIVE;
        if (kind == PH_COURT) { cam.position = (Vector3){ 0, 9.5f, 25.0f }; cam.target = (Vector3){ 0, 0, -2.0f }; cam.fovy = 44; }
        else { cam.position = (Vector3){ 1.2f, 1.35f, -8.5f }; cam.target = (Vector3){ 0, 1.15f, -12.6f }; cam.fovy = 30; }
        {   // 試合ごとに写真を変える：カメラの位置・高さ・寄り
            unsigned v = (unsigned)(it->week * 7 + (it->m + 1) * 3 + it->tpl * 5 + it->kind);
            if (kind == PH_PLAYER) {
                static const float X[5] = { 1.2f, -1.1f, 0.4f, -0.4f, 1.8f };
                cam.position.x = X[v % 5]; cam.position.y = 1.15f + 0.25f * (float)((v / 5) % 3); cam.fovy = (v / 3) % 2 ? 26.0f : 31.0f;
            } else if (kind == PH_COURT) {
                static const float X[4] = { 0.0f, -6.0f, 5.0f, -3.0f };
                cam.position.x = X[v % 4]; cam.position.y = 8.0f + 2.0f * (float)((v / 4) % 2);
            }
        }
        bool trophyPic = kind == PH_PLAYER && (it->kind == NK_YOU_TITLE || it->kind == NK_CHAMP || it->kind == NK_YOU_TITLE_LOW || it->kind == NK_YOU_TITLE_TOP);
        if (trophyPic) { cam.position = (Vector3){ 0.5f, 1.2f, -10.2f }; cam.target = (Vector3){ 0, 2.2f, -12.6f }; cam.fovy = 38; }   // 下から見上げて、空を背にする   // 優勝：掲げたトロフィーまで入れる
        BeginMode3D(cam);
        DrawCourt();
        DrawStadium(cam.position, (Vector3){ 0, -10, 0 }, 0.4f, 1.0f, (Vector3){ 0, -10, 0 }, 99.0f);
        if (kind == PH_COURT) {
            SwingAnim b; Color sb = PhotoLook(&b, it->b >= 0 ? it->b : pi);
            DrawFigure((Vector3){ 0.8f, 0, 12.4f }, true, sb, &b, 0.0f);
            SwingAnim c; Color sc = PhotoLook(&c, pi);
            DrawFigure((Vector3){ -0.6f, 0, -12.6f }, false, sc, &c, 0.0f);
        } else {
            bool hurt = it->kind == NK_INJURY || it->kind == NK_YOU_INJURY;
            bool trophy = it->kind == NK_YOU_TITLE || it->kind == NK_CHAMP || it->kind == NK_YOU_TITLE_LOW || it->kind == NK_YOU_TITLE_TOP;
            a.celebKind = trophy ? CELEB_TROPHY : hurt ? CELEB_HANDS_HEAD : it->kind == NK_YOU_SMASH ? CELEB_THROW : it->kind == NK_YOU_SWAT ? CELEB_SWAT
                        : it->kind == NK_YOU_BOO ? CELEB_EAR : it->kind == NK_YOU_RESULT_TOP ? CELEB_SHRUG : CELEB_FIST;
            {   // 勝った試合の写真：喜び方を試合ごとに変える
                static const int WIN[8] = { CELEB_FIST, CELEB_VAMOS, CELEB_ROAR, CELEB_COMEON, CELEB_RACKET_UP, CELEB_RACKET_POINT, CELEB_JUMP_FIST, CELEB_ARMS_UP };
                unsigned v = (unsigned)(it->week * 5 + (it->m + 1) * 3 + it->tpl);
                if (it->kind == NK_YOU_MWIN || it->kind == NK_YOU_REVENGE || it->kind == NK_YOU_COMEBACK || it->kind == NK_YOU_ROUT || it->kind == NK_YOU_GIANT
                    || it->kind == NK_YOU_WSTREAK || it->kind == NK_YOU_FIRSTWIN) a.celebKind = WIN[v % 8];
            }
            a.celebDur = 3.0f; a.celebT = it->kind == NK_YOU_SMASH ? 0.6f : 1.6f;
            if (it->kind == NK_YOU_SMASH) a.broken = 1.0f;   // 折れたラケット
            DrawFigure((Vector3){ 0, 0, -12.6f }, false, shirt, &a, 0.0f);
            if (trophy) {   // その大会のトロフィー（表彰の場面と同じ持ち方）
                float sc = a.scale > 0.0f ? a.scale : 1.0f, e = a.celebDur - a.celebT, hy = (2.02f + 0.06f * sinf(e * 1.6f)) * sc;
                float th = EventTrophyHeight(ev, gSeason.women);
                Vector3 base = { 0, hy + 0.03f - 0.30f * th, -12.6f + 0.06f * sc };
                if (EventTrophyDish(ev, gSeason.women)) base.y = hy - 0.5f * th;
                DrawEventTrophy(ev, gSeason.women, base, 0.5f);
            }
        }
        EndMode3D();
    }
    EndTextureMode();
    gSurface = keepS; gCourtEvent = keepC; gAllWhite = keepW; gOppLookSeed = keepSeed;
    sPhotoKey = PhotoKey(it);
}
void SeasonPhotoPrepare(void) { if (sWantKey != sPhotoKey && sWantKey != 0xffffffffu) RenderPhoto(&sWantItem); }   // 描く前に呼ぶ（記事を選んだ次の画面で写真を作る）
static float DrawPhoto(const NewsItem *it, float x, float y, float w, float h)
{
    unsigned k = PhotoKey(it);
    sWantKey = k; sWantItem = *it;
    if (sPhotoKey == k && sPhotoRT.id) {   // 絵の真ん中を切り取って、決めた高さに収める
        float sh = PHOTO_W * h / w; if (sh > PHOTO_H) sh = PHOTO_H;
        Rectangle src = { 0, (PHOTO_H - sh) * 0.5f, (float)PHOTO_W, -sh };
        Rectangle dst = { gUi.ox + x * gUi.s, gUi.oy + y * gUi.s, w * gUi.s, h * gUi.s };
        DrawTexturePro(sPhotoRT.texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else UiRound(x, y, w, h, 8, UiHex(0x16233A));
    return h;
}

// ---- 記事のコメント（読者の声）：記事の種類・あなたの評判・順位で選ぶ ----
#include "news_comments.h"
static const char *HANDLES[] = { "tennis_fan92", "baseline_kid", "lob_queen", "ace_master", "clay_lover", "netrusher", "topspin_tom", "slice_and_dice",
                                 "deuce_again", "ballkid_88", "grasscourt_g", "rally_mama", "courtside_ken", "second_serve", "love_all", "break_point",
                                 "volley_vibes", "tiebreak_tina", "string_theory", "sweetspot_fan", "umpire_watch", "dropshot_dan", "hardcourt_hana", "night_session" };
typedef struct { const char *handle; char text[200]; int likes; } NewsComment;
static int NewsComments(const NewsItem *it, NewsComment *out, int max, unsigned *shared)
{
    unsigned s = (gSeason.seed ? gSeason.seed : 7u) ^ PhotoKey(it) ^ 0xC0FFEEu;
    int cats[6], nc = 0;
    bool you = it->a == SeasonYou();
    bool bad = gSeason.rep <= -20 || (it->week >= 0 && it->week < SEASON_EVENTS && (gSeason.cSmash[it->week] || gSeason.cSwat[it->week] || gSeason.cWalk[it->week]));
    switch (it->kind) {
        case NK_EVENT_LIVE: cats[nc++] = CM_LIVE; cats[nc++] = CM_LIVE; cats[nc++] = gSeason.rep <= -20 ? CM_YOUBAD : CM_LIVE; break;   // 大会の途中：結果が出る前の話だけ
        case NK_PREVIEW: cats[nc++] = CM_FAV; cats[nc++] = CM_FAV; cats[nc++] = gSeason.rep <= -20 ? CM_YOUBAD : CM_PREYOU; break;   // 展望：大会の前の予想と、あなたへの期待
        case NK_YOU_MWIN: cats[nc++] = CM_MWIN; cats[nc++] = bad ? CM_YOUBAD : CM_MWIN; cats[nc++] = CM_YOUGOOD; break;
        case NK_YOU_MLOSS: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOULOSS; cats[nc++] = bad ? CM_YOUBAD : CM_YOULOSS; break;
        case NK_AI_FIRSTTITLE: case NK_AI_NICKNAME: cats[nc++] = CM_CHAMP; cats[nc++] = CM_LOWHOPE; cats[nc++] = CM_CHAMP; break;
        case NK_AI_RIVALRY: cats[nc++] = CM_RIVAL; cats[nc++] = CM_CHAMP; cats[nc++] = CM_RIVAL; break;
        case NK_CHAMP: case NK_STREAK: cats[nc++] = CM_CHAMP; cats[nc++] = CM_CHAMP; cats[nc++] = CM_CHAMP; break;
        case NK_UPSET: cats[nc++] = CM_UPSET; cats[nc++] = CM_UPSET; cats[nc++] = CM_UPSET; break;
        case NK_INJURY: case NK_YOU_INJURY: cats[nc++] = CM_INJ; cats[nc++] = CM_INJ; cats[nc++] = CM_INJ; break;
        case NK_SCANDAL: cats[nc++] = CM_OTHERBAD; cats[nc++] = CM_OTHERBAD; cats[nc++] = CM_OTHERBAD; break;
        case NK_OPINION: case NK_OPINION_TOP: cats[nc++] = CM_OPIN; cats[nc++] = CM_OPIN; cats[nc++] = CM_OPIN; break;
        case NK_OPINION_LOW: cats[nc++] = CM_LOWHOPE; cats[nc++] = CM_OPIN; cats[nc++] = CM_LOWHOPE; break;
        case NK_COACH: case NK_SPONSOR: case NK_YOU_DEAL: case NK_YOU_TEAM: cats[nc++] = CM_GEAR; cats[nc++] = CM_GEAR; cats[nc++] = CM_OPIN; break;
        case NK_PRESS_TAUNT: case NK_PRESS_COMPLAIN: case NK_PRESS_SHORT: case NK_PRESS_CONFIDENT: case NK_YOU_DEALEND:
            cats[nc++] = CM_YOUBAD; cats[nc++] = CM_YOUDEFEND; cats[nc++] = CM_YOUBAD; break;
        case NK_PRESS_HUMBLE: case NK_PRESS_PRAISE: cats[nc++] = CM_YOUGOOD; cats[nc++] = CM_YOUGOOD; cats[nc++] = bad ? CM_YOUBAD : CM_YOUGOOD; break;
        case NK_YOU_BROKE: cats[nc++] = CM_LOWHOPE; cats[nc++] = CM_YOULOSS; cats[nc++] = CM_LOWHOPE; break;
        case NK_RETIRE: case NK_ROOKIE: case NK_NEWYEAR: cats[nc++] = CM_OPIN; cats[nc++] = CM_OPIN; cats[nc++] = CM_OPIN; break;
        case NK_YOU_BAGEL: cats[nc++] = CM_ROUT; cats[nc++] = CM_ROUT; cats[nc++] = bad ? CM_YOUBAD : CM_MWIN; break;
        case NK_YOU_BAGELED: case NK_YOU_BPWASTED: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOULOSS; cats[nc++] = bad ? CM_YOUBAD : CM_UPSETLOSS; break;
        case NK_DESTINY_INTRO: case NK_DESTINY_TITLE: case NK_DESTINY_RANK: case NK_DESTINY_PASS: cats[nc++] = CM_RIVAL; cats[nc++] = CM_RIVAL; cats[nc++] = CM_OPIN; break;
        case NK_HOME_PREVIEW: cats[nc++] = CM_PREYOU; cats[nc++] = CM_PREYOU; cats[nc++] = bad ? CM_YOUBAD : CM_YOUGOOD; break;
        case NK_HOME_BAD: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOULOSS; cats[nc++] = bad ? CM_YOUBAD : CM_YOUDEFEND; break;
        case NK_RECORD_CHASE: case NK_RECORD_BROKEN: case NK_YOU_COMEBACKTITLE: cats[nc++] = CM_YOUTITLE; cats[nc++] = CM_YOUGOOD; cats[nc++] = bad ? CM_YOUBAD : CM_YOUTITLE; break;
        case NK_YOU_MPMISSEDMANY: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_UPSETLOSS; cats[nc++] = CM_YOULOSS; break;
        case NK_YOU_MPSAVED: case NK_YOU_RALLY: case NK_YOU_BPSAVED: case NK_YOU_MPSAVEDMANY: cats[nc++] = CM_COMEBACK; cats[nc++] = CM_COMEBACK; cats[nc++] = bad ? CM_YOUBAD : CM_YOUGOOD; break;
        case NK_YOU_MPMISSED: case NK_YOU_BLOWN: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_UPSETLOSS; cats[nc++] = bad ? CM_YOUBAD : CM_YOULOSS; break;
        case NK_YOU_ROUTED: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOULOSS; cats[nc++] = bad ? CM_YOUBAD : CM_UPSETLOSS; break;
        case NK_PRE_FIRST: case NK_PRE_REVENGE: case NK_PRE_LEAD: case NK_PRE_EVEN: case NK_PRE_FAV: case NK_PRE_DOG: case NK_PRE_FINAL: {
            int p = PredPct(it->b), base = p >= 58 ? CM_PREFAV : p <= 42 ? CM_PREDOG : CM_PREYOU;
            int k2 = it->kind;
            if (k2 == NK_PRE_FINAL) { cats[nc++] = CM_PREFINAL; cats[nc++] = CM_PREFINAL; cats[nc++] = base; }
            else if (k2 == NK_PRE_REVENGE || k2 == NK_PRE_LEAD || k2 == NK_PRE_EVEN) { cats[nc++] = CM_PREH2H; cats[nc++] = base; cats[nc++] = CM_PREH2H; }
            else { cats[nc++] = base; cats[nc++] = CM_PREYOU; cats[nc++] = base; }
            if (gSeason.rep <= -20) cats[nc - 1] = CM_YOUBAD;
            break;
        }
        case NK_YOU_TITLE: case NK_YOU_TITLE_LOW: case NK_YOU_TITLE_TOP:
            cats[nc++] = CM_YOUTITLE; cats[nc++] = bad ? CM_YOUBAD : CM_YOUTITLE; cats[nc++] = bad ? CM_YOUDEFEND : CM_YOUGOOD; break;
        case NK_YOU_REVENGE: cats[nc++] = CM_REVENGE; cats[nc++] = CM_REVENGE; cats[nc++] = bad ? CM_YOUBAD : CM_MWIN; break;
        case NK_YOU_COMEBACK: cats[nc++] = CM_COMEBACK; cats[nc++] = CM_COMEBACK; cats[nc++] = bad ? CM_YOUBAD : CM_YOUGOOD; break;
        case NK_YOU_ROUT: cats[nc++] = CM_ROUT; cats[nc++] = CM_ROUT; cats[nc++] = CM_MWIN; break;
        case NK_YOU_UPSETLOSS: cats[nc++] = CM_UPSETLOSS; cats[nc++] = CM_UPSETLOSS; cats[nc++] = bad ? CM_YOUBAD : CM_YOULOSS; break;
        case NK_YOU_NEMESIS: cats[nc++] = CM_NEMESIS; cats[nc++] = CM_NEMESIS; cats[nc++] = CM_YOULOSS; break;
        case NK_YOU_GIANT: case NK_GIANT: cats[nc++] = CM_GIANT; cats[nc++] = CM_GIANT; cats[nc++] = it->kind == NK_YOU_GIANT ? CM_YOUGOOD : CM_UPSET; break;
        case NK_YOU_SLUMP: cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOULOSS; break;
        case NK_QRUN: cats[nc++] = CM_LOWHOPE; cats[nc++] = CM_UPSET; cats[nc++] = CM_LOWHOPE; break;
        case NK_YOU_MARATHON: cats[nc++] = CM_YOUGOOD; cats[nc++] = CM_YOULOSS; cats[nc++] = CM_YOUGOOD; break;
        case NK_RIVAL_WIN: case NK_RIVAL_LOSS: cats[nc++] = CM_RIVAL; cats[nc++] = CM_RIVAL; cats[nc++] = bad ? CM_YOUBAD : it->kind == NK_RIVAL_WIN ? CM_YOUGOOD : CM_YOULOSS; break;
        case NK_YOU_SMASH: case NK_YOU_SWAT: case NK_YOU_BOO: case NK_YOU_WALKOFF: case NK_YOU_REPBAD: case NK_ABOUTYOU_BAD:
            cats[nc++] = CM_YOUBAD; cats[nc++] = CM_YOUBAD; cats[nc++] = CM_YOUDEFEND; cats[nc++] = CM_YOUBAD; break;
        case NK_YOU_RESULT_TOP: case NK_YOU_QUAL: case NK_YOU_RESULT:
            cats[nc++] = CM_YOULOSS; cats[nc++] = bad ? CM_YOUBAD : CM_YOUGOOD; cats[nc++] = CM_YOULOSS; break;
        default:   // あなたの優勝・上昇・人気・あなたへの評価
            cats[nc++] = bad ? CM_YOUBAD : CM_YOUGOOD; cats[nc++] = CM_YOUGOOD; cats[nc++] = bad ? CM_YOUDEFEND : CM_YOUGOOD; break;
    }
    (void)you;
    //   shared：近くの記事で出したコメント（同じコメントが並ばないように、一覧の古い方から順に使った分を覚えておく）
    int n = 0; unsigned own[CM_COUNT] = { 0 }; unsigned *usedMask = shared ? shared : own; int usedH = 0;
    for (int i = 0; i < nc && n < max; i++) {
        int c = cats[i], k;
        unsigned full = CM_N[c] >= 32 ? 0xffffffffu : ((1u << CM_N[c]) - 1u);
        if ((usedMask[c] & full) == full) usedMask[c] = 0;   // 使い切ったら最初から
        k = (int)(NRand(&s) % CM_N[c]);
        for (int q = 0; q < CM_N[c] && (usedMask[c] & (1u << k)); q++) k = (k + 1) % CM_N[c];   // まだ使っていないものへずらす
        usedMask[c] |= 1u << k;
        int tries = 0;
        int h; tries = 0;
        do { h = (int)(NRand(&s) % (sizeof(HANDLES) / sizeof(HANDLES[0]))); } while ((usedH & (1 << h)) && ++tries < 10);
        usedH |= 1 << h;
        out[n].handle = HANDLES[h];
        NewsFill(it, CM[c][k][gLang == LANG_JA ? 1 : 0], out[n].text, sizeof(out[n].text));
        out[n].likes = (int)(NRand(&s) % 1800) + (c == CM_YOUBAD || c == CM_FAV ? 400 : 0);
        n++;
    }
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (out[j].likes > out[i].likes) { NewsComment t = out[i]; out[i] = out[j]; out[j] = t; }   // いいねの多い順
    return n;
}

static int sNewsSel = 0;
void SeasonNewsSelect(int i) { sNewsSel = i; }
   // 確かめる用
static void TabNews(int ev)
{
    static NewsItem items[160]; static int scroll = 0, lastEv = -1;
    int sel = sNewsSel;
    int n = BuildNews(ev, items, 160);
    if (lastEv != ev) { if (lastEv >= 0) sel = 0; scroll = 0; lastEv = ev; }
    if (n == 0) sel = 0; else if (sel >= n) sel = n - 1;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel = sel + 1 < n ? sel + 1 : sel;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel = sel > 0 ? sel - 1 : 0;
    // 左：一覧
    float x = 56, y = TAB_TOP, w = 560, h = TAB_BOT - TAB_TOP;
    UiCard(x, y, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 20, top = y + 1 + 22, cw = w - 2 - 40;
    CardTitle(cx, top, TR("News", "ニュース"), TR("W / S  click", "W / S・クリック"), x + w - 1 - 20);
    float rowH = 62, ly = top + 20.3f + 14;
    int vis = (int)((y + h - 16 - ly) / rowH);
    if (sel < scroll) scroll = sel;
    if (sel >= scroll + vis) scroll = sel - vis + 1;
    float wh = GetMouseWheelMove();
    if (wh != 0 && UiOver(x, y, w, h)) { scroll -= (int)wh; if (scroll < 0) scroll = 0; if (scroll > n - vis) scroll = n - vis > 0 ? n - vis : 0; }
    if (n == 0) UiText(UF_JP400, TR("The season starts here. Stories will appear on this page.", "シーズンが始まる。記事はここに届く"), cx, ly + 6, 14, C_DIM, 0);
    for (int i = scroll; i < n && i < scroll + vis; i++) {
        const NewsItem *it = &items[i];
        float ry = ly + (i - scroll) * rowH;
        bool on = i == sel, over = UiOver(cx - 8, ry, cw + 16, rowH - 6);
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) sel = i;
        float a = UiAnim(A_RES0 + 10 + (i - scroll) % 12, over || on);
        if (on) UiRound(cx - 8, ry, cw + 16, rowH - 6, 10, UiHex(0x1F3156));
        else if (a > 0.01f) UiRound(cx - 8, ry, cw + 16, rowH - 6, 10, Fade(UiHex(0x16233A), 0.85f * a));
        Color kc = KindColor(it->kind);
        const char *tag = KindTag(it->kind);
        float tw = UiTextW(UF_JP700, tag, 11, 0) + 14;
        UiRound(cx, ry + 8, tw, 18, 9, Fade(kc, 0.18f));
        UiText(UF_JP700, tag, cx + 7, ry + 8 + (18 - UiTextH(UF_JP700, 11)) / 2, 11, kc, 0);
        const char *wk = it->kind == NK_PREVIEW ? TR("NEXT", "次") : TextFormat(TR("WEEK %d", "%d 週目"), it->week + 1);
        UiText(UF_JP400, wk, cx + tw + 10, ry + 9, 12, C_DIM, 0);
        int nt; const NewsTpl *tp = KindTpl(it->kind, &nt);
        char head[256]; NewsFill(it, gLang == LANG_JA ? tp[it->tpl % nt].hJa : tp[it->tpl % nt].hEn, head, sizeof(head));
        UiText(on ? UF_JP700 : UF_JP500, head, cx, ry + 31, UiFitPx(UF_JP500, head, 15, cw, 11, 0), on ? C_TEXT : UiHex(0xC8D1DE), 0);
    }
    sNewsSel = sel;
    sCardItemOk = n > 0; if (n > 0) sCardItem = items[sel];   // 画像に保存する記事
    if (n > 0 && IsKeyPressed(KEY_F)) sCardReq = 0;
    // 右：記事
    float dx = 640, dw = 904;
    UiCard(dx, y, dw, h, 16, C_CARD, 1, C_CARDB);
    if (n == 0) return;
    const NewsItem *it = &items[sel];
    int nt; const NewsTpl *tp = KindTpl(it->kind, &nt);
    char head[256], body[2048];
    NewsFill(it, gLang == LANG_JA ? tp[it->tpl % nt].hJa : tp[it->tpl % nt].hEn, head, sizeof(head));
    NewsFill(it, gLang == LANG_JA ? tp[it->tpl % nt].bJa : tp[it->tpl % nt].bEn, body, sizeof(body));
    {   // 試合の記事：今の状況（対戦成績・連勝・次の相手）を最後に足す
        char ctx[512]; MatchContext(it, ctx, sizeof(ctx));
        if (ctx[0] && strlen(body) + strlen(ctx) + 2 < sizeof(body)) { strcat(body, "\n"); strcat(body, ctx); }
    }
    float px = dx + 1 + 36, py = y + 1 + 32, pw = dw - 2 - 72;
    Color kc = KindColor(it->kind);
    const char *tag = KindTag(it->kind);
    float tw = UiTextW(UF_JP700, tag, 13, 0) + 18;
    UiRound(px, py, tw, 24, 12, Fade(kc, 0.18f));
    UiText(UF_JP700, tag, px + 9, py + (24 - UiTextH(UF_JP700, 13)) / 2, 13, kc, 0);
    int e2 = it->ev >= 0 && it->ev < SEASON_EVENTS ? it->ev : 0;
    const char *meta = it->kind == NK_PREVIEW ? TextFormat("%s  ・  %s", EV[e2].name, SeasonEventPlace(e2)) : TextFormat(TR("Week %d  ・  %s", "%d 週目  ・  %s"), it->week + 1, EV[e2].name);
    UiText(UF_JP400, meta, px + tw + 14, py + 4, 13, C_MUTED, 0);
    py += 40;
    char box[1024]; ScoreBox(it, box, sizeof(box));   // スコア（記事の下に）
    int boxLines = 0; if (box[0]) { boxLines = 1; for (const char *q = box; *q; q++) if (*q == '\n') boxLines++; }
    float photoH = 200.0f - (boxLines > 1 ? (boxLines - 1) * 30.0f : 0.0f); if (photoH < 80.0f) photoH = 80.0f;   // スコアが長いときは写真を低く
    py += DrawPhoto(it, px, py, pw, photoH) + 14;   // 写真（大会のコート・コートの選手・記者会見）
    py += WrapText(UF_JP700, head, px, py, 26, pw, 36, C_TEXT, true) + 10;
    UiRect(px, py, pw, 2, kc); py += 18;
    py += WrapText(UF_JP400, body, px, py, 15, pw, 24, UiHex(0xC8D1DE), true) + 10;
    if (box[0]) {   // スコアの枠
        float bh = boxLines * 20.0f + 12;
        UiRound(px, py, pw, bh, 8, UiHex(0x16233A));
        float ly2 = py + 6; const char *q = box;
        for (int li = 0; li < boxLines; li++) {
            const char *e = strchr(q, '\n'); int l = e ? (int)(e - q) : (int)strlen(q);
            char ln[256]; if (l > 255) l = 255; memcpy(ln, q, l); ln[l] = 0;
            UiText(li == 0 && boxLines > 1 ? UF_JP700 : UF_JP500, ln, px + 12, ly2, 13, li == 0 && boxLines > 1 ? C_MUTED : C_TEXT, 0);
            ly2 += 20; q = e ? e + 1 : q + l;
        }
        py += bh + 12;
    }
    // 読者のコメント（いいねの多い順）
    {
        unsigned used[CM_COUNT] = { 0 }; NewsComment tmpc[4];
        int from = sel + 12 < n - 1 ? sel + 12 : n - 1;
        for (int i = from; i > sel; i--) NewsComments(&items[i], tmpc, 3, used);   // 下（古い方）の記事のコメントを先に決めて、同じものを避ける
        NewsComment cm[4]; int nc = NewsComments(it, cm, 3, used);
        UiText(UF_JP700, TR("Comments", "コメント"), px, py, 13, C_MUTED, 0); py += 22;
        for (int i = 0; i < nc; i++) {
            if (py + 26 > y + h - 1 - 28 - 70) break;
            UiText(UF_BC600, TextFormat("@%s", cm[i].handle), px, py + 2, 13, UiHex(0x9CC0FF), 0);
            UiText(UF_JP500, cm[i].text, px + 150, py, UiFitPx(UF_JP500, cm[i].text, 14, pw - 150 - 90, 10, 0), C_TEXT, 0);
            UiTextR(UF_BC500, TextFormat("%d %s", cm[i].likes, TR("likes", "いいね")), px + pw, py + 2, 13, C_DIM, 0);
            py += 26;
        }
    }
    // 下：関係する選手（ランキング・対戦成績）
    float by = y + h - 1 - 28 - 60;
    UiRect(px, by - 16, pw, 1, C_CARDB);
    int who[2] = { it->a, it->b != it->a ? it->b : -1 }; float bx = px;   // 同じ選手を 2 回出さない
    for (int k = 0; k < 2; k++) {
        int pi = who[k]; if (pi < 0 || pi >= gSeason.n) continue;
        const char *nm = SeasonPlayerName(pi);
        UiText(UF_JP700, nm, bx, by, 16, C_TEXT, 0);
        const char *info = pi == SeasonYou() ? TextFormat(TR("#%d  ・  %d pts", "%d 位 ・ %d ポイント"), SeasonRank(pi), SeasonTotal(pi))
                                             : TextFormat(TR("#%d  ・  %d pts  ・  %s", "%d 位 ・ %d ポイント ・ %s"), SeasonRank(pi), SeasonTotal(pi), SeasonH2HText(pi));
        UiText(UF_JP400, info, bx, by + 26, 13, C_MUTED, 0);
        bx += pw / 2;
    }
}

// ---- ランキング ----
// ---- 選手のページ（ランキング・対戦成績の行をクリックで開く）：強さ・今季の結果・調子・あなたとの対戦 ----
static int sProfile = -1; static double sProfileT = 0.0;
static void OpenProfile(int pi) { if (pi >= 0 && pi < gSeason.n) { sProfile = pi; sProfileT = GetTime(); } }
void SeasonOpenProfile(int pi) { if (pi < 0) sProfile = -1; else OpenProfile(pi); }
// 大会の結果を短く（res：本戦で勝った数。ファイナルは 0 総当たり 1 準決勝 2 決勝 3 優勝）
static const char *ResShort(int e, int w)
{
    if (w < 0) return "";
    if (EV[e].tier == 3) return w >= 3 ? TR("Champion", "優勝") : w == 2 ? TR("Final", "決勝") : w == 1 ? TR("Semifinal", "準決勝") : TR("Round robin", "総当たり");
    Tournament tmp = { 0 }; tmp.event = e; tmp.size = EV[e].size; tmp.rounds = tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3;
    if (w >= tmp.rounds) return TR("Champion", "優勝");
    return TourRoundNameT(&tmp, w);
}
static bool ResWon(int e, int w) { return w >= 0 && (EV[e].tier == 3 ? w >= 3 : w >= (EV[e].size == 32 ? 5 : EV[e].size == 16 ? 4 : 3)); }
// 1 大会の勝ち数・負け数（負けは優勝でなければ 1。ファイナルの総当たりはおおまかに）
static void ResWL(int e, int w, int *wins, int *losses)
{
    if (w < 0) return;
    if (EV[e].tier == 3) { *wins += w >= 1 ? 2 + (w - 1) : 1; *losses += w >= 3 ? 1 : 2 - (w >= 1 ? 1 : 0); return; }
    *wins += w; if (!ResWon(e, w)) *losses += 1;
}
static void DrawProfile(int pi)
{
    if (pi < 0 || pi >= gSeason.n) { sProfile = -1; return; }
    const SeasonPlayer *p = &gSeason.pl[pi];
    int me = SeasonYou(), ev = gSeason.week < SEASON_EVENTS ? gSeason.week : SEASON_EVENTS;
    bool isMe = pi == me;
    UiRect(0, 0, 1600, 900, Fade(BLACK, 0.62f));
    float x = 230, y = 104, w = 1140, h = 700;
    UiCard(x, y, w, h, 18, C_CARD, 1, C_LINE);
    float cx = x + 44, top = y + 36;
    // 見出し：順位・名前・年齢・ポイント・印
    int rk = SeasonRank(pi);
    const char *rs = TextFormat("%d", rk);
    UiTextLH(UF_BC700, rs, cx, top - 6, 64, 64, rk <= 8 ? C_LIME : WHITE, 0);
    float nx = cx + UiTextW(UF_BC700, rs, 64, 0) + 10;
    UiText(UF_BC500, OrdSuffix(rk), nx, top + 30, 20, C_MUTED, 0);
    nx += 44;
    const char *nm = SeasonPlayerName(pi);
    UiText(UF_BC700, nm, nx, top - 2, UiFitPx(UF_BC700, nm, 40, w - (nx - x) - 180, 20, 1), isMe ? C_LIME : WHITE, 1);
    bool rookie = false; for (int i = 0; i < gSeason.nRookie; i++) if (gSeason.rookie[i] == pi) rookie = true;
    char sub[200]; int k = 0;
    if (!isMe) k += snprintf(sub + k, sizeof(sub) - k, TR("Age %d", "%d 歳"), p->age);
    k += snprintf(sub + k, sizeof(sub) - k, TR("%s%s pts", "%s%s ポイント"), k ? "  ・  " : "", Thousands(SeasonTotal(pi)));
    if (p->cT > 0) k += snprintf(sub + k, sizeof(sub) - k, TR("  ・  career titles %d (%d GS)", " ・ 通算 %d 勝（GS %d）"), p->cT, p->cS);
    if (p->persona > 0) k += snprintf(sub + k, sizeof(sub) - k, "%s", TR("  ・  star player", " ・ スター選手"));
    if (rookie) k += snprintf(sub + k, sizeof(sub) - k, "%s", TR("  ・  rookie", " ・ 今年の新人"));
    if (pi == gSeason.rival) k += snprintf(sub + k, sizeof(sub) - k, "%s", TR("  ・  your destined rival", " ・ 同期のライバル"));
    if (!isMe && p->style) k += snprintf(sub + k, sizeof(sub) - k, "  ・  %s", SeasonStyleName(p->style));
    if (SeasonNickname(pi)[0]) UiText(UF_JP700, TextFormat(TR("\"%s\"", "「%s」"), SeasonNickname(pi)), nx, top - 30, 16, UiHex(0xC4A8FF), 0);   // 異名
    if (isMe) k += snprintf(sub + k, sizeof(sub) - k, TR("  ・  age %d  ・  %s", " ・ %d 歳 ・ %s"), gSeason.youAge, SeasonNationName(gSeason.nation));
    UiText(UF_JP400, sub, nx, top + 46, 15, C_MUTED, 0);
    if (!isMe && p->injUntil >= gSeason.week && gSeason.week < SEASON_EVENTS) UiTextR(UF_JP700, TR("Injured - out", "けがで欠場中"), x + w - 44, top + 8, 15, C_WARN, 0);
    // 閉じる
    {
        float bw = 120, bx = x + w - 44 - bw, by = y + h - 36 - 44;
        if (LineButton(239, bx, by, bw, 44, 10, TR("Close", "閉じる"), 15, "ESC", false) && GetTime() - sProfileT > 0.15) sProfile = -1;
    }
    float ly = top + 100, lx = cx, lw = 520;
    UiRect(cx, ly - 18, w - 88, 1, C_CARDB);
    // 左：コート別の強さ
    UiText(UF_JP500, TR("Strength by court", "コート別の強さ"), lx, ly, 14, C_MUTED, 0); ly += 30;
    int best = p->str[0] >= p->str[1] && p->str[0] >= p->str[2] ? 0 : p->str[1] >= p->str[2] ? 1 : 2;
    for (int sf = 0; sf < SURF_COUNT; sf++) {
        UiRound(lx, ly + 6, 10, 10, 5, SurfC(sf));
        UiText(UF_JP500, SurfName(sf), lx + 18, ly, 15, C_TEXT, 0);
        if (isMe) { UiText(UF_JP400, TR("depends on your play", "あなたのプレー次第"), lx + 110, ly + 1, 13, C_DIM, 0); ly += 32; continue; }
        HubBar(lx + 110, ly + 7, lw - 110 - 110, 8, (p->str[sf] - 30.0f) / 50.0f, SurfC(sf));
        UiTextR(UF_BC600, TextFormat("%d", (int)(p->str[sf] + 0.5f)), lx + lw - 60, ly + 1, 17, C_TEXT, 0);
        if (sf == best) UiTextR(UF_JP700, TR("best", "得意"), lx + lw, ly + 1, 13, C_GOLD, 0);
        ly += 32;
    }
    // 今季のまとめ
    ly += 14; UiRect(lx, ly, lw, 1, C_CARDB); ly += 20;
    int titles = 0, finals = 0, played = 0, wins = 0, losses = 0;
    for (int e = 0; e < ev; e++) { int r = p->res[e]; if (r < 0) continue; played++; if (ResWon(e, r)) titles++; else if (gSeason.runner[e] == pi) finals++; ResWL(e, r, &wins, &losses); }
    UiText(UF_JP500, TextFormat(TR("This season (%d)", "今季（%d 年）"), SEASON_YEAR), lx, ly, 14, C_MUTED, 0); ly += 26;
    const char *L[4] = { TR("Titles", "優勝"), TR("Runner-up", "準優勝"), TR("Events", "出た大会"), TR("Won-Lost", "勝敗") };
    const char *V[4] = { TextFormat("%d", titles), TextFormat("%d", finals), TextFormat("%d", played), TextFormat("%d-%d", wins, losses) };
    for (int i = 0; i < 4; i++) {
        float sx = lx + i * (lw / 4);
        UiText(UF_JP400, L[i], sx, ly, 13, C_MUTED, 0);
        UiText(UF_BC700, V[i], sx, ly + 18, 30, i == 0 && titles ? C_GOLD : C_TEXT, 0);
    }
    ly += 66;
    // 最近の大会（調子）
    UiText(UF_JP500, TR("Recent events (form)", "最近の大会（調子）"), lx, ly, 14, C_MUTED, 0); ly += 28;
    int shown = 0;
    for (int e = ev - 1; e >= 0 && shown < 6; e--) {
        int r = p->res[e]; if (r < 0) continue;
        bool won = ResWon(e, r);
        UiRound(lx, ly + 3, 4, 24, 2, EV[e].tier == 0 ? C_GOLD : SurfC(EV[e].surface));
        UiText(EV[e].tier == 0 ? UF_JP700 : UF_JP500, ShortName(EV[e].name), lx + 14, ly + 2, UiFitPx(UF_JP500, ShortName(EV[e].name), 15, lw - 180, 10, 0), EV[e].tier == 0 ? C_GOLD : C_TEXT, 0);
        UiTextR(won ? UF_JP700 : UF_JP400, ResShort(e, r), lx + lw, ly + 3, 14, won ? C_GOLD : r == 0 ? C_WARN : C_TEXT, 0);
        ly += 32; shown++;
    }
    if (!shown) UiText(UF_JP400, TR("No events this season yet.", "今季はまだ大会に出ていない"), lx, ly, 14, C_DIM, 0);
    // 右：あなたとの対戦
    float rx = x + 620, rw = w - 620 - 44, ry = top + 100;
    UiRect(rx - 30, ry - 2, 1, h - (ry - y) - 40, C_CARDB);
    if (isMe) {
        UiText(UF_JP500, TR("This is you", "あなた"), rx, ry, 14, C_MUTED, 0);
        UiText(UF_JP400, TextFormat(TR("Reputation: %s", "評判：%s"), SeasonRepName(gSeason.rep)), rx, ry + 30, 16, C_TEXT, 0);
        UiText(UF_JP400, TR("Your full record is under Player.", "くわしい戦績は「選手」のページに"), rx, ry + 60, 14, C_DIM, 0);
        return;
    }
    UiText(UF_JP500, TR("Head to head with you", "あなたとの対戦成績"), rx, ry, 14, C_MUTED, 0); ry += 26;
    int hw = gSeason.h2h[pi].w, hl = gSeason.h2h[pi].l;
    UiTextLH(UF_BC700, TextFormat("%d-%d", hw, hl), rx, ry, 64, 64, hw > hl ? C_LIME : hw < hl ? C_WARN : WHITE, 0);
    ry += 76;
    int le = gSeason.h2h[pi].lastEv, lr = gSeason.h2h[pi].lastRound;
    if (hw + hl > 0 && le >= 0 && le < SEASON_EVENTS) {
        const char *rn;
        if (lr >= 50) rn = TR("round robin", "ラウンドロビン");
        else { Tournament tmp = { 0 }; tmp.event = le; tmp.size = EV[le].size; tmp.rounds = EV[le].tier == 3 ? 2 : tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3; tmp.nQual = tmp.size == 32 ? 2 : 1; tmp.qualIdx = lr < 0 ? -1 - lr : 0; rn = TourRoundNameT(&tmp, lr < 0 ? -1 : lr); }
        UiText(UF_JP400, TR("Last meeting", "前回の対戦"), rx, ry, 13, C_MUTED, 0);
        const char *lm = TextFormat("%s  %s", EV[le].name, rn);
        UiText(UF_JP500, lm, rx, ry + 20, UiFitPx(UF_JP500, lm, 15, rw, 10, 0), C_TEXT, 0);
        UiText(UF_JP700, TextFormat("%s  %s", gSeason.h2h[pi].lastWon ? TR("Won", "勝ち") : TR("Lost", "負け"), gSeason.h2h[pi].lastScore), rx, ry + 44, 15, gSeason.h2h[pi].lastWon ? C_LIME : C_WARN, 0);
        ry += 80;
    } else { UiText(UF_JP400, TR("You have never played each other.", "まだ対戦したことがない"), rx, ry, 14, C_DIM, 0); ry += 34; }
    const char *rv = SeasonRivalText(pi);
    if (rv[0]) { ry = ry + WrapText(UF_JP500, rv, rx, ry, 14, rw, 20, UiHex(0xE86A9A), true) + 12; }
    // 予想勝率
    ry += 6; UiRect(rx, ry, rw, 1, C_CARDB); ry += 20;
    int pp = PredPct(pi);
    UiText(UF_JP500, TR("Win chance if you meet now", "今当たったときの予想勝率"), rx, ry, 14, C_MUTED, 0); ry += 28;
    UiText(UF_BC700, TextFormat("%d%%", pp), rx, ry - 4, 34, pp >= 55 ? C_LIME : pp <= 45 ? C_WARN : C_TEXT, 0);
    HubBar(rx + 100, ry + 12, rw - 100, 10, pp / 100.0f, pp >= 55 ? C_LIME : pp <= 45 ? C_WARN : C_BLUE);
    ry += 54;
    // 次の大会に出るか
    if (gSeason.week < SEASON_EVENTS) {
        int nx2 = gSeason.week;
        const char *t = p->injUntil >= nx2 ? TR("Out injured for the next event", "次の大会はけがで欠場") : TextFormat(TR("Defending %d pts at %s", "次の %s で守るポイント %d"), gLang == LANG_JA ? 0 : p->pts[nx2], ShortName(EV[nx2].name));
        if (gLang == LANG_JA && p->injUntil < nx2) t = TextFormat("次の %s で守るポイント %d", ShortName(EV[nx2].name), p->pts[nx2]);
        UiText(UF_JP400, t, rx, ry, UiFitPx(UF_JP400, t, 14, rw, 10, 0), p->injUntil >= nx2 ? C_WARN : C_MUTED, 0);
    }
}

static void TabRanking(int me, int myRank, int ev)
{
    int ord[SEASON_POOL]; RankOrder(ord);
    // 左：自分
    UiCard(56, 120, 340, TAB_BOT - 120, 16, C_CARD, 1, C_CARDB);
    UiText(UF_JP500, TR("World ranking", "世界ランキング"), 85, 149, 14, C_MUTED, 0);
    const char *rk = TextFormat("%d", myRank);
    UiTextLH(UF_BC700, rk, 85, 173, 136, 136, WHITE, 0);
    UiText(UF_BC500, OrdSuffix(myRank), 85 + UiTextW(UF_BC700, rk, 136, 0) + 8, 263, 32, C_MUTED, 0);
    UiText(UF_BC600, TextFormat("%s PTS", Thousands(SeasonTotal(me))), 85, 313, 28, C_LIME, 0);
    UiRect(85, 374.6f, 282, 1, C_CARDB);
    int up = myRank > 1 ? SeasonTotal(ord[myRank - 2]) - SeasonTotal(me) + 1 : 0;
    int top8 = myRank > 8 ? SeasonTotal(ord[7]) - SeasonTotal(me) + 1 : 0;
    const char *lab[4] = { TR("To move up one", "1 つ上まで"), TR("To the top 8", "上位 8 人まで"), TR("Start of season", "シーズンの始め"), TR("Best this season", "今季の最高") };
    const char *val[4] = { myRank > 1 ? Thousands(up) : "-", myRank > 8 ? Thousands(top8) : TR("IN", "圏内"),
                           gSeason.rankStart > 0 ? TextFormat(TR("#%d", "%d位"), gSeason.rankStart) : "-", TextFormat(TR("#%d", "%d位"), BestRank(ev) < 999 ? BestRank(ev) : myRank) };
    for (int i = 0; i < 4; i++) {
        float sx = 85 + (i % 2) * 149, sy = 404 + (i / 2) * 84;
        UiText(UF_JP400, lab[i], sx, sy, 13, C_MUTED, 0);
        UiText(UF_BC700, val[i], sx, sy + 19, 40, i == 1 && myRank <= 8 ? C_LIME : C_TEXT, 0);
    }
    UiText(UF_JP400, TR("Top 8 play the Finals in November.", "上位 8 人は 11 月のファイナルに出られる"), 85, TAB_BOT - 1 - 28 - 18.8f, 13, C_DIM, 0);
    // 右：40 人ずつ（2 列）。100 位まで、ホイール・PageUp / PageDown でめくる（初めは自分のいるページ）
    static int page = -1, lastWeek = -1;
    int pages = (gSeason.n + 39) / 40;
    if (page < 0 || lastWeek != ev) { page = (myRank - 1) / 40; lastWeek = ev; }
    float wh = GetMouseWheelMove();
    if (IsKeyPressed(KEY_PAGE_DOWN) || wh < 0) page++;
    if (IsKeyPressed(KEY_PAGE_UP) || wh > 0) page--;
    if (page < 0) page = 0;
    if (page > pages - 1) page = pages - 1;
    int first = page * 40, last = first + 40 < gSeason.n ? first + 40 : gSeason.n;
    float x = 420, w = 1124, h = TAB_BOT - 120;
    UiCard(x, 120, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 28, top = 120 + 1 + 28;
    CardTitle(cx, top, TextFormat(TR("Ranking  -  #%d-%d  (wheel / PgUp PgDn: %d of %d)", "ランキング ・ %d〜%d 位（ホイール・PgUp / PgDn：%d / %d）"), first + 1, last, page + 1, pages), TR("click a player for details  ・  points: latest result of each event", "選手をクリックで詳しく ・ ポイントは大会ごとに直近の 1 回分"), x + w - 1 - 28);
    float colW = (w - 2 - 56 - 32) / 2.0f, rowH = 31.0f, y0 = top + 20.3f + 14;
    for (int i = first; i < last; i++) {
        int col = (i - first) / 20, row = (i - first) % 20;
        float rx = cx + col * (colW + 32), ry = y0 + row * rowH;
        bool mine = ord[i] == me;
        bool over = UiOver(rx, ry, colW, rowH);
        float a = UiAnim(A_RANK0 + (i - first), over);
        if (mine) { UiRound(rx - 10, ry + 1, colW + 20, rowH - 2, 8, UiHex(0x16233A)); UiRound(rx - 10, ry + 7, 3, rowH - 14, 1.5f, C_LIME); }
        else if (a > 0.01f) UiRound(rx - 10, ry + 1, colW + 20, rowH - 2, 8, Fade(UiHex(0x16233A), 0.85f * a));
        float ty = ry + (rowH - UiTextH(UF_JP500, 15)) / 2;
        UiTextR(UF_BC600, TextFormat("%d", i + 1), rx + 34, ry + (rowH - 19.2f) / 2, 16, i < 8 ? C_LIME : C_MUTED, 0);
        const char *nm = SeasonPlayerName(ord[i]);
        UiText(mine ? UF_JP700 : UF_JP500, nm, rx + 52, ty, UiFitPx(UF_JP500, nm, 15, colW - 52 - 90, 11, 0), mine ? C_LIME : C_TEXT, 0);
        UiTextR(UF_BC600, Thousands(SeasonTotal(ord[i])), rx + colW, ry + (rowH - 19.2f) / 2, 16, mine ? C_LIME : C_TEXT, 0);
        if (i == 7) UiRect(rx, ry + rowH - 0.5f, colW, 1, Fade(C_LIME, 0.35f));   // ファイナルに出られる線
        if (over && sProfile < 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) OpenProfile(ord[i]);   // クリック：選手のページ
    }
}

// ---- 選手：戦績 ----
static void TabRecord(int ev, int me, int myRank)
{
    int played = gSeason.wins + gSeason.losses;
    int pct = played > 0 ? gSeason.wins * 100 / played : 0;
    // 左：勝敗
    UiCard(56, TAB_TOP, 340, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float lt = TAB_TOP + 1 + 28;
    UiText(UF_JP500, TR("This season", "今季の戦績"), 85, lt, 14, C_MUTED, 0);
    const char *wl = TextFormat("%d-%d", gSeason.wins, gSeason.losses);
    UiTextLH(UF_BC700, wl, 85, lt + 24, 104, 104, WHITE, 0);
    UiText(UF_BC600, TextFormat(TR("%d%% WON", "勝率 %d%%"), pct), 85, lt + 24 + 104 + 4, 28, C_LIME, 0);
    UiRect(85, lt + 196, 282, 1, C_CARDB);
    int evPlayed = 0; for (int e = 0; e < ev && e < SEASON_EVENTS; e++) { int r = gSeason.myRes[e]; if (r != SR_SKIPPED && r != SR_INJURED && r != SR_NONE) evPlayed++; }
    const char *lab[4] = { TR("Titles", "優勝"), TR("Grand Slams", "グランドスラム"), TR("Events played", "出た大会"), TR("Injuries", "けが") };
    int val[4] = { gSeason.titles, gSeason.slams, evPlayed, gSeason.injuries };
    for (int i = 0; i < 4; i++) {
        float sx = 85 + (i % 2) * 149, sy = lt + 226 + (i / 2) * 84;
        UiText(UF_JP400, lab[i], sx, sy, 13, C_MUTED, 0);
        UiText(UF_BC700, TextFormat("%d", val[i]), sx, sy + 19, 40, i == 1 && val[i] > 0 ? C_GOLD : C_TEXT, 0);
    }
    {   // 評判：コートでの態度で上下する
        float ry = lt + 226 + 2 * 84 + 8;
        UiRect(85, ry - 10, 282, 1, C_CARDB);
        UiText(UF_JP400, TR("Reputation", "評判"), 85, ry + 4, 13, C_MUTED, 0);
        Color rc = gSeason.rep <= -20 ? C_WARN : gSeason.rep >= 20 ? C_LIME : C_TEXT;
        UiText(UF_JP700, SeasonRepName(gSeason.rep), 85, ry + 24, 20, rc, 0);
        HubBar(85, ry + 58, 282, 8, (gSeason.rep + 100) / 200.0f, rc);
        int sm = 0, sw = 0, wk = 0; for (int e = 0; e < SEASON_EVENTS; e++) { sm += gSeason.cSmash[e]; sw += gSeason.cSwat[e]; wk += gSeason.cWalk[e]; }
        UiText(UF_JP400, TextFormat(TR("Rackets broken %d  ・  balls into crowd %d  ・  walk-offs %d", "ラケット破壊 %d ・ 観客席へ %d ・ 途中棄権 %d"), sm, sw, wk), 85, ry + 76, 12, C_DIM, 0);
    }
    // 真ん中：コート別・最近の調子・大会の結果
    float x = 420, w = 720, cx = x + 1 + 28, cw = w - 2 - 56;
    UiCard(x, TAB_TOP, w, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float y = TAB_TOP + 1 + 28;
    UiText(UF_JP500, TR("By surface", "コート別"), cx, y, 14, C_MUTED, 0); y += 20.3f + 12;
    for (int sf = 0; sf < SURF_COUNT; sf++) {
        int tw = gSeason.surfW[sf], tl = gSeason.surfL[sf];
        UiRound(cx, y + 6, 10, 10, 5, SurfC(sf));
        UiText(UF_JP500, SurfName(sf), cx + 18, y, 15, C_TEXT, 0);
        HubBar(cx + 110, y + 7, cw - 110 - 90, 8, tw + tl > 0 ? (float)tw / (tw + tl) : 0.0f, SurfC(sf));
        UiTextR(UF_BC600, TextFormat("%d-%d", tw, tl), cx + cw, y + 1, 18, C_TEXT, 0);
        y += 34;
    }
    y += 14; UiRect(cx, y, cw, 1, C_CARDB); y += 22;
    UiText(UF_JP500, TR("Recent form", "最近の調子"), cx, y, 14, C_MUTED, 0);
    float fx = cx + 110;
    if (!gSeason.form[0]) UiText(UF_JP400, TR("No matches yet", "まだ試合はありません"), fx, y, 14, C_DIM, 0);
    for (int i = 0; gSeason.form[i] && i < 10; i++) {
        bool wn = gSeason.form[i] == 'W';
        UiRound(fx + i * 36, y - 4, 30, 30, 8, wn ? C_LIME : UiHex(0x3A1F24));
        UiTextC(UF_JP700, wn ? TR("W", "勝") : TR("L", "負"), fx + i * 36 + 15, y - 4 + (30 - UiTextH(UF_JP700, 13)) / 2, 13, wn ? C_BG : C_WARN, 0);
    }
    y += 30 + 22; UiRect(cx, y, cw, 1, C_CARDB); y += 22;
    UiText(UF_JP500, TR("Results", "大会の結果"), cx, y, 14, C_MUTED, 0); y += 20.3f + 4;
    int k = 0; float bottom = TAB_BOT - 1 - 24;
    for (int e = 0; e < ev && e < SEASON_EVENTS; e++) {
        int r = gSeason.myRes[e];
        if (r == SR_SKIPPED || r == SR_INJURED || r == SR_NONE) continue;
        if (y + 44 > bottom) break;
        bool slam = EV[e].tier == 0, won = r == SR_WON;
        bool over = UiOver(cx, y, cw, 44);
        float a = UiAnim(A_RES0 + (k++ % 20), over);
        if (a > 0.01f) UiRound(cx - 10, y + 2, cw + 20, 40, 8, Fade(UiHex(0x16233A), 0.85f * a));
        UiRound(cx, y + 10, 4, 24, 2, slam ? C_GOLD : SurfC(EV[e].surface));
        UiText(slam ? UF_JP700 : UF_JP500, EV[e].name, cx + 18, y + (44 - 21.7f) / 2, 15, slam ? C_GOLD : C_TEXT, 0);
        const char *rs = RoundShort(e);
        float pw = UiTextW(UF_BC500, TextFormat("+%d", gSeason.myPts[e]), 16, 0);
        UiTextR(UF_BC500, TextFormat("+%d", gSeason.myPts[e]), cx + cw, y + (44 - 19.2f) / 2, 16, C_LIME, 0);
        UiTextR(won ? UF_JP700 : UF_JP400, rs, cx + cw - pw - 16, y + (44 - 20.3f) / 2, 14, won ? C_GOLD : C_TEXT, 0);
        y += 44;
    }
    if (k == 0) UiText(UF_JP400, TR("Your results will show here.", "出た大会の結果がここに出ます"), cx, y + 4, 14, C_DIM, 0);
    // 右：ランキングの動き
    float gx0 = 1164, gw0 = 380;
    UiCard(gx0, TAB_TOP, gw0, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float gx = gx0 + 1 + 28, gw = gw0 - 2 - 56, gy = TAB_TOP + 1 + 28;
    UiText(UF_JP500, TR("Ranking this season", "ランキングの動き"), gx, gy, 14, C_MUTED, 0);
    const char *nowR = TextFormat(TR("#%d", "%d位"), myRank);
    UiText(UF_BC700, nowR, gx, gy + 24, 56, WHITE, 0);
    int start = gSeason.rankStart > 0 ? gSeason.rankStart : myRank;
    int diff = start - myRank;
    UiText(UF_BC600, diff > 0 ? TextFormat(TR("UP %d", "%d つ上がった"), diff) : diff < 0 ? TextFormat(TR("DOWN %d", "%d つ下がった"), -diff) : TR("NO CHANGE", "変わらず"),
           gx, gy + 24 + 67.2f + 2, 18, diff > 0 ? C_LIME : diff < 0 ? C_WARN : C_MUTED, diff > 0 || diff < 0 ? 0 : 1);
    float cy = gy + 150, ch = TAB_BOT - 1 - 28 - 26 - cy;
    int worst = start, best = myRank;
    for (int w2 = 0; w2 < ev && w2 < SEASON_EVENTS; w2++) if (gSeason.rankAfter[w2] > 0) { if (gSeason.rankAfter[w2] > worst) worst = gSeason.rankAfter[w2]; if (gSeason.rankAfter[w2] < best) best = gSeason.rankAfter[w2]; }
    if (best > 1) best--;
    if (worst < best + 4) worst = best + 4;
    for (int g = 0; g <= 4; g++) UiRect(gx, cy + ch * g / 4.0f, gw, 1, C_CARDB);
    #define RY(r) (cy + ch * (float)((r) - best) / (float)(worst - best))
    Vector2 prev = { gx, RY(start) };
    for (int w2 = 0; w2 < ev && w2 < SEASON_EVENTS; w2++) {
        int r = gSeason.rankAfter[w2]; if (r <= 0) continue;
        Vector2 p = { gx + gw * (w2 + 1) / (float)SEASON_EVENTS, RY(r) };
        DrawLineEx((Vector2){ gUi.ox + prev.x * gUi.s, gUi.oy + prev.y * gUi.s }, (Vector2){ gUi.ox + p.x * gUi.s, gUi.oy + p.y * gUi.s }, 3.0f * gUi.s, C_LIME);
        prev = p;
    }
    UiRound(prev.x - 5, prev.y - 5, 10, 10, 5, C_LIME);
    UiRound(gx - 4, RY(start) - 4, 8, 8, 4, C_MUTED);
    #undef RY
    UiText(UF_JP400, TextFormat(TR("start #%d", "始め %d位"), start), gx, TAB_BOT - 1 - 28 - 18.8f, 13, C_DIM, 0);
    UiTextR(UF_JP400, TR("week 21", "21 週"), gx + gw, TAB_BOT - 1 - 28 - 18.8f, 13, C_DIM, 0);
    (void)me;
}

// ---- 選手：対戦成績（当たった相手。多く当たった順） ----
static void TabH2H(void)
{
    int list[SEASON_POOL], n = 0;
    for (int i = 0; i < gSeason.n; i++) if (gSeason.h2h[i].w + gSeason.h2h[i].l > 0) list[n++] = i;
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) {
        int a = list[i], b = list[j], ta = gSeason.h2h[a].w + gSeason.h2h[a].l, tb = gSeason.h2h[b].w + gSeason.h2h[b].l;
        if (tb > ta || (tb == ta && SeasonRank(b) < SeasonRank(a))) { list[i] = b; list[j] = a; }
    }
    float x = 56, w = 1488, h = TAB_BOT - TAB_TOP;
    UiCard(x, TAB_TOP, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 28, cw = w - 2 - 56, y = TAB_TOP + 1 + 28;
    CardTitle(cx, y, TR("Head to head", "対戦成績"), TR("most played first  ・  click a player for details", "多く当たった順 ・ 選手をクリックで詳しく"), x + w - 1 - 28);
    y += 20.3f + 18;
    float cRank = cx, cName = cx + 70, cWL = cx + 560, cLast = cx + 700;
    UiText(UF_JP400, TR("Rank", "順位"), cRank, y, 13, C_DIM, 0);
    UiText(UF_JP400, TR("Player", "選手"), cName, y, 13, C_DIM, 0);
    UiText(UF_JP400, TR("W-L", "勝敗"), cWL, y, 13, C_DIM, 0);
    UiText(UF_JP400, TR("Last meeting", "前回の対戦"), cLast, y, 13, C_DIM, 0);
    y += 26;
    if (n == 0) UiText(UF_JP400, TR("No matches yet.", "まだ試合はありません"), cx, y + 6, 15, C_DIM, 0);
    for (int k = 0; k < n; k++) {
        if (y + 34 > TAB_BOT - 24) break;
        int i = list[k];
        bool up = gSeason.h2h[i].w > gSeason.h2h[i].l, down = gSeason.h2h[i].w < gSeason.h2h[i].l;
        {   // クリック：選手のページ
            bool over = UiOver(cx, y, cw, 34);
            float a = UiAnim(240 + k % 15, over && sProfile < 0);
            if (a > 0.01f) UiRound(cx - 10, y, cw + 20, 34, 8, Fade(UiHex(0x16233A), 0.85f * a));
            if (over && sProfile < 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) OpenProfile(i);
        }
        UiText(UF_BC600, TextFormat("%d", SeasonRank(i)), cRank, y + 4, 18, C_MUTED, 0);
        UiText(UF_JP500, SeasonPlayerName(i), cName, y + 4, 16, C_TEXT, 0);
        UiText(UF_BC700, TextFormat("%d-%d", gSeason.h2h[i].w, gSeason.h2h[i].l), cWL, y + 2, 22, up ? C_LIME : down ? C_WARN : C_TEXT, 0);
        int le = gSeason.h2h[i].lastEv, lr = gSeason.h2h[i].lastRound;
        const char *rn = "";
        if (le >= 0 && le < SEASON_EVENTS) {
            Tournament tmp = { 0 }; tmp.event = le; tmp.size = EV[le].size; tmp.rounds = EV[le].tier == 3 ? 2 : tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3; tmp.nQual = tmp.size == 32 ? 2 : 1; tmp.qualIdx = lr < 0 ? -1 - lr : 0;
            rn = lr >= 50 ? TR("round robin", "ラウンドロビン") : TourRoundNameT(&tmp, lr < 0 ? -1 : lr);
        }
        UiText(UF_JP500, TextFormat("%s  %s  -  %s  %s", le >= 0 ? EV[le].name : "", rn, gSeason.h2h[i].lastWon ? TR("W", "勝") : TR("L", "負"), gSeason.h2h[i].lastScore),
               cLast, y + 5, 14, gSeason.h2h[i].lastWon ? C_TEXT : C_MUTED, 0);
        UiRect(cx, y + 33, cw, 1, C_CARDB);
        y += 36;
    }
    (void)cw;
}

// ---- 選手：体調 ----
static void TabCondition(void)
{
    float f = gSeason.fatigue;
    float risk = 0.0f;   // 1 試合（3 セット・約 150 ポイント）でけがをする確率のめやす
    if (f > 60.0f) { float xx = (f - 60.0f) / 40.0f, p = 0.0028f * xx * xx; risk = 1.0f - powf(1.0f - p, 150.0f); }
    // 左：今の体調
    UiCard(56, TAB_TOP, 340, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float lt = TAB_TOP + 1 + 28;
    UiText(UF_JP500, TR("Condition", "体調"), 85, lt, 14, C_MUTED, 0);
    UiText(UF_JP700, FatigueName(f), 85, lt + 26, UiFitPx(UF_JP700, FatigueName(f), 40, 282, 20, 0), FatigueC(f), 0);
    float y = lt + 26 + 58 + 24;
    UiText(UF_JP400, TR("Fatigue", "疲れ"), 85, y, 13, C_MUTED, 0);
    UiTextR(UF_BC600, TextFormat("%.0f / 100", f), 367, y - 1, 16, C_TEXT, 0);
    HubBar(85, y + 26, 282, 10, f / 100.0f, FatigueC(f)); y += 26 + 10 + 28;
    Color rc = risk < 0.05f ? C_LIME : risk < 0.15f ? C_GOLD : C_WARN;
    UiText(UF_JP400, TR("Injury risk per match", "1 試合でけがをする危険"), 85, y, 13, C_MUTED, 0);
    UiTextR(UF_BC600, TextFormat("%.0f%%", risk * 100.0f), 367, y - 1, 16, C_TEXT, 0);
    HubBar(85, y + 26, 282, 10, risk / 0.4f, rc); y += 26 + 10 + 28;
    UiRect(85, y, 282, 1, C_CARDB); y += 28;
    UiText(UF_JP400, TR("Effect in matches", "試合への影響"), 85, y, 13, C_MUTED, 0); y += 22;
    UiText(UF_BC700, TextFormat("-%.0f%%", 8.0f * SeasonFatigueK()), 85, y, 40, C_TEXT, 0);
    UiText(UF_JP400, TR("speed", "足"), 85, y + 50, 13, C_MUTED, 0);
    UiText(UF_BC700, TextFormat("+%.0f%%", 15.0f * SeasonFatigueK()), 234, y, 40, C_TEXT, 0);
    UiText(UF_JP400, TR("errors", "ミス"), 234, y + 50, 13, C_MUTED, 0);
    // 真ん中：アドバイスと決まり
    float x = 420, w = 720, cx = x + 1 + 28, cw = w - 2 - 56;
    UiCard(x, TAB_TOP, w, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float cy = TAB_TOP + 1 + 28;
    UiText(UF_JP500, TR("Advice", "アドバイス"), cx, cy, 14, C_MUTED, 0); cy += 20.3f + 14;
    const char *adv = gSeason.injuryLeft > 0 ? TR("Rest until you are healed.", "治るまで休もう")
                    : f >= 65.0f ? TR("Skip the next small event to recover.", "次の小さな大会は休んで回復しよう")
                    : f >= 45.0f ? TR("Pick your events - Grand Slams and Masters matter most.", "出る大会を選ぼう。グランドスラムとマスターズが大事")
                    : TR("You are fresh - a good time to play.", "元気いっぱい。どんどん出よう");
    UiText(UF_JP700, adv, cx, cy, UiFitPx(UF_JP700, adv, 24, cw, 14, 0), C_TEXT, 0); cy += 34.8f + 18;
    if (gSeason.injuryLeft > 0) {
        UiRound(cx, cy, cw, 52, 10, UiHex(0x3A1F24));
        UiText(UF_JP700, TextFormat(TR("INJURED: must rest %d more event(s)", "けが：あと %d 大会は休み"), gSeason.injuryLeft), cx + 18, cy + (52 - 23.2f) / 2, 16, C_WARN, 0);
        cy += 52 + 18;
    }
    UiRect(cx, cy, cw, 1, C_CARDB); cy += 24;
    UiText(UF_JP500, TR("How fatigue works", "疲れのしくみ"), cx, cy, 14, C_MUTED, 0); cy += 20.3f + 12;
    const char *rules[4] = {
        TR("Resting a week: fatigue -45", "休んだ週：疲れ -45"),
        TR("Playing a week: -18, then +15-35 for each match played", "出た週：-18、試合ごとに 15〜35 たまる"),
        TR("Above 60: you can get injured during a match", "60 を超えると、試合中にけがをすることがある"),
        TR("Injured: retire and miss the next 2 events", "けが：棄権して、次の 2 大会は休み"),
    };
    for (int i = 0; i < 4; i++) {
        UiRound(cx, cy + 8, 6, 6, 3, i < 2 ? C_LIME : C_WARN);
        UiText(UF_JP400, rules[i], cx + 18, cy, 15, C_TEXT, 0);
        cy += 32;
    }
    UiText(UF_JP400, TextFormat(TR("Injuries this season: %d", "今シーズンのけが：%d 回"), gSeason.injuries), cx, TAB_BOT - 1 - 28 - 20.3f, 14, C_MUTED, 0);
    // 右：育成
    float rx0 = 1164, rw0 = 380, rx = rx0 + 1 + 28, rw = rw0 - 2 - 56;
    UiCard(rx0, TAB_TOP, rw0, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float ry = TAB_TOP + 1 + 28;
    UiText(UF_JP500, TR("Development", "育成"), rx, ry, 14, C_MUTED, 0); ry += 20.3f + 14;
    if (gYouPersona == 0) {
        UiText(UF_BC700, TextFormat("%d / %d", CustomPointsUsed(), CpPointsMax()), rx, ry, 56, WHITE, 0); ry += 67.2f;
        UiText(UF_JP400, TR("ability points used", "使った能力の点数"), rx, ry, 13, C_MUTED, 0); ry += 18.8f + 6;
        UiText(UF_BC600, TextFormat(TR("+%d FROM THE SEASON", "シーズンで +%d"), CpPointsMax() - CP_POINTS), rx, ry, 18, C_LIME, 0); ry += 21.6f + 26;
        UiText(UF_JP400, TR("Next point", "次の 1 点まで"), rx, ry, 13, C_MUTED, 0);
        UiTextR(UF_BC600, TextFormat("%d / 8", gCustom.xp), rx + rw, ry - 1, 16, C_TEXT, 0);
        HubBar(rx, ry + 26, rw, 10, gCustom.xp / 8.0f, UiHex(0x9CC0FF)); ry += 26 + 10 + 28;
        UiText(UF_JP400, TR("Spend new points in Title > Play > Create your player.", "増えた点数は タイトル → プレイ →"), rx, ry, 13, C_DIM, 0);
        if (gLang == LANG_JA) UiText(UF_JP400, "自分の選手を作る で割り振れる", rx, ry + 20, 13, C_DIM, 0);
    } else {
        UiText(UF_JP400, TR("You play as a tour player,", "ツアーの選手を使っているので、"), rx, ry, 14, C_DIM, 0);
        UiText(UF_JP400, TR("so there is no development.", "育成はありません"), rx, ry + 22, 14, C_DIM, 0);
    }
}

// ======================= キャリアの画面：チーム・年末の表彰・実績と殿堂・記者会見 =======================
enum { A_TEAM0 = 200, A_OFFER0 = 210, A_AW0 = 220, A_PRESS0 = 230 };
// お金の表示（$1,234,567、マイナスも）
static const char *Money(int v)
{
    static char b[4][32]; static int k = 0; char *o = b[k++ & 3];
    unsigned u = (unsigned)(v < 0 ? -v : v);
    char d[24]; int n = 0;
    do { if (n && n % 4 == 3) d[n++] = ','; d[n++] = (char)('0' + u % 10); u /= 10; } while (u && n < 22);
    int q = 0; if (v < 0) o[q++] = '-'; o[q++] = '$';
    while (n > 0) o[q++] = d[--n];
    o[q] = 0;
    return o;
}
// クリックできる行（枠と、少し明るくなる動き）。押されたら true
static bool RowButton(int id, float x, float y, float w, float h, bool hot)
{
    bool over = UiOver(x, y, w, h);
    float e = UiAnim(id, over || hot);
    if (e > 0.01f) UiRound(x - 10, y, w + 20, h, 10, Fade(UiHex(0x16233A), 0.9f * e));
    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
static void CheckMark(float x, float y, bool ok)
{
    UiRound(x, y, 22, 22, 11, ok ? C_LIME : UiHex(0x2A1F24));
    UiTextC(UF_JP700, ok ? "OK" : "-", x + 11, y + (22 - UiTextH(UF_JP700, 10)) / 2, 10, ok ? C_BG : C_WARN, 0);
}

// ---- チーム：お金・コーチ・トレーナー・練習・スポンサー・目標 ----
static void TabTeam(int ev)
{
    float top = 120, bot = TAB_BOT, h = bot - top;
    // 左：お金
    {
        float x = 56, w = 440, cx = x + 1 + 28, cw = w - 2 - 56;
        UiCard(x, top, w, h, 16, C_CARD, 1, C_CARDB);
        float y = top + 1 + 28;
        UiText(UF_JP500, TR("Bank balance", "所持金"), cx, y, 14, C_MUTED, 0);
        UiTextLH(UF_BC700, Money(gSeason.money), cx, y + 22, 64, 66, gSeason.money >= 0 ? C_LIME : C_WARN, 0);
        y += 22 + 70 + 10;
        int pz = 0, co = 0, in = 0; for (int e = 0; e < SEASON_EVENTS; e++) { pz += gSeason.prize[e]; co += gSeason.cost[e]; in += gSeason.income[e]; }
        const char *L[4] = { TR("Prize money this season", "今季の賞金"), TR("Sponsor income", "スポンサーの収入"), TR("Costs (travel, team, practice)", "経費（遠征・チーム・練習）"), TR("Fixed cost every week", "毎週の固定費（コーチ・トレーナー）") };
        int V[4] = { pz, in, -co, -WeekFees() };
        for (int i = 0; i < 4; i++) {
            UiText(UF_JP400, L[i], cx, y, 14, C_TEXT, 0);
            UiTextR(UF_BC600, Money(V[i]), cx + cw, y - 1, 19, V[i] > 0 ? C_LIME : V[i] < 0 ? C_WARN : C_MUTED, 0);
            y += 34; if (i < 3) UiRect(cx, y - 8, cw, 1, C_CARDB);
        }
        y += 18;
        UiText(UF_JP500, TR("Recent weeks", "最近の週"), cx, y, 14, C_MUTED, 0); y += 28;
        int shown = 0;
        for (int e = (ev < SEASON_EVENTS ? ev : SEASON_EVENTS) - 1; e >= 0 && shown < 7; e--, shown++) {
            int net = gSeason.prize[e] + gSeason.income[e] - gSeason.cost[e];
            int r = gSeason.myRes[e];
            const char *what = (r == SR_SKIPPED || r == SR_INJURED || r == SR_NONE) ? (gSeason.prac[e] >= 0 ? SeasonPracticeName(gSeason.prac[e]) : TR("Rest", "休み")) : RoundShort(e);
            UiRound(cx, y + 4, 4, 30, 2, EV[e].tier == 0 ? C_GOLD : SurfC(EV[e].surface));
            UiText(UF_JP500, ShortName(EV[e].name), cx + 14, y, UiFitPx(UF_JP500, ShortName(EV[e].name), 14, cw * 0.55f, 10, 0), C_TEXT, 0);
            UiText(UF_JP400, what, cx + 14, y + 20, 12, C_MUTED, 0);
            UiTextR(UF_BC600, TextFormat("%s%s", net > 0 ? "+" : "", Money(net)), cx + cw, y + 6, 18, net >= 0 ? C_LIME : C_WARN, 0);
            y += 44;
        }
        if (!shown) UiText(UF_JP400, TR("No weeks played yet", "まだ記録はありません"), cx, y, 14, C_DIM, 0);
        if (gSeason.money < 0) UiText(UF_JP400, TR("In the red: you cannot hire a team", "赤字：チームを雇えない"), cx, bot - 1 - 24 - 20, 13, C_WARN, 0);
    }
    // 真ん中：チームと練習
    {
        float x = 520, w = 520, cx = x + 1 + 28, cw = w - 2 - 56;
        UiCard(x, top, w, h, 16, C_CARD, 1, C_CARDB);
        float y = top + 1 + 28;
        UiText(UF_JP500, TR("Team and preparation", "チームと準備"), cx, y, 14, C_MUTED, 0); y += 36;
        const char *key[4] = { "1", "2", "3", "A" };
        const char *lab[4] = { TR("Coach", "コーチ"), TR("Physio", "トレーナー"), TR("Weeks off", "大会に出ない週"), TR("Analyst", "分析担当") };
        const char *val[4] = { CoachName(gSeason.coach), gSeason.physio ? TR("Hired", "雇っている") : TR("None", "なし"), SeasonPracticeName(gSeason.practice), gSeason.analyst ? TR("Hired", "雇っている") : TR("None", "なし") };
        const char *fee[4] = {
            gSeason.coach ? TextFormat(TR("%s / week", "%s ／ 週"), Money(COACH_FEE[gSeason.coach % 3])) : TR("free", "費用なし"),
            gSeason.physio ? TextFormat(TR("%s / week", "%s ／ 週"), Money(PHYSIO_FEE)) : TR("free", "費用なし"),
            PracticeCost(gSeason.practice) ? TextFormat(TR("%s / week off", "休みの週に %s"), Money(PracticeCost(gSeason.practice))) : TR("free", "費用なし"),
            gSeason.analyst ? TextFormat(TR("%s / week", "%s ／ 週"), Money(ANALYST_FEE)) : TR("free", "費用なし") };
        const char *eff[4] = {
            gSeason.coach == 2 ? TR("Opponents a bit easier, growth +2 per match, court practice better", "相手が少し楽に・育成 +2／試合・コート練習の効果アップ")
            : gSeason.coach == 1 ? TR("Opponents a little easier, growth +1 per match", "相手がわずかに楽に・育成 +1／試合") : TR("Click or 1: hire a coach", "クリックか 1 でコーチを雇う"),
            gSeason.physio ? TR("Less fatigue, faster recovery, fewer injuries", "疲れがたまりにくい・回復が早い・けがが減る") : TR("Click or 2: hire a physio", "クリックか 2 でトレーナーを雇う"),
            gSeason.practice == PR_TRAIN ? TR("Recover less, gain growth points and feel for all courts", "回復は少なめ・育成ポイントと全コートの慣れ")
            : gSeason.practice == PR_SURFACE ? TR("Practise on the next event's court: first rounds feel easier", "次の大会のコートで練習：慣れて相手が少し楽に") : TR("Full rest: fatigue drops the most", "しっかり休む：疲れがいちばん戻る"),
            gSeason.analyst ? TR("Scouting report before each match; 'attack the weakness' works much better", "試合前に相手の特徴がわかる。作戦「弱点を突く」がよく効く") : TR("Click or A: hire an analyst", "クリックか A で分析担当を雇う") };
        for (int i = 0; i < 4; i++) {
            float rh = 92;
            bool hit = RowButton(A_TEAM0 + i, cx, y, cw, rh - 8, false);
            if (i < 3 && IsKeyPressed(KEY_ONE + i)) hit = true;
            if (i == 3 && IsKeyPressed(KEY_A)) hit = true;
            float kw = UiKeyChip(key[i], cx, y + 12, 13, C_MUTED, C_LINE, C_CARD, 1, 6, 1);
            UiText(UF_JP400, lab[i], cx + kw + 10, y + 12, 14, C_MUTED, 0);
            UiText(UF_JP700, val[i], cx, y + 38, 20, C_TEXT, 0);
            UiTextR(UF_BC600, fee[i], cx + cw, y + 40, 16, C_MUTED, 0);
            UiText(UF_JP400, eff[i], cx, y + 66, UiFitPx(UF_JP400, eff[i], 13, cw, 10, 0), C_DIM, 0);
            if (i < 3) UiRect(cx, y + rh - 4, cw, 1, C_CARDB);
            if (hit && !gSeason.finished) {
                if (i == 3) { gSeason.analyst = !gSeason.analyst && gSeason.money >= 0; SeasonSave(); }
                if (i == 0) { int nc = (gSeason.coach + 1) % 3; if (nc > 0 && gSeason.money < 0) nc = 0; SeasonSetCoach(nc); }
                if (i == 1) SeasonSetPhysio(!gSeason.physio && gSeason.money >= 0);
                if (i == 2) SeasonSetPractice(gSeason.practice + 1);
            }
            y += rh;
        }
        y += 6;
        UiText(UF_JP500, TR("Feel for each court", "コートへの慣れ"), cx, y, 14, C_MUTED, 0); y += 28;
        for (int sf = 0; sf < SURF_COUNT; sf++) {
            UiRound(cx, y + 6, 10, 10, 5, SurfC(sf));
            UiText(UF_JP500, SurfName(sf), cx + 18, y, 15, C_TEXT, 0);
            HubBar(cx + 110, y + 7, cw - 110 - 60, 8, gSeason.acclim[sf], SurfC(sf));
            UiTextR(UF_BC600, TextFormat("%d%%", (int)(gSeason.acclim[sf] * 100 + 0.5f)), cx + cw, y + 1, 17, C_TEXT, 0);
            y += 28;
        }
        if (ev < SEASON_EVENTS) {
            int ns = EV[ev].surface;
            UiText(UF_JP400, TextFormat(TR("Next: %s (%s). Playing and practising on a court builds feel; it fades on other courts.", "次は %s（%s）。そのコートで試合・練習すると慣れ、ほかのコートの間に薄れる"), ShortName(EV[ev].name), SurfName(ns)), cx, y + 6, UiFitPx(UF_JP400, TR("Next: XXXXXXXXXXXXXXXXXX (CLAY). Playing and practising on a court builds feel; it fades on other courts.", "次は XXXXXXXXXXXX（クレー）。そのコートで試合・練習すると慣れ、ほかのコートの間に薄れる"), 12, cw, 9, 0), C_DIM, 0);
        }
    }
    // 右：目標とスポンサー
    {
        float x = 1064, w = 480, cx = x + 1 + 28, cw = w - 2 - 56;
        UiCard(x, top, w, h, 16, C_CARD, 1, C_CARDB);
        float y = top + 1 + 28;
        UiText(UF_JP500, TextFormat(TR("Your goal for %d", "%d 年の目標"), SEASON_YEAR), cx, y, 14, C_MUTED, 0); y += 30;
        bool gm = GoalMet(gSeason.goalKind, gSeason.goalTarget);
        CheckMark(cx, y + 1, gm);
        const char *gt = SeasonGoalText(gSeason.goalKind, gSeason.goalTarget);
        UiText(UF_JP700, gt, cx + 32, y, UiFitPx(UF_JP700, gt, 17, cw - 32, 11, 0), C_TEXT, 0);
        UiText(UF_JP400, GoalNowText(gSeason.goalKind), cx + 32, y + 26, 13, gm ? C_LIME : C_MUTED, 0);
        y += 64; UiRect(cx, y, cw, 1, C_CARDB); y += 22;
        UiText(UF_JP500, TR("Sponsor", "スポンサー"), cx, y, 14, C_MUTED, 0); y += 30;
        if (gSeason.sponsor >= 0) {
            const Sponsor *sp = &SP[gSeason.sponsor];
            UiText(UF_BC700, sp->name, cx, y, UiFitPx(UF_BC700, sp->name, 30, cw, 16, 1), C_TEXT, 1); y += 40;
            UiText(UF_JP400, TextFormat(TR("%s every week", "毎週 %s"), Money(sp->weekly)), cx, y, 15, C_LIME, 0); y += 30;
            bool sm = GoalMet(sp->goal, sp->target);
            CheckMark(cx, y + 1, sm);
            const char *st = SeasonGoalText(sp->goal, sp->target);
            UiText(UF_JP700, st, cx + 32, y, UiFitPx(UF_JP700, st, 15, cw - 32, 10, 0), C_TEXT, 0);
            UiText(UF_JP400, TextFormat(TR("Bonus %s at the end of the year  ・  %s", "年末のボーナス %s ・ %s"), Money(sp->bonus), GoalNowText(sp->goal)), cx + 32, y + 24, 13, sm ? C_LIME : C_MUTED, 0);
            y += 60;
            if (sp->clause) UiText(UF_JP400, sp->clause == 1 ? TR("Clause: 2 incidents (broken racket, ball into the crowd) end the deal", "条件：ラケット破壊・観客席へ打つが 2 回で打ち切り") : TR("Clause: reputation below -20 ends the deal", "条件：評判が -20 より下がると打ち切り"), cx, y, UiFitPx(UF_JP400, TR("Clause: 2 incidents (broken racket, ball into the crowd) end the deal", "条件：ラケット破壊・観客席へ打つが 2 回で打ち切り"), 13, cw, 10, 0), C_WARN, 0);
            y += 28;
            UiText(UF_JP400, TR("Contracts last until the end of the season.", "契約はシーズンの終わりまで"), cx, y, 13, C_DIM, 0);
        } else {
            if (gSeason.dealEnded >= 0 && gSeason.dealEndWeek >= 0) { UiText(UF_JP400, TextFormat(TR("%s ended your contract", "%s に契約を打ち切られた"), SP[gSeason.dealEnded].name), cx, y, 13, C_WARN, 0); y += 26; }
            int no = 0;
            for (int k = 0; k < 3; k++) {
                int o = gSeason.offer[k]; if (o < 0) continue;
                const Sponsor *sp = &SP[o];
                float rh = 112;
                bool hit = RowButton(A_OFFER0 + k, cx, y, cw, rh - 8, false);
                if (IsKeyPressed(KEY_FOUR + k)) hit = true;
                float kw = UiKeyChip(TextFormat("%d", 4 + k), cx, y + 12, 13, C_MUTED, C_LINE, C_CARD, 1, 6, 1);
                UiText(UF_BC700, sp->name, cx + kw + 10, y + 9, UiFitPx(UF_BC700, sp->name, 22, cw - kw - 130, 12, 1), C_TEXT, 1);
                UiTextR(UF_BC600, TextFormat(TR("%s/wk", "%s／週"), Money(sp->weekly)), cx + cw, y + 12, 16, C_LIME, 0);
                const char *st = SeasonGoalText(sp->goal, sp->target);
                UiText(UF_JP400, TextFormat(TR("Goal: %s", "目標：%s"), st), cx, y + 44, UiFitPx(UF_JP400, TextFormat(TR("Goal: %s", "目標：%s"), st), 13, cw, 10, 0), C_TEXT, 0);
                UiText(UF_JP400, TextFormat(TR("Bonus %s%s", "ボーナス %s%s"), Money(sp->bonus), sp->clause == 1 ? TR("  ・  clean conduct clause", " ・ 態度の条件あり") : sp->clause == 2 ? TR("  ・  reputation clause", " ・ 評判の条件あり") : ""), cx, y + 68, 12, C_MUTED, 0);
                if (k < 2) UiRect(cx, y + rh - 4, cw, 1, C_CARDB);
                if (hit) SeasonAcceptOffer(k);
                y += rh; no++;
            }
            if (!no) UiText(UF_JP400, TR("No offers right now. A better ranking or reputation brings sponsors.", "今は申し出がない。順位や評判が上がると声がかかる"), cx, y, UiFitPx(UF_JP400, TR("No offers right now. A better ranking or reputation brings sponsors.", "今は申し出がない。順位や評判が上がると声がかかる"), 13, cw, 10, 0), C_DIM, 0);
            else UiText(UF_JP400, TR("Click or press 4-6 to sign. One sponsor at a time.", "クリックか 4〜6 で契約（1 社だけ）"), cx, bot - 1 - 24 - 20, 13, C_DIM, 0);
        }
    }
}

// ---- 年末の表彰 ----
static int sRetireArm = 0;
static void RankChart(float x, float y, float w, float h)
{
    // 週ごとの順位（上が 1 位）。対数の目盛り
    #define RY(r) (y + h * (logf((float)(r)) / logf(100.0f)))
    for (int k = 0; k < 4; k++) {
        static const int G[4] = { 1, 10, 30, 100 };
        float gy = RY(G[k]);
        UiRect(x, gy, w, 1, C_CARDB);
        UiTextR(UF_BC500, TextFormat("%d", G[k]), x - 6, gy - 9, 13, C_DIM, 0);
    }
    float px = -1, py = -1;
    int prev = gSeason.rankStart > 0 ? gSeason.rankStart : 100;
    for (int e = -1; e < SEASON_EVENTS; e++) {
        int r = e < 0 ? prev : (gSeason.rankAfter[e] > 0 ? gSeason.rankAfter[e] : prev);
        prev = r;
        float cx = x + w * (e + 1) / (float)SEASON_EVENTS, cy = RY(r < 1 ? 1 : r > 100 ? 100 : r);
        if (px >= 0) DrawLineEx((Vector2){ gUi.ox + px * gUi.s, gUi.oy + py * gUi.s }, (Vector2){ gUi.ox + cx * gUi.s, gUi.oy + cy * gUi.s }, 3.0f * gUi.s, C_LIME);
        if (e >= 0 && gSeason.myRes[e] == SR_WON) UiRound(cx - 5, cy - 5, 10, 10, 5, C_GOLD);
        px = cx; py = cy;
    }
    #undef RY
}
static int TabAwards(void)
{
    int act = 0, me = SeasonYou(), rk = SeasonRank(me);
    float top = 120, bot = 760;
    UiText(UF_BC700, TextFormat(TR("%d SEASON REVIEW", "%d 年シーズンの表彰"), SEASON_YEAR), 56, top - 4, 30, WHITE, 1);
    if (ReelCount() > 0 && LineButton(A_AW0 + 3, 1544 - 330, top - 10, 330, 46, 10, TextFormat(TR("Watch the highlights (%d)", "1 年のハイライト映像（%d 本）"), ReelCount()), 15, "H", false)) act = 7;
    top += 44;
    // 左：あなたの 1 年
    {
        float x = 56, w = 440, cx = x + 29, cw = w - 58;
        UiCard(x, top, w, bot - top, 16, C_CARD, 1, C_CARDB);
        float y = top + 26;
        UiText(UF_JP500, TR("Your year", "あなたの 1 年"), cx, y, 14, C_MUTED, 0);
        const char *rs = TextFormat("%d", rk);
        UiTextLH(UF_BC700, rs, cx, y + 20, 110, 110, rk == 1 ? C_GOLD : WHITE, 0);
        UiText(UF_BC500, OrdSuffix(rk), cx + UiTextW(UF_BC700, rs, 110, 0) + 8, y + 92, 28, C_MUTED, 0);
        UiText(UF_JP400, TextFormat(TR("started at #%d  ・  best #%d", "始めは %d 位 ・ 最高 %d 位"), gSeason.rankStart, gSeason.bestRank > 0 ? gSeason.bestRank : rk), cx, y + 140, 14, C_MUTED, 0);
        y += 176; UiRect(cx, y, cw, 1, C_CARDB); y += 16;
        int pz = 0; for (int e = 0; e < SEASON_EVENTS; e++) pz += gSeason.prize[e];
        const char *L[4] = { TR("Titles", "優勝"), TR("Grand Slams", "グランドスラム"), TR("Won-Lost", "勝敗"), TR("Prize money", "賞金") };
        const char *V[4] = { TextFormat("%d", gSeason.titles), TextFormat("%d", gSeason.slams), TextFormat("%d-%d", gSeason.wins, gSeason.losses), Money(pz) };
        for (int i = 0; i < 4; i++) {
            float sx = cx + (i % 2) * (cw / 2), sy = y + (i / 2) * 70;
            UiText(UF_JP400, L[i], sx, sy, 13, C_MUTED, 0);
            UiText(UF_BC700, V[i], sx, sy + 18, 32, i == 1 && gSeason.slams ? C_GOLD : C_TEXT, 0);
        }
        y += 150; UiRect(cx, y, cw, 1, C_CARDB); y += 18;
        UiText(UF_JP500, TR("Goals", "目標"), cx, y, 14, C_MUTED, 0); y += 28;
        bool gm = GoalMet(gSeason.goalKind, gSeason.goalTarget);
        CheckMark(cx, y, gm);
        const char *gt = SeasonGoalText(gSeason.goalKind, gSeason.goalTarget);
        UiText(UF_JP500, gt, cx + 32, y + 1, UiFitPx(UF_JP500, gt, 15, cw - 32, 10, 0), gm ? C_LIME : C_TEXT, 0);
        y += 36;
        if (gSeason.sponsor >= 0) {
            const Sponsor *sp = &SP[gSeason.sponsor];
            bool sm = GoalMet(sp->goal, sp->target);
            CheckMark(cx, y, sm);
            const char *st = TextFormat("%s: %s", sp->name, SeasonGoalText(sp->goal, sp->target));
            UiText(UF_JP500, st, cx + 32, y + 1, UiFitPx(UF_JP500, st, 15, cw - 32, 10, 0), sm ? C_LIME : C_TEXT, 0);
            UiText(UF_JP400, sm ? TextFormat(TR("Bonus %s paid", "ボーナス %s"), Money(sp->bonus)) : TR("No bonus", "ボーナスなし"), cx + 32, y + 24, 13, sm ? C_LIME : C_DIM, 0);
        } else UiText(UF_JP400, TR("No sponsor this year", "今年はスポンサーなし"), cx + 32, y + 1, 14, C_DIM, 0);
    }
    // 真ん中：順位の動きと優勝した大会
    {
        float x = 520, w = 520, cx = x + 29, cw = w - 58;
        UiCard(x, top, w, bot - top, 16, C_CARD, 1, C_CARDB);
        float y = top + 26;
        UiText(UF_JP500, TR("Ranking through the year", "1 年の順位の動き"), cx, y, 14, C_MUTED, 0);
        RankChart(cx + 30, y + 34, cw - 40, 220);
        y += 290;
        UiText(UF_JP500, TR("Trophies", "取ったトロフィー"), cx, y, 14, C_MUTED, 0); y += 28;
        int n = 0;
        for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.myRes[e] == SR_WON) {
            if (y > bot - 40) break;
            UiRound(cx, y + 3, 4, 24, 2, EV[e].tier == 0 ? C_GOLD : SurfC(EV[e].surface));
            UiText(EV[e].tier == 0 ? UF_JP700 : UF_JP500, EV[e].name, cx + 14, y + 2, UiFitPx(UF_JP500, EV[e].name, 15, cw - 140, 10, 0), EV[e].tier == 0 ? C_GOLD : C_TEXT, 0);
            UiTextR(UF_JP400, TierLong(EV[e].tier), cx + cw, y + 4, 12, C_MUTED, 0);
            y += 32; n++;
        }
        if (!n) UiText(UF_JP400, TR("No titles this year - next year!", "今年は優勝なし。来年こそ"), cx, y, 14, C_DIM, 0);
    }
    // 右：ツアーの表彰
    {
        float x = 1064, w = 480, cx = x + 29, cw = w - 58;
        UiCard(x, top, w, bot - top, 16, C_CARD, 1, C_CARDB);
        float y = top + 26;
        UiText(UF_JP500, TR("Tour awards", "ツアーの表彰"), cx, y, 14, C_MUTED, 0); y += 34;
        int ord[SEASON_POOL]; RankOrder(ord);
        int most = -1, mostN = 0;
        for (int i = 0; i < gSeason.n; i++) { int c = 0; for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.champ[e] == i) c++; if (c > mostN) { mostN = c; most = i; } }
        int gw = -1, gl = -1, gap = 0, ge = -1;
        for (int e = 0; e < SEASON_EVENTS; e++) if (gSeason.giantW[e] >= 0 && gSeason.giantWr[e] - gSeason.giantLr[e] > gap) { gap = gSeason.giantWr[e] - gSeason.giantLr[e]; gw = gSeason.giantW[e]; gl = gSeason.giantL[e]; ge = e; }
        int bw = -1, bwR = 999, bwE = -1;   // あなたのいちばんの勝ち
        for (int e = 0; e < SEASON_EVENTS; e++) for (int j = 0; j < gSeason.nM[e] && j < 8; j++) if (gSeason.mWon[e][j] && gSeason.mOppRank[e][j] > 0 && gSeason.mOppRank[e][j] < bwR) { bwR = gSeason.mOppRank[e][j]; bw = gSeason.mOpp[e][j]; bwE = e; }
        const char *T[4] = { TR("Year-end No.1", "年間 1 位"), TR("Most titles", "最多優勝"), TR("Upset of the year", "今季最大の番狂わせ"), TR("Your best win", "あなたのベストウィン") };
        char V[4][96], S[4][96];
        snprintf(V[0], 96, "%s", SeasonPlayerName(ord[0])); snprintf(S[0], 96, TR("%s pts", "%s ポイント"), Thousands(SeasonTotal(ord[0])));
        snprintf(V[1], 96, "%s", most >= 0 ? SeasonPlayerName(most) : "-"); snprintf(S[1], 96, TR("titles: %d", "%d 回優勝"), mostN);
        if (gw >= 0) { snprintf(V[2], 96, "%s", SeasonPlayerName(gw)); snprintf(S[2], 96, TR("#%d beat #%d %s at %s", "%d 位が %d 位の%sに勝利（%s）"), gSeason.giantWr[ge], gSeason.giantLr[ge], SeasonPlayerName(gl), ShortName(EV[ge].name)); }
        else { snprintf(V[2], 96, "-"); S[2][0] = 0; }
        if (bw >= 0) { snprintf(V[3], 96, "%s", SeasonPlayerName(bw)); snprintf(S[3], 96, TR("world #%d, at %s", "世界 %d 位に勝利（%s）"), bwR, ShortName(EV[bwE].name)); }
        else { snprintf(V[3], 96, "-"); S[3][0] = 0; }
        for (int i = 0; i < 4; i++) {
            UiText(UF_JP400, T[i], cx, y, 13, i == 0 ? C_GOLD : C_MUTED, 0);
            UiText(UF_JP700, V[i], cx, y + 20, UiFitPx(UF_JP700, V[i], 20, cw, 12, 0), (i == 0 && ord[0] == me) || (i == 1 && most == me) ? C_LIME : C_TEXT, 0);
            if (S[i][0]) UiText(UF_JP400, S[i], cx, y + 48, UiFitPx(UF_JP400, S[i], 13, cw, 9, 0), C_DIM, 0);
            y += 86; if (i < 3) UiRect(cx, y - 14, cw, 1, C_CARDB);
        }
        if (gSeason.rival >= 0) {   // 同期のライバル
            int rv = gSeason.rival;
            const char *rt = TextFormat(TR("Destined rival %s: #%d  ・  you %d-%d", "同期のライバル %s：%d 位 ・ 通算 %d 勝 %d 敗"), SeasonPlayerName(rv), SeasonRank(rv), gSeason.h2h[rv].w, gSeason.h2h[rv].l);
            UiText(UF_JP500, rt, cx, bot - 1 - 24 - 46, UiFitPx(UF_JP500, rt, 14, cw, 9, 0), UiHex(0xF2A0BE), 0);
        }
        UiText(UF_JP400, TR("Next year: players age, veterans retire and new faces join.", "来年：選手は年をとり、ベテランは引退し、新人が加わる"), cx, bot - 1 - 24 - 20, UiFitPx(UF_JP400, TR("Next year: players age, veterans retire and new faces join.", "来年：選手は年をとり、ベテランは引退し、新人が加わる"), 13, cw, 9, 0), C_DIM, 0);
    }
    // ボタン：次のシーズンへ・引退
    {
        float y = 780, h = 60, w = 600, x = 800 - w / 2 - 110;
        bool over = UiOver(x, y, w, h);
        float e = UiAnim(A_AW0, over);
        UiPushScale(x + w / 2, y + h / 2, 1.0f + 0.03f * e);
        UiRound(x, y, w, h, 12, UiLift(C_LIME, 0.22f * e));
        const char *l = DEMO_ONLY ? TR("Year 2 and beyond: get the full game", "2 年目からは製品版で（itch.io）") : TextFormat(TR("Start the %d season", "%d 年のシーズンへ"), SEASON_YEAR + 1);
        UiTextC(UF_JP700, l, x + w / 2, y + (h - UiTextH(UF_JP700, 20)) / 2, 20, C_BG, 0);
        UiPopScale();
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) act = DEMO_ONLY ? 9 : 4;
        if (DEMO_ONLY) UiText(UF_JP400, TR("The demo ends after the first season. In the full game your career goes on for years: rivals grow, players retire, legends are born.", "体験版のシーズンはここまで。製品版では何年でも続けられる：ライバルが育ち、選手が引退し、偉人が生まれる"), x, y - 17, 12, C_LIME, 0);
        float rx = x + w + 16, rw = 204;
        bool o2 = UiOver(rx, y, rw, h);
        float e2 = UiAnim(A_AW0 + 1, o2);
        UiCard(rx, y, rw, h, 12, UiLift(UiHex(0x121E30), 0.06f * e2), 1, sRetireArm ? C_WARN : UiLift(C_LINE, 0.3f * e2));
        const char *rl = sRetireArm ? TR("Press X again", "もう一度 X") : TR("Retire (X)", "引退する（X）");
        UiTextC(UF_JP500, rl, rx + rw / 2, y + (h - UiTextH(UF_JP500, 16)) / 2, 16, sRetireArm ? C_WARN : C_TEXT, 0);
        if ((o2 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_X)) { if (sRetireArm) act = 6; else sRetireArm = 1; }
        if (sRetireArm) UiText(UF_JP400, TR("Retiring ends this career and deletes the save (it stays in the hall of fame).", "引退するとこのキャリアは終わり、セーブは消える（殿堂には残る）"), x, y - 26, 13, C_WARN, 0);
        else if (gSeason.youAge >= 31) UiText(UF_JP400, TextFormat(TR("You are %d: recovery is slower and you tire faster. Retiring is an option.", "%d 歳：回復が遅く、疲れやすくなってきた。引退も選べる"), gSeason.youAge), x, y - 26, 13, C_GOLD, 0);
    }
    return act;
}

// ---- 選手：実績と殿堂 ----
static void TabHall(void)
{
    // 左：実績
    float x = 56, w = 900, cx = x + 29, cw = w - 58;
    UiCard(x, TAB_TOP, w, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    float y = TAB_TOP + 26;
    int got = 0; for (int i = 0; i < ACH_COUNT; i++) if (gCareer.ach & (1u << i)) got++;
    CardTitle(cx, y, TR("Achievements", "実績"), TextFormat(TR("%d of %d  ・  kept across all saves", "%d ／ %d ・ セーブを消しても残る"), got, ACH_COUNT), cx + cw);
    y += 34;
    float colW = (cw - 24) / 2, rowH = (TAB_BOT - 24 - y) / 9.0f;
    for (int i = 0; i < ACH_COUNT; i++) {
        bool on = (gCareer.ach & (1u << i)) != 0;
        float rx = cx + (i / 9) * (colW + 24), ry = y + (i % 9) * rowH;
        UiRound(rx, ry + 4, 30, 30, 8, on ? C_GOLD : UiHex(0x1C2738));
        UiTextC(UF_BC700, on ? "*" : TextFormat("%d", i + 1), rx + 15, ry + 4 + (30 - UiTextH(UF_BC700, 15)) / 2, 15, on ? C_BG : C_DIM, 0);
        UiText(on ? UF_JP700 : UF_JP500, AchName(i), rx + 42, ry + 2, 15, on ? C_TEXT : C_MUTED, 0);
        UiText(UF_JP400, AchDesc(i), rx + 42, ry + 24, UiFitPx(UF_JP400, AchDesc(i), 12, colW - 46, 9, 0), on ? C_MUTED : C_DIM, 0);
    }
    // 右：殿堂とこのセーブの年ごとの記録
    x = 980; w = 564; cx = x + 29; cw = w - 58;
    UiCard(x, TAB_TOP, w, TAB_BOT - TAB_TOP, 16, C_CARD, 1, C_CARDB);
    y = TAB_TOP + 26;
    CardTitle(cx, y, TR("This career", "このキャリア"), TextFormat(TR("year %d", "%d 年目"), gSeason.year + 1), cx + cw);
    y += 30;
    int pz = gSeason.cPrize; for (int e = 0; e < SEASON_EVENTS; e++) pz += gSeason.prize[e];
    UiText(UF_JP400, TextFormat(TR("Titles %d  ・  Grand Slams %d  ・  %d-%d  ・  prize %s", "優勝 %d ・ GS %d ・ %d 勝 %d 敗 ・ 賞金 %s"), gSeason.cTitles + gSeason.titles, gSeason.cSlams + gSeason.slams,
             gSeason.cWins + gSeason.wins, gSeason.cLosses + gSeason.losses, Money(pz)), cx, y, 14, C_TEXT, 0);
    y += 26;
    UiText(UF_JP400, TextFormat(TR("Best ranking #%d  ・  longest win streak %d", "最高順位 %d 位 ・ 最長連勝 %d"), gSeason.bestRank > 0 ? gSeason.bestRank : SeasonRank(SeasonYou()), gSeason.bestStreak), cx, y, 14, C_MUTED, 0);
    y += 30;
    for (int i = gSeason.nYears - 1, k = 0; i >= 0 && k < 5; i--, k++) {
        UiText(UF_BC600, TextFormat("%d", 2027 + i), cx, y, 17, C_MUTED, 0);
        UiText(UF_JP400, TextFormat(TR("#%d  ・  titles %d  ・  %d-%d  ・  %s", "%d 位 ・ 優勝 %d ・ %d 勝 %d 敗 ・ %s"), gSeason.yRank[i], gSeason.yTitles[i], gSeason.yWins[i], gSeason.yLosses[i], Money(gSeason.yPrize[i])), cx + 60, y + 1, 14, C_TEXT, 0);
        y += 26;
    }
    if (gSeason.nYears == 0) { UiText(UF_JP400, TR("Finish a season to see it here.", "シーズンを終えるとここに残る"), cx, y, 13, C_DIM, 0); y += 26; }
    y += 10; UiRect(cx, y, cw, 1, C_CARDB); y += 20;
    CardTitle(cx, y, TR("Hall of fame", "殿堂"), TextFormat(TR("best ranking ever #%d", "全セーブの最高順位 %d 位"), gCareer.bestRank > 0 ? gCareer.bestRank : 0), cx + cw);
    y += 30;
    for (int i = 0; i < gCareer.hofN && y < TAB_BOT - 40; i++) {
        const char *nm = gCareer.hof[i].name;
        UiText(UF_BC600, TextFormat("%d", gCareer.hof[i].year), cx, y, 16, C_MUTED, 0);
        UiText(UF_JP500, nm, cx + 60, y, UiFitPx(UF_JP500, nm, 14, 150, 10, 0), C_TEXT, 0);
        UiText(UF_JP400, TextFormat(TR("%s  #%d  ・  titles %d (%d GS)  ・  %d-%d", "%s %d 位 ・ 優勝 %d（GS %d）・ %d-%d"), gCareer.hof[i].women ? TR("W", "女子") : TR("M", "男子"), gCareer.hof[i].rank, gCareer.hof[i].titles, gCareer.hof[i].slams, gCareer.hof[i].wins, gCareer.hof[i].losses),
               cx + 220, y + 1, 13, gCareer.hof[i].rank == 1 ? C_GOLD : C_MUTED, 0);
        y += 26;
    }
    if (gCareer.hofN == 0) UiText(UF_JP400, TR("Finished seasons from every save are listed here.", "どのセーブでも、終えたシーズンがここに並ぶ"), cx, y, 13, C_DIM, 0);
}

// ---- 選手：歴代記録（このセーブの選手・引退した名選手・ほかのセーブの偉人） ----
typedef struct { char name[40]; int val; int tag; int gi; } RecRow;   // gi：偉人の番号（-1 = 現役）
static int sExhibSel = -1;   // エキシビションの相手を選んでいるところ（偉人の番号）
void SeasonSelectExhibition(int gi) { sExhibSel = gi; }   // 確かめる用   // tag：0 現役 1 あなた 2 このセーブで引退 3 別の時代 4 別の時代のあなた
static int CmpRec(const void *a, const void *b) { return ((const RecRow *)b)->val - ((const RecRow *)a)->val; }
static int TabRecords(void)
{
    int act = 0;
    float x = 56, w = 1488, h = TAB_BOT - TAB_TOP;
    UiCard(x, TAB_TOP, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 29, top = TAB_TOP + 26;
    CardTitle(cx, top, TR("All-time records", "歴代記録"), TR("this save's players, retired greats, and legends from your other saves", "このセーブの選手・引退した名選手・ほかのセーブの偉人"), x + w - 29);
    const char *T[3] = { TR("Most titles", "最多優勝"), TR("Most Grand Slams", "最多グランドスラム"), TR("Weeks at No.1", "1 位で迎えた週") };
    float colW = (w - 58 - 48) / 3.0f;
    int me = SeasonYou();
    for (int c = 0; c < 3; c++) {
        static RecRow rows[SEASON_POOL + GREAT_MAX]; int n = 0;
        for (int i = 0; i < gSeason.n; i++) {
            int v = c == 0 ? gSeason.pl[i].cT : c == 1 ? gSeason.pl[i].cS : gSeason.pl[i].w1;
            if (v > 0) { snprintf(rows[n].name, sizeof(rows[n].name), "%s", SeasonPlayerName(i)); rows[n].val = v; rows[n].tag = i == me ? 1 : 0; rows[n].gi = -1; n++; }
        }
        for (int i = 0; i < gCareer.nGreats; i++) {
            const Great *g = &gCareer.greats[i];
            if (g->women != gSeason.women) continue;
            bool same = g->id == gSeason.careerId;
            if (same && g->you) continue;   // 自分は今の値で出す
            int v = c == 0 ? g->titles : c == 1 ? g->slams : g->w1;
            if (v > 0) { snprintf(rows[n].name, sizeof(rows[n].name), "%s", g->name); rows[n].val = v; rows[n].tag = same ? 2 : g->you ? 4 : 3; rows[n].gi = i; n++; }
        }
        qsort(rows, n, sizeof(RecRow), CmpRec);
        float rx = cx + c * (colW + 24), ry = top + 40;
        UiText(UF_JP700, T[c], rx, ry, 17, C_TEXT, 0); ry += 34;
        if (n == 0) UiText(UF_JP400, TR("No records yet.", "まだ記録はない"), rx, ry, 14, C_DIM, 0);
        for (int k = 0; k < n && k < 15; k++) {
            const RecRow *r = &rows[k];
            if (r->gi >= 0) {   // 偉人：クリックでエキシビション
                bool over = UiOver(rx, ry - 2, colW, 30);
                if (over && sExhibSel < 0) UiRound(rx - 6, ry - 3, colW + 12, 30, 8, Fade(UiHex(0x2A1F45), 0.9f));
                if (over && sExhibSel < 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) sExhibSel = r->gi;
            }
            Color nc = r->tag == 1 ? C_LIME : r->tag >= 3 ? UiHex(0xC4A8FF) : r->tag == 2 ? C_MUTED : C_TEXT;
            UiTextR(UF_BC600, TextFormat("%d", k + 1), rx + 24, ry + 1, 16, k == 0 ? C_GOLD : C_DIM, 0);
            UiText(r->tag == 1 ? UF_JP700 : UF_JP500, r->name, rx + 36, ry, UiFitPx(UF_JP500, r->name, 15, colW - 36 - 150, 10, 0), nc, 0);
            const char *tg = r->tag == 1 ? TR("you", "あなた") : r->tag == 2 ? TR("retired", "引退") : r->tag == 3 ? TR("past era", "別の時代") : r->tag == 4 ? TR("you (past)", "過去のあなた") : TR("active", "現役");
            UiText(UF_JP400, tg, rx + colW - 140, ry + 2, 12, r->tag >= 3 ? UiHex(0xC4A8FF) : r->tag == 1 ? C_LIME : C_DIM, 0);
            UiTextR(UF_BC700, TextFormat("%d", r->val), rx + colW, ry - 1, 19, k == 0 ? C_GOLD : C_TEXT, 0);
            ry += 33;
        }
    }
    UiText(UF_JP400, TR("Greats are kept in your records file and appear in every save. Click a great (retired / past era) to play an exhibition.", "偉人（引退した名選手と過去のあなた）はどのセーブにも残る。偉人をクリックするとエキシビションで対戦できる"), cx, TAB_BOT - 24 - 20, 13, C_DIM, 0);
    if (sExhibSel >= 0 && sExhibSel < gCareer.nGreats) {   // エキシビションの確認
        const Great *g = &gCareer.greats[sExhibSel];
        UiRect(0, 0, 1600, 900, Fade(BLACK, 0.6f));
        float mx = 400, my = 230, mw = 800, mh = 420;
        UiCard(mx, my, mw, mh, 18, C_CARD, 2, UiHex(0xC4A8FF));
        UiText(UF_JP700, TR("EXHIBITION", "エキシビション"), mx + 44, my + 36, 15, UiHex(0xC4A8FF), 2);
        UiText(UF_BC700, g->name, mx + 44, my + 64, UiFitPx(UF_BC700, g->name, 48, mw - 88, 24, 1), WHITE, 1);
        UiText(UF_JP400, TextFormat(TR("%s  ・  titles %d  ・  Grand Slams %d  ・  weeks at No.1: %d", "%s ・ 優勝 %d ・ グランドスラム %d ・ 1 位の週 %d"), g->you ? TR("you, from another career", "別のキャリアのあなた") : g->id == gSeason.careerId ? TR("retired in this save", "このセーブで引退した名選手") : TR("a great from another era", "別の時代の偉人"), g->titles, g->slams, g->w1), mx + 44, my + 132, 16, C_MUTED, 0);
        UiText(UF_JP500, TextFormat(TR("Exhibition record: you %d-%d", "エキシビションの通算：%d 勝 %d 敗"), g->exW, g->exL), mx + 44, my + 196, 18, C_TEXT, 0);
        UiText(UF_JP400, TR("A one-off match outside the season: no points, no fatigue. Greats play like a Grand Slam finalist.", "シーズンの外の特別試合：ポイントも疲れもない。偉人はグランドスラムの決勝の相手くらい強い"), mx + 44, my + 236, UiFitPx(UF_JP400, TR("A one-off match outside the season: no points, no fatigue. Greats play like a Grand Slam finalist.", "シーズンの外の特別試合：ポイントも疲れもない。偉人はグランドスラムの決勝の相手くらい強い"), 14, mw - 88, 10, 0), C_DIM, 0);
        float bx = mx + 44, by = my + mh - 44 - 56, bw = 420;
        bool over = UiOver(bx, by, bw, 56);
        float e = UiAnim(A_AW0 + 4, over);
        UiRound(bx, by, bw, 56, 12, UiLift(UiHex(0xC4A8FF), 0.2f * e));
        UiTextC(UF_JP700, TR("Play the exhibition", "エキシビションを始める"), bx + bw / 2, by + (56 - UiTextH(UF_JP700, 19)) / 2, 19, C_BG, 0);
        if ((over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER)) { gExhibGreat = sExhibSel; sExhibSel = -1; act = 8; }
        UiTextR(UF_JP400, TR("Esc: cancel", "Esc：やめる"), mx + mw - 44, by + 18, 15, C_MUTED, 0);
    }
    return act;
}

// ---- 引退の画面（表彰から X を 2 回） ----
static int TabRetire(void)
{
    int act = 0, me = SeasonYou();
    UiCard(260, 130, 1080, 640, 18, C_CARD, 1, C_LINE);
    UiRoundTopBand(261, 131, 1078, 638, 17, 8, C_GOLD);
    float cx = 310, y = 172;
    UiText(UF_JP700, TR("RETIREMENT", "引退"), cx, y, 15, C_GOLD, 2); y += 30;
    UiText(UF_BC700, SeasonYouName(), cx, y, 56, WHITE, 1); y += 70;
    int yrs = gSeason.nYears + 1;   // 今のシーズンも数える
    UiText(UF_JP400, TextFormat(TR("%d seasons  ・  retiring at %d  ・  %s", "%d シーズン ・ %d 歳で引退 ・ %s"), yrs, gSeason.youAge, SeasonNationName(gSeason.nation)), cx, y, 17, C_MUTED, 0); y += 50;
    int pz = gSeason.cPrize; for (int e = 0; e < SEASON_EVENTS; e++) pz += gSeason.finished ? 0 : gSeason.prize[e];
    const char *L[6] = { TR("Titles", "優勝"), TR("Grand Slams", "グランドスラム"), TR("Best ranking", "最高順位"), TR("Weeks at No.1", "1 位の週"), TR("Won-Lost", "勝敗"), TR("Prize money", "賞金") };
    char V[6][40];   // TextFormat は同時に 4 つまでなので、自分の入れ物に書く
    snprintf(V[0], 40, "%d", gSeason.pl[me].cT); snprintf(V[1], 40, "%d", gSeason.pl[me].cS); snprintf(V[2], 40, "#%d", gSeason.bestRank > 0 ? gSeason.bestRank : SeasonRank(me));
    snprintf(V[3], 40, "%d", gSeason.pl[me].w1); snprintf(V[4], 40, "%d-%d", gSeason.cWins + (gSeason.finished ? 0 : gSeason.wins), gSeason.cLosses + (gSeason.finished ? 0 : gSeason.losses)); snprintf(V[5], 40, "%s", Money(pz));
    for (int i = 0; i < 6; i++) {
        float sx = cx + (i % 3) * 330, sy = y + (i / 3) * 90;
        UiText(UF_JP400, L[i], sx, sy, 14, C_MUTED, 0);
        UiText(UF_BC700, V[i], sx, sy + 20, 40, i == 1 && gSeason.pl[me].cS ? C_GOLD : C_TEXT, 0);
    }
    y += 200;
    if (gSeason.rival >= 0) { UiText(UF_JP500, TextFormat(TR("Rivalry with %s: %d-%d", "同期のライバル %s との通算：%d 勝 %d 敗"), SeasonPlayerName(gSeason.rival), gSeason.h2h[gSeason.rival].w, gSeason.h2h[gSeason.rival].l), cx, y, 17, UiHex(0xF2A0BE), 0); y += 36; }
    UiText(UF_JP400, TR("Your career joins the greats: it stays in the all-time records of every save.", "あなたのキャリアは偉人として残り、どのセーブの歴代記録にも載る"), cx, y, 15, C_LIME, 0);
    float by = 690, bw = 420, bx = 800 - bw / 2;
    bool over = UiOver(bx, by, bw, 56);
    float e = UiAnim(A_AW0 + 2, over);
    UiRound(bx, by, bw, 56, 12, UiLift(C_GOLD, 0.2f * e));
    UiTextC(UF_JP700, TR("Retire and end this career", "引退してキャリアを終える"), 800, by + (56 - UiTextH(UF_JP700, 19)) / 2, 19, C_BG, 0);
    if ((over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER)) act = 6;
    return act;
}

// ---- 組み合わせ表：分析担当の報告と作戦（1〜4） ----
void SeasonBracketExtras(const Tournament *t, int W, int y)
{
    if (!gSeason.active || !t || t->event < 0 || !t->active || t->playerOut || t->champion) return;
    int opp = TourOpponentPool(t);
    if (opp < 0) return;
    for (int k = 0; k < 4; k++) if (IsKeyPressed(KEY_ONE + k)) { gSeason.plan = k; SeasonSave(); }
    static const char *PE[4] = { "Normal", "Attack the weakness", "Play safe", "All-out attack" }, *PJ[4] = { "いつも通り", "弱点を突く", "守り重視", "攻撃重視" };
    char line[256]; int k = 0;
    k += snprintf(line + k, sizeof(line) - k, "%s", TR("Game plan: ", "作戦："));
    for (int i = 0; i < 4 && k < (int)sizeof(line) - 40; i++) k += snprintf(line + k, sizeof(line) - k, i == gSeason.plan ? "[%d %s]  " : " %d %s   ", i + 1, gLang == LANG_JA ? PJ[i] : PE[i]);
    int fs = 18, w = UiMeasureText(line, fs);
    {   // 下に帯（組み合わせ表の線と重ならないように）
        int bw = w + 60; if (bw < 760) bw = 760;
        DrawRectangleRounded((Rectangle){ (float)(W / 2 - bw / 2), (float)(y - (gSeason.analyst ? 34 : 8)), (float)bw, (float)(gSeason.analyst ? 92 : 64) }, 0.18f, 8, Fade(UiHex(0x0A111C), 0.92f));
    }
    UiDrawText(line, W / 2 - w / 2, y, fs, UiHex(0xC9F04A));
    const char *eff = gSeason.plan == 1 ? (gSeason.analyst ? TR("analyst's report: the opponent will be easier", "分析担当の報告どおり攻める：相手が楽になる") : TR("without an analyst the effect is small", "分析担当がいないので効き目は小さい"))
                    : gSeason.plan == 2 ? TR("fewer errors, but the opponent pushes you around", "ミスは減るが、相手に押される") : gSeason.plan == 3 ? TR("you push the opponent, but make more errors", "相手を押せるが、ミスが増える") : "";
    if (SeasonIsHome(t->event)) eff = eff[0] ? TextFormat("%s%s", eff, TR("  ・  home crowd behind you", " ・ 地元の声援")) : TR("home crowd behind you", "地元の声援が味方");
    if (eff[0]) UiDrawText(eff, W / 2 - UiMeasureText(eff, 15) / 2, y + 24, 15, Fade(LIGHTGRAY, 0.85f));
    if (gSeason.analyst) {
        const char *rp = TextFormat(TR("Scouting %s: %s", "分析（%s）：%s"), SeasonPlayerName(opp), ScoutReport(opp, t->surface));
        UiDrawText(rp, W / 2 - UiMeasureText(rp, 16) / 2, y - 26, 16, UiHex(0x9CC0FF));
    }
}

// ======================= 画像に保存：新聞の一面・キャリアカード（SNS に貼れるように） =======================
static void CardMsg(const char *m) { snprintf(sAchMsg, sizeof(sAchMsg), "%s", m); sAchT = GetTime(); }
static void DrawFrontPage(const NewsItem *it)
{
    UiRect(0, 0, 1600, 900, UiHex(0xF3EFE6));   // 新聞の紙の色
    Color ink = UiHex(0x15171C), sub = UiHex(0x5B5F68);
    UiTextC(UF_BC700, "THE SWEET SPOT TIMES", 800, 34, 60, ink, 3);
    UiRect(60, 112, 1480, 3, ink); UiRect(60, 120, 1480, 1, ink);
    int ev = it->ev >= 0 && it->ev < SEASON_EVENTS ? it->ev : 0;
    char place[96], month[32]; PlaceMonth(ev, place, sizeof(place), month, sizeof(month));
    UiText(UF_JP500, TextFormat(TR("%d  ・  %s  ・  %s", "%d 年 ・ %s ・ %s"), SEASON_YEAR, month, EV[ev].name), 60, 130, 16, sub, 0);
    UiTextR(UF_JP700, KindTag(it->kind), 1540, 130, 16, KindColor(it->kind).r > 200 && KindColor(it->kind).g > 200 ? ink : KindColor(it->kind), 1);
    int nt; const NewsTpl *tp = KindTpl(it->kind, &nt);
    char h[512], b[2048];
    NewsFill(it, gLang == LANG_JA ? tp[it->tpl % nt].hJa : tp[it->tpl % nt].hEn, h, sizeof(h));
    NewsFill(it, gLang == LANG_JA ? tp[it->tpl % nt].bJa : tp[it->tpl % nt].bEn, b, sizeof(b));
    float hy = 172 + WrapText(UF_JP700, h, 60, 172, 52, 1480, 62, ink, true) + 22;
    float pw = 900, ph = 900 - 60 - hy;
    if (ph > 520) ph = 520;
    DrawPhoto(it, 60, hy, pw, ph);
    WrapText(UF_JP400, b, 60 + pw + 40, hy, 21, 1480 - pw - 40, 34, ink, true);
    UiRect(60, 852, 1480, 1, sub);
    UiText(UF_JP400, TextFormat(TR("SWEET SPOT  ・  season %d  ・  %s", "SWEET SPOT ・ %d 年シーズン ・ %s"), SEASON_YEAR, SeasonYouName()), 60, 862, 15, sub, 0);
}
static void DrawCareerCard(void)
{
    int me = SeasonYou();
    UiRect(0, 0, 1600, 900, C_BG);
    HubBackdrop();
    UiCard(80, 70, 1440, 760, 24, C_CARD, 2, C_GOLD);
    UiText(UF_BC700, "SWEET SPOT", 130, 110, 30, WHITE, 2);
    UiTextR(UF_JP500, gSeason.retired ? TR("CAREER  -  RETIRED", "キャリア ・ 引退") : TextFormat(TR("CAREER  -  %d SEASONS", "キャリア ・ %d シーズン"), gSeason.nYears + 1), 1470, 116, 18, C_GOLD, 1);
    UiText(UF_BC700, SeasonYouName(), 130, 170, 110, WHITE, 2);
    UiText(UF_JP400, TextFormat(TR("%s  ・  age %d  ・  world #%d (best #%d)", "%s ・ %d 歳 ・ 世界 %d 位（最高 %d 位）"), SeasonNationName(gSeason.nation), gSeason.youAge, SeasonRank(me), gSeason.bestRank > 0 ? gSeason.bestRank : SeasonRank(me)), 135, 300, 24, C_MUTED, 0);
    int pz = gSeason.cPrize; for (int e = 0; e < SEASON_EVENTS; e++) pz += gSeason.prize[e];
    char V[6][40];
    snprintf(V[0], 40, "%d", gSeason.pl[me].cT); snprintf(V[1], 40, "%d", gSeason.pl[me].cS); snprintf(V[2], 40, "%d", gSeason.pl[me].w1);
    snprintf(V[3], 40, "%d-%d", gSeason.cWins + gSeason.wins, gSeason.cLosses + gSeason.losses); snprintf(V[4], 40, "%s", Money(pz));
    snprintf(V[5], 40, "%d / %d", __builtin_popcount(gCareer.ach), ACH_COUNT);
    const char *L[6] = { TR("Titles", "優勝"), TR("Grand Slams", "グランドスラム"), TR("Weeks at No.1", "1 位の週"), TR("Won-Lost", "勝敗"), TR("Prize money", "賞金"), TR("Achievements", "実績") };
    for (int i = 0; i < 6; i++) {
        float sx = 135 + (i % 3) * 460, sy = 380 + (i / 3) * 150;
        UiText(UF_JP400, L[i], sx, sy, 20, C_MUTED, 0);
        UiText(UF_BC700, V[i], sx, sy + 28, 72, i == 1 && gSeason.pl[me].cS ? C_GOLD : C_TEXT, 0);
    }
    if (gSeason.rival >= 0) UiText(UF_JP500, TextFormat(TR("Destined rival %s: %d-%d", "同期のライバル %s：%d 勝 %d 敗"), SeasonPlayerName(gSeason.rival), gSeason.h2h[gSeason.rival].w, gSeason.h2h[gSeason.rival].l), 135, 700, 24, UiHex(0xF2A0BE), 0);
    UiText(UF_JP400, TextFormat(TR("Season %d  ・  %s", "%d 年シーズン ・ %s"), SEASON_YEAR, SeasonRepName(gSeason.rep)), 135, 750, 18, C_DIM, 0);
}
// 描いた絵をファイルに書く。ブラウザ版はダウンロード
static void ExportCard(RenderTexture2D rt, const char *base)
{
    Image im = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&im);
    char name[96]; snprintf(name, sizeof(name), "%s_%d_%02d.png", base, SEASON_YEAR, gSeason.week);
    const char *dir = PhotoDir();
    char path[700];
    if (dir) snprintf(path, sizeof(path), "%s/%s", dir, name); else snprintf(path, sizeof(path), "%s", name);
    bool ok = ExportImage(im, path);
    UnloadImage(im);
#ifdef __EMSCRIPTEN__
    if (ok) EM_ASM({ try { var n = UTF8ToString($0); var d = FS.readFile(n); var a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([d], { type: 'image/png' })); a.download = n; a.click(); } catch (e) {} }, path);
#endif
    CardMsg(ok ? TextFormat(TR("Saved: %s", "画像を保存：%s"), path) : TR("Could not save the image", "画像を保存できなかった"));
}
// 描く前に呼ぶ（SeasonPhotoPrepare の後）
static void CardPrepare(int W, int H)
{
    if (sCardReq < 0) return;
    int kind = sCardReq; sCardReq = -1;
    if (kind == 0 && !sCardItemOk) return;
    RenderTexture2D rt = LoadRenderTexture(1600, 900);
    if (!rt.id) return;
    BeginTextureMode(rt);
    UiBegin(1600, 900, C_BG);
    if (kind == 0) DrawFrontPage(&sCardItem); else DrawCareerCard();
    EndTextureMode();
    ExportCard(rt, kind == 0 ? "sweetspot_news" : "sweetspot_career");
    UnloadRenderTexture(rt);
    (void)W; (void)H;
}

// ---- 記者会見 ----
int SeasonPressScreen(int W, int H, float time)
{
    (void)time;
    int act = 0;
    static int sel = 0;
    BeginDrawing();
    UiBegin(W, H, C_BG);
    HubBackdrop();
    float x = 260, y = 110, w = 1080, h = 680;
    UiCard(x, y, w, h, 18, C_CARD, 1, C_CARDB);
    UiRoundTopBand(x + 1, y + 1, w - 2, h - 2, 17, 8, sPress.won ? C_LIME : C_WARN);
    float cx = x + 48, cw = w - 96, cy = y + 40;
    int ev = sPress.ev >= 0 && sPress.ev < SEASON_EVENTS ? sPress.ev : 0;
    UiText(UF_JP700, TR("PRESS CONFERENCE", "記者会見"), cx, cy, 15, sPress.won ? C_LIME : C_WARN, 2);
    UiTextR(UF_JP400, TextFormat("%s ・ %s", EV[ev].name, EV[ev].court), cx + cw, cy + 1, 14, C_MUTED, 0);
    cy += 34;
    const char *opp = sPress.opp >= 0 ? SeasonPlayerName(sPress.opp) : "";
    const char *res = sPress.champ ? TR("Champion", "優勝") : sPress.won ? TR("Win", "勝利") : TR("Defeat", "敗戦");
    const char *sc = sPress.opp >= 0 ? gSeason.h2h[sPress.opp].lastScore : "";
    UiText(UF_BC700, TextFormat("%s  vs  %s", res, opp), cx, cy, 40, WHITE, 1);
    UiText(UF_BC600, sc, cx, cy + 50, 22, C_MUTED, 1);
    cy += 100;
    // 質問
    const char *nx = sPress.next >= 0 ? SeasonPlayerName(sPress.next) : "";
    char q[256];
    if (sPress.champ) snprintf(q, sizeof(q), TR("\"Congratulations on the title. What does this one mean to you?\"", "「優勝おめでとうございます。この優勝はあなたにとって何を意味しますか？」"));
    else if (sPress.won && sPress.next >= 0) snprintf(q, sizeof(q), TR("\"You beat %s. Next up is %s - what's your message?\"", "「%sに勝ちました。次は%sとの対戦ですが、ひと言お願いします」"), opp, nx);
    else if (sPress.won) snprintf(q, sizeof(q), TR("\"A big win over %s. How did you do it?\"", "「%sに大きな勝利です。勝因は？」"), opp);
    else if (sPress.kind == 1) snprintf(q, sizeof(q), TR("\"Some calls went against you today. Did they cost you the match?\"", "「今日は判定に泣かされた場面もありました。敗因はそこですか？」"));
    else snprintf(q, sizeof(q), TR("\"%s was too strong today. What was missing?\"", "「今日は%sが上でした。何が足りなかったと思いますか？」"), opp);
    UiText(UF_JP400, TR("Reporter", "記者"), cx, cy, 13, C_DIM, 0);
    WrapText(UF_JP700, q, cx, cy + 22, 22, cw, 30, C_TEXT, true);
    cy += 96;
    // 答え
    const char *lab[3], *quo[3], *eff[3];
    char qb[3][200];
    if (sPress.won) {
        lab[0] = TR("Praise the opponent", "相手をたたえる");
        snprintf(qb[0], 200, TR("\"%s is a great player. A few points went my way today.\"", "「%sは素晴らしい選手。今日はいくつかのポイントがこちらに転んだだけ」"), opp);
        eff[0] = TR("Reputation goes up", "評判が上がる");
        lab[1] = TR("Show confidence", "自信を見せる");
        snprintf(qb[1], 200, "%s", TR("\"Right now, nobody can beat me.\"", "「今の自分には誰も勝てない」"));
        eff[1] = TR("Reputation down a little - makes headlines", "評判が少し下がる・記事になる");
        lab[2] = sPress.next >= 0 ? TR("Taunt the next opponent", "次の相手を挑発する") : TR("Taunt the beaten opponent", "敗れた相手を挑発する");
        if (sPress.next >= 0) snprintf(qb[2], 200, TR("\"%s? I'm not worried. It will be quick.\"", "「%s？ 怖くない。すぐに終わらせる」"), nx);
        else snprintf(qb[2], 200, TR("\"%s talked a lot before the match. Not after.\"", "「%sは試合前はよくしゃべっていた。今は静かだ」"), opp);
        eff[2] = TR("Reputation goes down - grudge match next time you meet", "評判が下がる・次に当たると因縁の対決");
    } else {
        lab[0] = TR("Give credit", "相手をたたえる");
        snprintf(qb[0], 200, TR("\"No excuses. %s was better today. I'll learn from it.\"", "「言い訳はない。今日は%sが上だった。ここから学ぶ」"), opp);
        eff[0] = TR("Reputation goes up", "評判が上がる");
        lab[1] = TR("Blame the officials and the court", "判定・コートに文句を言う");
        snprintf(qb[1], 200, "%s", TR("\"That call changed the match. Everyone saw it.\"", "「あの判定で試合が変わった。みんな見ていたはずだ」"));
        eff[1] = TR("Reputation goes down - grudge with this player", "評判が下がる・この相手と因縁に");
        lab[2] = TR("Keep it short and leave", "短く答えて席を立つ");
        snprintf(qb[2], 200, "%s", TR("\"I need to reset. That's it.\"", "「切り替える。以上」"));
        eff[2] = TR("Reputation down a little", "評判が少し下がる");
    }
    for (int i = 0; i < 3; i++) { quo[i] = qb[i]; }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel = (sel + 2) % 3;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel = (sel + 1) % 3;
    int pick = -1;
    for (int i = 0; i < 3; i++) {
        float ry = cy + i * 104, rh = 92;
        bool over = UiOver(cx, ry, cw, rh);
        if (over && Vector2Length(GetMouseDelta()) > 0.0f) sel = i;
        float e = UiAnim(A_PRESS0 + i, over || sel == i);
        UiCard(cx, ry, cw, rh, 12, UiLift(UiHex(0x0E1726), 0.05f * e), 1, sel == i ? C_LIME : UiLift(C_LINE, 0.3f * e));
        float kw = UiKeyChip(TextFormat("%d", i + 1), cx + 20, ry + 16, 14, C_MUTED, C_LINE, UiHex(0x0E1726), 1, 7, 1);
        UiText(UF_JP700, lab[i], cx + 20 + kw + 12, ry + 13, 18, C_TEXT, 0);
        UiTextR(UF_JP400, eff[i], cx + cw - 20, ry + 16, 13, i == 0 ? C_LIME : C_WARN, 0);
        UiText(UF_JP400, quo[i], cx + 20, ry + 50, UiFitPx(UF_JP400, quo[i], 15, cw - 40, 10, 0), C_MUTED, 0);
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) pick = i;
        if (IsKeyPressed(KEY_ONE + i)) pick = i;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) pick = sel;
    if (GetTime() - sPress.t0 < 0.4) pick = -1;   // 試合の Enter が残っていても選ばない
    {
        const char *K[3] = { "1 / 2 / 3", "W / S", "ENTER" }, *L[3] = { TR("Answer", "答える"), TR("Select", "選ぶ"), TR("Confirm", "決める") };
        HubFooter(K, L, 3, "", "");
    }
    EndDrawing();
    if (pick >= 0) { PressApply(pick); sel = 0; act = 1; }
    return act;
}

// 確かめる用：シード（1〜8）がどこまで勝ち上がるか。各大会を reps 回ずつ自分なしで回して数える
void SeasonDebugSeedStats(FILE *f, int reps)
{
    static Tournament t;
    double reach[9][7] = { { 0 } }; int cnt[9] = { 0 };   // [シード][勝った数 0〜5 以上]
    double strSum[9] = { 0 };
    bool keep = gSeason.injLive; gSeason.injLive = false;
    for (int ev = 0; ev < SEASON_EVENTS; ev++) {
        if (EV[ev].tier == 3) continue;
        for (int r = 0; r < reps; r++) {
            int list[SEASON_POOL]; int n = AiEntrants(ev, list, true);
            if (n > EV[ev].size) n = EV[ev].size;
            BuildDraw(&t, ev, list, n);
            TourSimRest(&t);
            for (int i = 0; i < t.size; i++) if (t.seed[i] >= 1 && t.seed[i] <= 8) {
                int sd = t.seed[i], w = TourEntrantWins(&t, i);
                int need = t.rounds;   // 優勝に必要な勝ち数
                cnt[sd]++; strSum[sd] += SeasonPlayerStr(t.pool[i], t.surface);
                for (int k = 1; k <= 6; k++) if (w >= need - (6 - k) + 0 && need - (6 - k) >= 0) { }
                // 残りのラウンド数で数える：QF に出た = 優勝まで 3 勝残し
                if (w >= need - 3) reach[sd][0]++;   // 準々決勝に出た
                if (w >= need - 2) reach[sd][1]++;   // 準決勝
                if (w >= need - 1) reach[sd][2]++;   // 決勝
                if (w >= need)     reach[sd][3]++;   // 優勝
                if (w == 0)        reach[sd][4]++;   // 初戦負け
            }
            t.active = false;
        }
    }
    gSeason.injLive = keep;
    fprintf(f, "seed  str   1st-loss  QF    SF    F     W\n");
    for (int sd = 1; sd <= 8; sd++) if (cnt[sd])
        fprintf(f, "%4d  %4.1f  %5.1f%%  %4.1f%% %4.1f%% %4.1f%% %4.1f%%\n", sd, strSum[sd] / cnt[sd], 100 * reach[sd][4] / cnt[sd], 100 * reach[sd][0] / cnt[sd], 100 * reach[sd][1] / cnt[sd], 100 * reach[sd][2] / cnt[sd], 100 * reach[sd][3] / cnt[sd]);
}
void SeasonPressAnswer(int choice) { PressApply(choice < 0 ? 0 : choice > 2 ? 2 : choice); }   // 記者会見の答えを入れる（画面を使わずに）
// 確かめる用：今のニュースの一覧を文字で書き出す（見出しと本文）
int SeasonDebugNews(FILE *f)
{
    static NewsItem items[160];
    int n = BuildNews(gSeason.week, items, 160);
    for (int i = 0; i < n; i++) {
        int nt; const NewsTpl *tp = KindTpl(items[i].kind, &nt);
        char h[512], b[2048];
        NewsFill(&items[i], gLang == LANG_JA ? tp[items[i].tpl % nt].hJa : tp[items[i].tpl % nt].hEn, h, sizeof(h));
        NewsFill(&items[i], gLang == LANG_JA ? tp[items[i].tpl % nt].bJa : tp[items[i].tpl % nt].bEn, b, sizeof(b));
        fprintf(f, "[%s] w%d %s\n    %s\n", KindTag(items[i].kind), items[i].week, h, b);
    }
    return n;
}
// 戻り値 1 = 出る、2 = 休む、3 = タイトルへ、4 = 次のシーズンへ（表彰の後）、5 = すべての設定、6 = 引退（セーブを消す）
static int sTab = 0, sSub[5];   // タブ：0 ホーム 1 カレンダー 2 ランキング 3 選手 4 チーム（5 = 年末の表彰）。サブ：カレンダー 0 予定表 1 ニュース、選手 0 戦績 1 体調 2 対戦成績 3 実績
void SeasonSetTab(int t) { sTab = ((t % 7) + 7) % 7; }
void SeasonOpenNews(void) { sTab = 1; sSub[1] = 1; sNewsSel = 0; }   // ニュースのタブを開く（試合のあと、組み合わせ表から Esc で）
void SeasonSetSub(int t, int sub) { if (t == 1) sSub[t] = sub ? 1 : 0; if (t == 3) sSub[t] = ((sub % 5) + 5) % 5; }   // カレンダー・選手の中のページ
int SeasonScreen(int W, int H, float time)
{
    static int sel = 0;
    int act = 0, tab = sTab;
    int ev = gSeason.week;
    int me = SeasonYou(), myRank = SeasonRank(me);
    if (gSeason.finished && !gSeason.awardsSeen) { tab = 5; gSeason.awardsSeen = true; SeasonSave(); }   // シーズンが終わったら表彰を開く
    bool profKeys = sProfile >= 0 || sExhibSel >= 0;   // 選手のページが開いている間は、キーはページを閉じるだけ
    if (tab < 5 && !profKeys) {
        if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_RIGHT)) tab = (tab + 1) % 5;
        if (IsKeyPressed(KEY_LEFT)) tab = (tab + 4) % 5;
        if (IsKeyPressed(KEY_R)) tab = 2;
    }
    if (tab != 5) sRetireArm = 0;
    if (tab == 1 && (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_E))) sSub[tab] = 1 - sSub[tab];
    if (tab == 3 && IsKeyPressed(KEY_E)) sSub[3] = (sSub[3] + 1) % 5;   // 選手：戦績・体調・対戦成績・実績・歴代記録
    if (tab == 3 && IsKeyPressed(KEY_Q)) sSub[3] = (sSub[3] + 4) % 5;
    SeasonPhotoPrepare();   // ニュースの写真（BeginDrawing の前に、別の絵に描く）
    CardPrepare(W, H);      // 画像に保存（新聞の一面・キャリアカード）
    BeginDrawing();
    UiBegin(W, H, C_BG);
    HubBackdrop();
    int nh = HubHeader(tab >= 5 ? -1 : tab, myRank);
    if (nh >= 0) tab = nh;
    if (tab == 6) {   // ---- 引退 ----
        int a = TabRetire();
        if (a) { act = a; if (a == 6) { gSeason.retired = true; SaveYouGreat(); } }
        if (IsKeyPressed(KEY_F)) sCardReq = 1;
        const char *K[2] = { "ENTER", "F" }, *Lb[2] = { TR("Retire", "引退する"), TR("Save career card", "キャリアカードを保存") };
        HubFooter(K, Lb, 2, "ESC", TR("Not yet - back", "まだ続ける"));
    } else if (tab == 5) {   // ---- 年末の表彰 ----
        int a = TabAwards();
        if (a == 6) { a = 0; tab = 6; sRetireArm = 0; }   // 引退：まず引退の画面へ
        if (a) act = a;
        if (IsKeyPressed(KEY_ENTER) && tab == 5) act = DEMO_ONLY ? 9 : 4;
        if (IsKeyPressed(KEY_F)) sCardReq = 1;                       // キャリアカードを画像で
        if (IsKeyPressed(KEY_H) && ReelCount() > 0) act = 7;          // 1 年のハイライト映像
        const char *K[4] = { "ENTER", "H", "F", "X" }, *Lb[4] = { DEMO_ONLY ? TR("Full game", "製品版へ") : TR("Next season", "次のシーズンへ"), TR("Highlights", "ハイライト映像"), TR("Save career card", "キャリアカードを保存"), TR("Retire", "引退") };
        HubFooter(K, Lb, 4, "ESC", TR("Home", "ホームへ"));
    } else if (tab == 0) {   // ---- ホーム ----
        if (HubLeft(me, myRank, ev) == 1) tab = 2;
        int a = HubCenter(ev < SEASON_EVENTS ? ev : SEASON_EVENTS - 1, me, myRank, &sel);
        if (a) act = a;
        HubHistory(ev);
        int s5 = HubSettings(); if (s5) act = s5;
        HubUpcoming(ev);
        bool fin = gSeason.finished;
        int es = fin ? 0 : SeasonEntryStatus(ev);
        bool canEnter = !fin && es <= 1 && !gSeason.inEvent;
        if (canEnter && (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W))) { sel = sKeyFocus ? 1 - sel : sel; sKeyFocus = true; }
        if (Vector2Length(GetMouseDelta()) > 0.0f) sKeyFocus = false;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) act = fin ? 4 : gSeason.inEvent ? 1 : (canEnter && sel == 0) ? 1 : 2;
        if (act == 4) { act = 0; tab = 5; }   // 終わった後：表彰へ
        if (IsKeyPressed(KEY_S) && canEnter) act = 2;
        if (IsKeyPressed(KEY_T) && !fin) SeasonSetPractice(gSeason.practice + 1);   // 休む週の過ごし方
        const char *K[5] = { "ENTER", "S", "T", "R", "P" };
        const char *Lb[5] = { fin ? TR("Season review", "表彰へ") : gSeason.inEvent ? TR("Back to event", "大会の続き") : canEnter ? TR("Enter", "出場") : TR("Next week", "次の週へ"), SeasonPracticeName(gSeason.practice), TR("Rest / practice", "休み方"), TR("Ranking", "ランキング"), TR("Settings", "設定") };
        if (canEnter) HubFooter(K, Lb, 5, "ESC", TR("Save and quit to title", "保存してタイトルへ"));
        else { const char *K2[3] = { "ENTER", "R", "P" }, *L2[3] = { Lb[0], Lb[3], Lb[4] }; HubFooter(K2, L2, 3, "ESC", TR("Save and quit to title", "保存してタイトルへ")); }
    } else {   // ---- カレンダー・ランキング・選手 ----
        if (tab == 1) sSub[1] = SubTabs(TR("Schedule", "予定表"), TR("News", "ニュース"), sSub[1]);
        if (tab == 3) { const char *L3[5] = { TR("Record", "戦績"), TR("Condition", "体調"), TR("Head to head", "対戦成績"), TR("Achievements", "実績・殿堂"), TR("All-time", "歴代記録") }; sSub[3] = SubTabsN(L3, 5, sSub[3]); }
        if (tab == 4) TabTeam(ev);
        else if (tab == 1 && sSub[1] == 0) TabSchedule(ev, me);
        else if (tab == 1) TabNews(ev);
        else if (tab == 2) TabRanking(me, myRank, ev);
        else if (sSub[3] == 0) TabRecord(ev, me, myRank);
        else if (sSub[3] == 1) TabCondition();
        else if (sSub[3] == 2) TabH2H();
        else if (sSub[3] == 3) TabHall();
        else { int a = TabRecords(); if (a) act = a; }
        if (sProfile >= 0) DrawProfile(sProfile);   // 選手のページ（いちばん上に）
        if (!profKeys && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) tab = 0;   // ほかのタブで Enter：ホームへ
        if (tab == 4) { const char *K[3] = { "ENTER", "1 / 2 / 3", "4 / 5 / 6" }, *Lb[3] = { TR("Home", "ホーム"), TR("Team", "チーム"), TR("Sponsor", "スポンサー") }; HubFooter(K, Lb, 3, "ESC", TR("Home", "ホームへ")); }
        else if (tab == 1 && sSub[1] == 1) { const char *K[3] = { "ENTER", "Q / E", "F" }, *Lb[3] = { TR("Home", "ホーム"), TR("Switch", "切り替え"), TR("Save as image", "画像で保存") }; HubFooter(K, Lb, 3, "ESC", TR("Home", "ホームへ")); }
        else { const char *K[2] = { "ENTER", "Q / E" }, *Lb[2] = { TR("Home", "ホーム"), TR("Switch", "切り替え") }; HubFooter(K, Lb, tab == 2 ? 1 : 2, "ESC", TR("Home", "ホームへ")); }
    }
    if (tab != sTab) { sProfile = -1; sExhibSel = -1; }   // タブを変えたら閉じる
    sTab = tab;
    {   // Esc：ほかのタブならホームへ。ホームなら保存してタイトルへ。
        //   ホームに来たばかり（組み合わせ表・設定から Esc で戻った）のフレームは、同じ Esc が残っていることがあるので見ない
        static double lastShown = -10.0, arrived = -10.0;
        double now = GetTime();
        if (now - lastShown > 0.2) arrived = now;
        lastShown = now;
        if (profKeys && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_BACKSPACE))) { sProfile = -1; sExhibSel = -1; }   // 選手のページ・エキシビションの確認を閉じる
        else if (IsKeyPressed(KEY_ESCAPE) && now - arrived > 0.3) { if (sTab != 0) sTab = 0; else act = 3; }
    }
    {   // 実績を取った：上に少しのあいだ出す
        const char *am = SeasonAchToast();
        if (am[0]) {
            float tw = UiTextW(UF_JP700, am, 16, 0) + 48, tx = 800 - tw / 2;
            UiRound(tx, 96, tw, 36, 18, C_GOLD);
            UiTextC(UF_JP700, am, 800, 96 + (36 - UiTextH(UF_JP700, 16)) / 2, 16, C_BG, 0);
        }
    }
    (void)time;
    EndDrawing();
    return act;
}

// ======================= すべての設定（ホームの設定カードから開く。項目と変え方は main.c のメニューのまま、見た目だけハブに合わせる） =======================
#define MENU_ROW_H 50.0f
#define MENU_TOP   204.0f
static int MenuRowsPerCol(int n) { return (n + 1) / 2; }
Rectangle SeasonMenuRowRect(int i, int n)   // 項目 i の場所（画面のピクセル）。2 列
{
    int per = MenuRowsPerCol(n), col = i / per, row = i % per;
    float cw = (1488.0f - 2 - 56 - 24) / 2.0f;
    return UiR(56 + 1 + 28 + col * (cw + 24), MENU_TOP + row * MENU_ROW_H, cw, MENU_ROW_H - 8);
}
void SeasonMenuBackdrop(int W, int H, const char *title, const char *sub)
{
    UiBegin(W, H, C_BG);
    HubBackdrop();
    HubHeader(-1, SeasonRank(SeasonYou()));
    UiCard(56, 120, 1488, 724, 16, C_CARD, 1, C_CARDB);
    UiText(UF_JP700, title, 85, 146, 22, WHITE, 0);
    UiText(UF_JP400, sub, 85 + UiTextW(UF_JP700, title, 22, 0) + 16, 152, 13, C_MUTED, 0);
    const char *K[3] = { "W / S", "A / D", "ENTER" }, *L[3] = { TR("Select", "選ぶ"), TR("Change", "変える"), TR("Open / change", "開く・変える") };
    HubFooter(K, L, 3, "ESC", TR("Back to home", "ホームに戻る"));
}
// ハブの見た目の 1 行（HTML の座標）。bgA：選んでいない行の地の濃さ（タイトルの上は少し透かす）
static void HubRowAt(float x, float y, float cw, float h, int animId, const char *label, const char *value, bool sel, bool action, float px, float bgA, bool big)
{
    float e = UiAnim(animId, sel);
    UiPushScale(x + cw / 2, y + h / 2, 1.0f + 0.012f * e);
    Color bg = UiLift(UiHex(0x0E1726), 0.05f * e); bg.a = (unsigned char)(255 * fminf(1.0f, bgA + (1.0f - bgA) * e));
    UiRound(x, y, cw, h, 10, bg);
    if (e > 0.01f) UiRound(x, y + h * 0.2f, 3, h * 0.6f, 1.5f, Fade(C_LIME, e));
    float ap = px + 1;
    UiFontId lf = big ? UF_JP700 : UF_JP400;   // タイトルの項目は太く大きく
    float lp = big ? px * 1.25f : px;
    UiText(lf, label, x + 20, y + (h - UiTextH(lf, lp)) / 2, UiFitPx(lf, label, lp, cw * 0.48f, 11, 0), UiLift(big ? WHITE : C_TEXT, 0.4f * e), 0);
    float right = x + cw - 20;
    Color arr = UiLift(C_DIM, 0.5f * e);
    if (value && value[0]) {
        float vp = UiFitPx(UF_JP700, value, px, cw * 0.46f, 10, 0);
        if (!action) { UiTextR(UF_BC600, ">", right, y + (h - UiTextH(UF_BC600, ap)) / 2, ap, arr, 0); right -= UiTextW(UF_BC600, ">", ap, 0) + 10; }
        UiTextR(UF_JP700, value, right, y + (h - UiTextH(UF_JP700, vp)) / 2, vp, UiLift(sel ? C_LIME : C_TEXT, 0.3f * e), 0);
        right -= UiTextW(UF_JP700, value, vp, 0) + 10;
        if (!action) UiTextR(UF_BC600, "<", right, y + (h - UiTextH(UF_BC600, ap)) / 2, ap, arr, 0);
    } else UiTextR(UF_BC600, ">", right, y + (h - UiTextH(UF_BC600, ap)) / 2, ap, arr, 0);   // 開く項目
    UiPopScale();
}
void SeasonMenuRow(int i, int n, const char *label, const char *value, bool sel, bool action)
{
    int per = MenuRowsPerCol(n), col = i / per, row = i % per;
    float cw = (1488.0f - 2 - 56 - 24) / 2.0f, x = 56 + 1 + 28 + col * (cw + 24), y = MENU_TOP + row * MENU_ROW_H, h = MENU_ROW_H - 8;
    HubRowAt(x, y, cw, h, 50 + (i % 46), label, value, sel, action, 15, 1.0f, false);
}
// 前からのメニュー（タイトル・設定・一時停止など）：画面のピクセルの四角に、ハブと同じ見た目の行・枠を描く（先に UiScaleOnly）
void HubRowScreen(Rectangle r, int i, const char *label, const char *value, bool sel, bool action, float bgA, bool big)
{
    float x = (r.x - gUi.ox) / gUi.s, y = (r.y - gUi.oy) / gUi.s, w = r.width / gUi.s, h = r.height / gUi.s;
    HubRowAt(x, y, w, h, 200 + (i % 40), label, value, sel, action, Clamp(h * 0.36f, 13.0f, 22.0f), bgA, big);
}
void HubPanelScreen(Rectangle r, const char *title, const char *sub, bool center)
{
    float x = (r.x - gUi.ox) / gUi.s, y = (r.y - gUi.oy) / gUi.s, w = r.width / gUi.s, h = r.height / gUi.s;
    UiCard(x, y, w, h, 16, Fade(C_CARD, 0.96f), 1, C_CARDB);
    if (title && title[0]) {
        float tp = UiFitPx(UF_JP700, title, 30, w - 60, 16, 0);
        if (center) UiTextC(UF_JP700, title, x + w / 2, y + 26, tp, WHITE, 0); else UiText(UF_JP700, title, x + 30, y + 26, tp, WHITE, 0);
    }
    if (sub && sub[0]) {
        float sp = UiFitPx(UF_JP400, sub, 14, w - 60, 10, 0);
        if (center) UiTextC(UF_JP400, sub, x + w / 2, y + 74, sp, C_MUTED, 0); else UiText(UF_JP400, sub, x + 30, y + 74, sp, C_MUTED, 0);
    }
}
// タイトルのロゴ（画面のピクセルで左上）
void HubTitleLogo(int x, int y, int sizePx, const char *tag)
{
    float dx = (x - gUi.ox) / gUi.s, dy = (y - gUi.oy) / gUi.s, p = sizePx / gUi.s;
    UiText(UF_BC700, "SWEET SPOT", dx + 4, dy + 5, p, Fade(BLACK, 0.45f), 3);
    UiText(UF_BC700, "SWEET SPOT", dx, dy, p, C_GOLD, 3);
    float lw = UiTextW(UF_BC700, "SWEET SPOT", p, 3);
    UiRound(dx + 2, dy + p * 1.12f, lw * 0.22f, 4, 2, C_LIME);
    if (tag && tag[0]) UiText(UF_JP500, tag, dx + 2, dy + p * 1.12f + 16, p * 0.2f, C_TEXT, 0);
}

// 見どころだけプレイ：自動で進めるポイントでの自分の上乗せ（予想勝率・作戦・地元・準備・疲れから。-0.1〜0.1）
float SeasonPointEdge(const Tournament *t)
{
    if (!t || t->event < 0 || !gSeason.active) return 0.0f;
    int opp = TourOpponentPool(t);
    float e = opp >= 0 ? (PredPct(opp) - 50) / 100.0f * 0.10f : 0.0f;
    e += 0.5f * (SeasonMatchMods(t, NULL) + SeasonPrepBonus(t->surface)) - 0.04f * SeasonFatigueK();
    return Clamp(e, -0.06f, 0.06f);
}
void SeasonRequestCard(int kind) { sCardReq = kind; }   // 画像に保存（0 新聞の一面 1 キャリアカード）。次の画面の前に作る

// ======================= 相手の紹介（シーズンの試合の前、約 3 秒） =======================
//   main.c が 2 人の 3D（DrawShowcase）を描いてから呼ぶ。youScr・oppScr：2 人の頭の上（画面のピクセル）。left：残りの割合（1 → 0）
static void IntroSide(float x, float y, float w, int pi, bool right, float a)
{
    bool me = pi == SeasonYou();
    const SeasonPlayer *p = &gSeason.pl[pi];
    UiCard(x, y, w, 170, 16, Fade(C_CARD, 0.92f * a), 1, Fade(C_CARDB, a));
    float tx = right ? x + w - 28 : x + 28;
    #define ITXT(f, s, yy, px, c) do { if (right) UiTextR(f, s, tx, yy, px, Fade(c, a), 0); else UiText(f, s, tx, yy, px, Fade(c, a), 0); } while (0)
    const char *nick = SeasonNickname(pi);
    if (nick[0]) ITXT(UF_JP700, TextFormat(TR("\"%s\"", "「%s」"), nick), y + 18, 15, UiHex(0xC4A8FF));
    else ITXT(UF_JP700, me ? TR("YOU", "あなた") : TR("OPPONENT", "相手"), y + 18, 15, me ? C_LIME : C_MUTED);
    const char *nm = SeasonPlayerName(pi);
    ITXT(UF_BC700, nm, y + 40, UiFitPx(UF_BC700, nm, 44, w - 56, 22, 0), me ? C_LIME : WHITE);
    char l1[96];
    int rk = SeasonRank(pi);
    if (me) snprintf(l1, sizeof(l1), TR("World #%d  -  age %d  -  %s", "世界 %d 位 ・ %d 歳 ・ %s"), rk, gSeason.youAge, SeasonNationName(gSeason.nation));
    else if (p->style) snprintf(l1, sizeof(l1), TR("World #%d  -  age %d  -  %s", "世界 %d 位 ・ %d 歳 ・ %s"), rk, p->age, SeasonStyleName(p->style));
    else snprintf(l1, sizeof(l1), TR("World #%d  -  age %d", "世界 %d 位 ・ %d 歳"), rk, p->age);
    ITXT(UF_JP500, l1, y + 100, 16, C_TEXT);
    char l2[96];
    if (p->cT > 0) snprintf(l2, sizeof(l2), TR("Career titles %d (Grand Slams %d)", "通算優勝 %d（グランドスラム %d）"), p->cT, p->cS);
    else snprintf(l2, sizeof(l2), "%s", TR("No titles yet", "優勝はまだない"));
    ITXT(UF_JP400, l2, y + 130, 14, C_MUTED);
    #undef ITXT
}
void SeasonOppIntroDraw(const Tournament *t, float left, float tm)
{
    int opp = TourOpponentPool(t), me = SeasonYou();
    if (opp < 0 || opp >= gSeason.n) return;
    float a = fminf(1.0f, (1.0f - left) * 6.0f);   // 最初の 0.5 秒で出る
    UiScaleOnly(GetScreenWidth(), GetScreenHeight());
    UiRect(0, 0, 1600, 130, Fade(BLACK, 0.55f * a));
    UiRect(0, 600, 1600, 300, Fade(BLACK, 0.45f * a));
    // 上：大会と回戦
    const char *ev = SeasonEventName(t->event), *rd = TourRoundNameT(t, t->qualOpp >= 0 ? -1 : t->round);
    UiTextC(UF_JP500, ev, 800, 26, 18, Fade(C_MUTED, a), 0);
    UiTextC(UF_BC700, rd, 800, 52, 40, Fade(WHITE, a), 2);
    // 2 人の札
    float slide = (1.0f - a) * 80.0f;
    IntroSide(60 - slide, 640, 560, me, false, a);
    IntroSide(980 + slide, 640, 560, opp, true, a);
    // 真ん中：VS と対戦成績・予想勝率・因縁
    float pulse = 1.0f + 0.04f * sinf(tm * 6.0f);
    UiPushScale(800, 690, pulse);
    UiTextC(UF_BC700, "VS", 800, 640, 72, Fade(C_GOLD, a), 2);
    UiPopScale();
    const char *h2h = SeasonH2HText(opp);
    UiTextC(UF_JP500, h2h[0] ? h2h : TR("First meeting", "初対戦"), 800, 740, 16, Fade(C_TEXT, a), 0);
    UiTextC(UF_JP500, TextFormat(TR("Win chance %d%%", "予想勝率 %d%%"), SeasonPredPct(opp)), 800, 766, 15, Fade(C_LIME, a), 0);
    const char *rv = SeasonRivalText(opp);
    if (rv[0]) {
        float rp = UiFitPx(UF_JP700, rv, 16, 1000, 11, 0), rw = UiTextW(UF_JP700, rv, rp, 0) + 40;
        UiRound(800 - rw / 2, 150, rw, 36, 18, Fade(C_WARN, 0.9f * a));
        UiTextC(UF_JP700, rv, 800, 150 + (36 - UiTextH(UF_JP700, rp)) / 2, rp, Fade(C_BG, a), 0);
    }
    // 下：残り時間と案内
    UiRound(700, 826, 200, 4, 2, Fade(C_CARDB, a));
    UiRound(700, 826, 200 * Clamp(left, 0.0f, 1.0f), 4, 2, Fade(C_LIME, a));
    UiTextC(UF_JP400, TR("Enter / click: start now", "Enter / クリック：すぐ始める"), 800, 840, 13, Fade(C_DIM, a), 0);
}

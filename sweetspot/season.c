// SWEET SPOT — シーズン（1 年・21 大会）。製品版だけ
//   予定表から出る大会を選ぶ（休むこともできる）。ポイントはその大会の直近 1 回分（去年の分は、今年その大会が来ると入れ替わる）
//   ほかの選手も、自分が出ない大会を含めて全部の大会に出てポイントを取る（裏で結果を決める）
//   32 人（グランドスラム・マスターズ）は上位 28 人がそのまま本戦、16 人（500）は上位 14 人。足りなければ予選 1 試合
//   疲れ：試合でたまり、休むと戻る。たまりすぎるとけが（棄権して、次の大会を休む）
#include "game.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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
        case 20: *in = (Color){ 28, 30, 36, 255 };   *out = (Color){ 54, 58, 66, 255 }; return true;     // Naples Finals：黒 / 濃い灰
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

const char *SeasonPlayerName(int pi)
{
    if (pi < 0 || pi >= gSeason.n) return "";
    const SeasonPlayer *p = &gSeason.pl[pi];
    if (p->persona < 0) return YouName();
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
        float skip = tier == 0 ? 0.04f : tier == 1 ? (k < 5 ? 0.15f : 0.08f) : (k < 8 ? 0.65f : 0.25f);   // 500 は上位の選手ほど休む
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
    bool in[SEASON_POOL] = { 0 };
    for (int i = 0; i < t->nEnt; i++) {
        int pi = t->pool[i];
        if (pi < 0 || pi >= gSeason.n) continue;
        in[pi] = true;
        gSeason.pl[pi].pts[ev] = (short)EntrantPoints(ev, t, i);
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
    gSeason.runner[ev] = (ch >= 0 && f0 >= 0 && f1 >= 0) ? (short)t->pool[ch == f0 ? f1 : f0] : -1;
    gSeason.upset[ev] = -1;
    for (int i = 0; i < t->size; i++) if (t->seed[i] == 1) {
        int wins = 0;
        for (int r = 1; r <= t->rounds; r++) for (int j = 0; j < (t->size >> r); j++) if (t->ent[r][j] == i) wins = r;
        if (wins < t->rounds - 3 && t->size >= 16) gSeason.upset[ev] = (short)t->pool[i];
    }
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
    memset(&gSeason, 0, sizeof(gSeason));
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
        float base = 58.0f - 22.0f * (float)k / (SEASON_POOL - 12) + RandRange(-2.0f, 2.0f);   // 上は選手たちのすぐ下、100 位あたりは 36 くらい
        int fav = GetRandomValue(0, SURF_COUNT - 1);   // 得意なコート
        for (int s = 0; s < SURF_COUNT; s++) p->str[s] = base + (s == fav ? 3.0f : -1.5f) + RandRange(-1.5f, 1.5f);
        n++; k++;
    }
    gSeason.n = n;
    // 去年のポイント：全部の大会を自分なしで 1 回まわす（2 回まわして、ランキングを落ち着かせる）
    for (int pass = 0; pass < 2; pass++) for (int ev = 0; ev < SEASON_EVENTS; ev++) SimEventWithoutYou(ev);
    for (int ev = 0; ev < SEASON_EVENTS; ev++) gSeason.pl[0].pts[ev] = 0;   // 自分は去年のポイントなし（下から始める）
    for (int ev = 0; ev < SEASON_EVENTS; ev++) gSeason.myRes[ev] = SR_NONE;
    gSeason.week = 0; gSeason.fatigue = 0.0f;
    for (int i = 0; i < gSeason.n; i++) gSeason.pl[i].injUntil = -1;
    for (int e = 0; e < SEASON_EVENTS; e++) gSeason.injNews[e] = -1;
    gSeason.injLive = true;   // ここからはほかの選手もけがをする
    gSeason.rankStart = (short)SeasonRank(SeasonYou());
    SeasonSave();
}

// 出場の条件：0 = 本戦にそのまま、1 = 予選から、2 = 出られない（ファイナルの 8 人に入っていない）、3 = けがで休み
int SeasonEntryStatus(int ev)
{
    if (gSeason.injuryLeft > 0) return 3;
    int me = SeasonYou(), rank = SeasonRank(me);
    if (EV[ev].tier == 3) return rank <= 8 ? 0 : 2;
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
    gSeason.fatigue = fmaxf(0.0f, gSeason.fatigue - (rested ? 45.0f : 18.0f));   // 休むと大きく戻る
    if (rested && gSeason.injuryLeft > 0) gSeason.injuryLeft--;
    if (gSeason.week < SEASON_EVENTS) gSeason.rankAfter[gSeason.week] = (short)SeasonRank(SeasonYou());
    gSeason.week++;
    if (gSeason.week >= SEASON_EVENTS) gSeason.finished = true;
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
    t->active = false;
    Advance(false);
}
void SeasonSkip(void)
{
    int ev = gSeason.week;
    if (ev >= SEASON_EVENTS) return;
    SimEventWithoutYou(ev);
    gSeason.pl[SeasonYou()].pts[ev] = 0;
    gSeason.myRes[ev] = gSeason.injuryLeft > 0 ? SR_INJURED : SR_SKIPPED;
    Advance(true);
}

// ---- 疲れ・けが・育成（自分の試合ごと） ----
void SeasonAfterMatch(bool won, int pointsPlayed, int ev)
{
    gSeason.fatigue = fminf(100.0f, gSeason.fatigue + 4.0f + pointsPlayed * 0.10f);   // 3 セットで 15〜20、5 セットで 25〜35 くらい
    int sf = EV[ev].surface;
    if (won) { gSeason.wins++; gSeason.surfW[sf]++; } else { gSeason.losses++; gSeason.surfL[sf]++; }
    int fl = (int)strlen(gSeason.form);
    if (fl >= 10) { memmove(gSeason.form, gSeason.form + 1, 9); fl = 9; }
    gSeason.form[fl] = won ? 'W' : 'L'; gSeason.form[fl + 1] = 0;
    if (gYouPersona == 0) {   // 育成：自分の選手だけ
        int xp = won ? (EV[ev].tier == 0 ? 5 : 3) : 1;
        CustomAddXp(xp);
    }
    SeasonSave();
}
float SeasonFatigueK(void) { return Clamp01((gSeason.fatigue - 30.0f) / 70.0f); }
// 1 ポイントごと：疲れが 60 を超えると、けがの心配が出る（100 で 1 試合に 3〜4 割）
bool SeasonInjuryRoll(void)
{
    if (gSeason.fatigue <= 60.0f) return false;
    float x = (gSeason.fatigue - 60.0f) / 40.0f;
    return RandRange(0.0f, 1.0f) < 0.0028f * x * x;
}
void SeasonInjured(void) { gSeason.injuryLeft = 2; gSeason.fatigue = 50.0f; gSeason.injuries++; }

// ---- 対戦成績（H2H） ----
void SeasonRecordH2H(int opp, bool won, int ev, int round, const char *score)
{
    if (opp < 0 || opp >= gSeason.n) return;
    if (won) gSeason.h2h[opp].w++; else gSeason.h2h[opp].l++;
    gSeason.h2h[opp].lastEv = (signed char)ev; gSeason.h2h[opp].lastRound = (signed char)round; gSeason.h2h[opp].lastWon = won;
    snprintf(gSeason.h2h[opp].lastScore, sizeof(gSeason.h2h[opp].lastScore), "%s", score ? score : "");
    for (char *c = gSeason.h2h[opp].lastScore; *c; c++) if (*c == '\n') *c = ' ';
}
const char *SeasonH2HText(int opp)
{
    if (opp < 0 || opp >= gSeason.n) return "";
    int w = gSeason.h2h[opp].w, l = gSeason.h2h[opp].l;
    if (w + l == 0) return TR("First meeting", "初対戦");
    return TextFormat(TR("Head to head: %d-%d", "対戦成績：%d 勝 %d 敗"), w, l);
}

// ---- 保存（sweetspot_season.txt） ----
// セーブは 3 つ（sweetspot_season_1.txt〜_3.txt）。自分の選手（能力・育成・見た目）もセーブごとに持つ
static int sSlot = 1;
bool gSeasonOwnsCustom = false;   // シーズン中は自分の選手をセーブの方に保存する（ふだんの自分の選手のファイルは書かない）
void SeasonSetSlot(int slot) { sSlot = slot < 1 ? 1 : slot > SEASON_SLOTS ? SEASON_SLOTS : slot; }
int  SeasonGetSlot(void) { return sSlot; }
static const char *SlotFile(int slot) { return TextFormat("sweetspot_season_%d.txt", slot); }
#define SEASON_FILE SlotFile(sSlot)
void SeasonSave(void)
{
    char fname[64]; snprintf(fname, sizeof(fname), "%s", SEASON_FILE);
    FILE *f = fopen(fname, "w");
    if (!f) return;
    {   // 一覧用のまとめ（読み込まずにセーブを選ぶ画面に出す）と、自分の選手
        int me = SeasonYou();
        fprintf(f, "v=2\nsummary=%d %d %d %d %d\n", gSeason.week, SeasonRank(me), SeasonTotal(me), gSeason.titles, gSeason.finished);
        fprintf(f, "cp=%d %d %d %d %d %d %d %d %d %d", gCustom.lv[0], gCustom.lv[1], gCustom.lv[2], gCustom.lv[3], gCustom.lv[4], gCustom.lv[5], gCustom.heightCm, gCustom.type, gCustom.lefty, gCustom.oneHanded);
        for (int k = 0; k < CPL_COUNT; k++) fprintf(f, " %d", gCustom.look[k]);
        fprintf(f, " %d %d\nname=%s\n", gCustom.xp, gCustom.bonus, gPlayerName[0] ? gPlayerName : "-");
        for (int i = 0; i < gSeason.n; i++) if (gSeason.h2h[i].w + gSeason.h2h[i].l > 0)
            fprintf(f, "h%d=%d %d %d %d %d %s\n", i, gSeason.h2h[i].w, gSeason.h2h[i].l, gSeason.h2h[i].lastEv, gSeason.h2h[i].lastRound, gSeason.h2h[i].lastWon, gSeason.h2h[i].lastScore[0] ? gSeason.h2h[i].lastScore : "-");
    }
    fprintf(f, "ai=%d\nstyle=%d\nwomen=%d\nlength=%d\nweek=%d\nfatigue=%.1f\ninjury=%d\ntitles=%d\nslams=%d\nfinished=%d\nyou=%d\nn=%d\n",
            gSeason.aiLevel, gSeason.style, gSeason.women, gSeason.lengthMode, gSeason.week, gSeason.fatigue, gSeason.injuryLeft, gSeason.titles, gSeason.slams, gSeason.finished, gSeason.youPersona, gSeason.n);
    for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, "res%d=%d %d\nev%d=%d %d %d %d %d\n", e, gSeason.myRes[e], gSeason.myPts[e], e, gSeason.champ[e], gSeason.runner[e], gSeason.upset[e], gSeason.rankAfter[e], gSeason.injNews[e]);
    fprintf(f, "record=%d %d %d %d %d %d %d %d %d %d\nform=%s\n", gSeason.wins, gSeason.losses, gSeason.surfW[0], gSeason.surfW[1], gSeason.surfW[2], gSeason.surfL[0], gSeason.surfL[1], gSeason.surfL[2], gSeason.injuries, gSeason.rankStart, gSeason.form[0] ? gSeason.form : "-");
    for (int i = 0; i < gSeason.n; i++) {
        const SeasonPlayer *p = &gSeason.pl[i];
        fprintf(f, "p%d=%d %d %d %.2f %.2f %.2f", i, p->persona, p->fn, p->ln, p->str[0], p->str[1], p->str[2]);
        for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, " %d", p->pts[e]);
        fprintf(f, " %d\n", p->injUntil);
    }
    fclose(f);
    StorePersist(fname);
}
bool SeasonLoad(void)
{
    char fname[64]; snprintf(fname, sizeof(fname), "%s", SEASON_FILE);
    StoreRestore(fname);
    FILE *f = fopen(fname, "r");
    if (!f) return false;
    memset(&gSeason, 0, sizeof(gSeason));
    char line[1024];
    int ver = 0;
    while (fgets(line, sizeof(line), f)) {
        int i, a, b; float x;
        if (sscanf(line, "v=%d", &a) == 1) ver = a;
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
                { int v; p->injUntil = sscanf(s, "%d", &v) == 1 ? (signed char)v : -1; }
            }
        }
    }
    fclose(f);
    if (ver < 2) { memset(&gSeason, 0, sizeof(gSeason)); CustomLoad(); return false; }   // 前の形のセーブ（48 人）は続けられない
    gSeason.active = gSeason.n > 0;
    gSeason.injLive = true;
    if (gSeason.active) gSeasonOwnsCustom = true;
    return gSeason.active;
}
// セーブの一覧：0 = 空き、1 = あり（info に「9 週目・17 位・2,045 ポイント」など）
int SeasonSlotInfo(int slot, char *info, int n)
{
    const char *fname = SlotFile(slot);
    char fn[64]; snprintf(fn, sizeof(fn), "%s", fname);
    StoreRestore(fn);
    FILE *f = fopen(fn, "r");
    info[0] = 0;
    if (!f) return 0;
    char line[256]; int ver = 0, wk = 0, rk = 0, pts = 0, ti = 0, fin = 0, women = 0, got = 0;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "v=%d", &ver) == 1) continue;
        if (sscanf(line, "summary=%d %d %d %d %d", &wk, &rk, &pts, &ti, &fin) == 5) got = 1;
        if (sscanf(line, "women=%d", &women) == 1) break;
    }
    fclose(f);
    if (ver < 2 || !got) { snprintf(info, n, "%s", TR("old save (cannot continue)", "古いセーブ（続けられない）")); return 0; }
    if (fin) snprintf(info, n, TR("%s - season complete, #%d", "%s・シーズン終了・%d 位"), women ? TR("Women", "女子") : TR("Men", "男子"), rk);
    else snprintf(info, n, TR("%s - week %d, #%d, %d pts, %d titles", "%s・%d 週目・%d 位・%d ポイント・優勝 %d"), women ? TR("Women", "女子") : TR("Men", "男子"), wk + 1, rk, pts, ti);
    return 1;
}
bool SeasonSaveExists(void) { char tmp[96]; return SeasonSlotInfo(sSlot, tmp, sizeof(tmp)) == 1; }
void SeasonDelete(void) { char fn[64]; snprintf(fn, sizeof(fn), "%s", SEASON_FILE); remove(fn); StorePersist(fn); gSeason.active = false; }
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
static int WeekNews(int w, const char **out, Color *col, int max)
{
    int n = 0, me = SeasonYou();
    const Color cRed = UiHex(0xF0907A), cBlue = UiHex(0x9CC0FF), cOrange = UiHex(0xD9733B), cGreen = UiHex(0xC9F04A), cGold = UiHex(0xE8C24A), cText = UiHex(0xE8EDF5), cMuted = UiHex(0x8A97AB);   // ハブの色
    static char buf[8][256];   // 行ごとに自分の置き場に書く（TextFormat の置き場は 4 つしかなく、後で上書きされていた）
    #define ADD(c, ...) do { if (n < max && n < 8) { snprintf(buf[n], sizeof(buf[n]), __VA_ARGS__); out[n] = buf[n]; col[n] = c; n++; } } while (0)
    int r = gSeason.myRes[w];
    if (r == SR_WON) ADD(cGold, TR("%s: YOU WIN THE TITLE! (+%d)", "%s：あなたが優勝！（+%d）"), EV[w].name, gSeason.myPts[w]);
    else if (r == SR_RETIRED) ADD(cRed, TR("%s: you retired injured. Out for 2 events.", "%s：けがで棄権。2 大会休むことに"), EV[w].name);
    else if (r != SR_NONE && r != SR_SKIPPED && r != SR_INJURED) ADD(cBlue, TR("%s: you %s (+%d)", "%s：あなたは%s（+%d）"), EV[w].name, ResText(w), gSeason.myPts[w]);
    if (gSeason.champ[w] >= 0 && gSeason.champ[w] != me)
        ADD(cText, TR("%s: %s wins, beating %s in the final", "%s：%s が優勝（決勝で %s を破る）"), EV[w].name, SeasonPlayerName(gSeason.champ[w]), gSeason.runner[w] >= 0 ? SeasonPlayerName(gSeason.runner[w]) : "-");
    if (gSeason.upset[w] >= 0) ADD(cOrange, TR("Upset: top seed %s goes out early in %s", "波乱：第 1 シードの %s が %s で早々に敗退"), SeasonPlayerName(gSeason.upset[w]), EV[w].name);
    if (gSeason.injNews[w] >= 0) ADD(cRed, TR("Injury: %s (#%d) withdraws from %s", "けが：%s（%d 位）が %s を欠場"), SeasonPlayerName(gSeason.injNews[w]), SeasonRank(gSeason.injNews[w]), EV[w].name);
    int before = w > 0 ? gSeason.rankAfter[w - 1] : gSeason.rankStart, after = gSeason.rankAfter[w];
    if (after > 0 && before > 0 && after < before) ADD(cGreen, TR("Your ranking rises to #%d (up %d)", "あなたのランキングが %d 位に上がった（%d つ上）"), after, before - after);
    else if (after > 0 && before > 0 && after > before) ADD(cMuted, TR("Your ranking drops to #%d", "あなたのランキングは %d 位に下がった"), after);
    #undef ADD
    return n;
}
// ======================= シーズンのハブ（release/mock/Main.dc.html の再現） =======================
//   座標・大きさ・色は HTML の値のまま（1600×900）。UiBegin が画面に合わせて縮める
#define SEASON_YEAR 2027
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
    float x = 56 + lw + 14 + UiTextW(UF_BC500, sy, 20, 1) + 40;
    const char *NAV[4] = { TR("Home", "ホーム"), TR("Calendar", "カレンダー"), TR("Ranking", "ランキング"), TR("Player", "選手") };
    for (int i = 0; i < 4; i++) {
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
    UiTextR(UF_JP400, gSeason.injuryLeft > 0 ? TR("Injured", "けが") : TR("Fatigue", "疲れ"), 1476, 28, 13, C_MUTED, 0);
    UiRound(1316, 53, 160, 6, 3, UiHex(0x1C2738));
    float fw = fmaxf(160.0f * Clamp01(f / 100.0f), 6.0f);
    UiRound(1316, 53, fw, 6, 3, fc);
    UiCard(1492, 17.5f, 52, 52, 26, UiHex(0x16233A), 2, C_LIME);
    const char *rk = TextFormat("%d", myRank);
    UiTextC(UF_BC700, rk, 1518, 31.5f, 20, C_TEXT, 0);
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
    const char *rk = TextFormat("%d", myRank);
    UiTextLH(UF_BC700, rk, 85, 173, 136, 136, WHITE, 0);
    UiText(UF_BC500, TR("th", "位"), 85 + UiTextW(UF_BC700, rk, 136, 0) + 8, 263, 32, C_MUTED, 0);
    UiText(UF_BC600, TextFormat("%s PTS", Thousands(SeasonTotal(me))), 85, 313, 28, C_LIME, 0);
    UiRect(85, 374.6f, 282, 1, C_CARDB);
    UiText(UF_JP400, TR("Titles this season", "今季の優勝"), 85, 404, 13, C_MUTED, 0);
    UiText(UF_BC700, TextFormat("%d", gSeason.titles), 85, 423, 40, C_TEXT, 0);
    UiText(UF_JP400, TR("Points to defend", "守るポイント"), 234, 404, 13, C_MUTED, 0);
    UiText(UF_BC700, TextFormat("%d", ev < SEASON_EVENTS ? gSeason.pl[me].pts[ev] : 0), 234, 423, 40, C_TEXT, 0);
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
    // 疲れの注意
    if (!fin && es <= 1 && gSeason.fatigue >= 65.0f) UiText(UF_JP400, TR("You are worn out - injury risk is high", "かなり疲れている - けがの危険が高い"), x, 572, 14, C_GOLD, 0);
    // ボタン
    bool canEnter = !fin && es <= 1;
    if (!canEnter) *sel = 0;
    float by = 611, bh = 64;
    float pw = canEnter ? w - 180 - 14 : w;
    const char *pl = fin ? TR("Finish season", "シーズンを終える") : canEnter ? TR("Enter", "出場する") : TR("Next week", "次の週へ");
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
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) act = fin ? 4 : canEnter ? 1 : 2;
        if (over && Vector2Length(GetMouseDelta()) > 0.0f) *sel = 0;
    }
    if (canEnter) {   // 休む
        float rx = x + pw + 14, rw = 180;
        bool over = UiOver(rx, by, rw, bh);
        float e = UiAnim(A_REST, over || (sKeyFocus && *sel == 1));
        UiPushScale(rx + rw / 2, by + bh / 2, 1.0f + 0.03f * e);
        UiCard(rx, by, rw, bh, 12, UiLift(UiHex(0x121E30), 0.06f * e), 1, UiLift(C_LINE, 0.3f * e));
        const char *rl = TR("Rest", "休む");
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
    UiCard(1164, 120, 380, 313, 16, C_CARD, 1, C_CARDB);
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
    float x = 1164, y = 457, w = 380, h = 256;
    UiCard(x, y, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 28, cw = w - 2 - 56, top = y + 1 + 24;
    UiText(UF_JP500, TR("Settings", "設定"), cx, top, 14, C_MUTED, 0);
    static const char *LV_EN[3] = { "Easy", "Normal", "Pro" }, *LV_JA[3] = { "やさしい", "ふつう", "プロ" };
    const char *lab[3] = { TR("AI level", "AI の強さ"), TR("Style", "難しさ"), TR("Match length", "試合の長さ") };
    const char *val[3] = {
        gLang == LANG_JA ? LV_JA[gSeason.aiLevel % 3] : LV_EN[gSeason.aiLevel % 3],
        gSeason.style == STYLE_CASUAL ? TR("Casual", "カジュアル") : TR("Real", "リアル"),
        gSeason.lengthMode == 1 ? TR("1 set", "1セット") : gSeason.lengthMode == 2 ? TR("Tiebreak", "タイブレーク") : TR("Real (Bo3 / Bo5)", "現実（3・5セット）"),
    };
    const char *keys[3] = { "L", "C", "M" };
    float ry = top + 20.3f + 8;
    for (int i = 0; i < 3; i++) {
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
        if (IsKeyPressed(i == 0 ? KEY_L : i == 1 ? KEY_C : KEY_M)) ch = 1;
        if (ch) {
            if (i == 0) gSeason.aiLevel = (gSeason.aiLevel + 3 + ch) % 3;
            if (i == 1) gSeason.style = gSeason.style == STYLE_CASUAL ? STYLE_REAL : STYLE_CASUAL;
            if (i == 2) gSeason.lengthMode = (gSeason.lengthMode + 3 + ch) % 3;
            SeasonSave();
        }
        if (i < 2) UiRect(cx, ry + rh - 1, cw, 1, C_CARDB);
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
        UiText(UF_JP400, TextFormat("%s ・ %s ・ %s ・ %s", month, TierLong(EV[e].tier), SurfName(EV[e].surface), TextFormat(TR("%d players", "%d人"), EV[e].size)), rx + 18, ry + 8 + 21.5f, 12, C_MUTED, 0);
        float right = rx + colW;
        if (cur) {   // 今週
            const char *t = TR("This week", "今週");
            float tw = UiTextW(UF_JP700, t, 12, 0) + 20;
            UiRound(right - tw, ry + (rowH - 22) / 2, tw, 22, 11, C_LIME);
            UiText(UF_JP700, t, right - tw + 10, ry + (rowH - 17.4f) / 2, 12, C_BG, 0);
        } else if (past) {
            int r = gSeason.myRes[e];
            if (r == SR_SKIPPED || r == SR_INJURED || r == SR_NONE) UiTextR(UF_JP400, r == SR_INJURED ? TR("Injured", "けが") : TR("Rested", "休み"), right, ry + (rowH - 20.3f) / 2, 14, C_DIM, 0);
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
static void TabNews(int ev)
{
    float x = 56, y = TAB_TOP, w = 1488, h = TAB_BOT - TAB_TOP;
    UiCard(x, y, w, h, 16, C_CARD, 1, C_CARDB);
    float cx = x + 1 + 28, top = y + 1 + 28;
    CardTitle(cx, top, TR("News", "ニュース"), NULL, 0);
    float ny = top + 20.3f + 12;
    if (!gSeason.finished && ev < SEASON_EVENTS) {
        const char *nx = TextFormat(TR("Next up: %s  (%s ・ %s)", "次は %s（%s ・ %s）"), EV[ev].name, TierLong(EV[ev].tier), SurfName(EV[ev].surface));
        UiText(UF_JP700, nx, cx, ny, 16, C_LIME, 0);
        ny += 23.2f + 18;
    }
    UiRect(cx, ny - 9, w - 2 - 56, 1, C_CARDB);
    if (ev == 0) { UiText(UF_JP400, TR("The season starts here. Every result will be reported on this page.", "シーズンが始まる。結果はここに届く"), cx, ny + 6, 15, C_DIM, 0); return; }
    float colW = (w - 2 - 56 - 40) / 2.0f, bottom = y + h - 1 - 24;
    int col = 0; float yy = ny + 6;
    for (int wk = (ev < SEASON_EVENTS ? ev : SEASON_EVENTS) - 1; wk >= 0; wk--) {
        const char *ln[6]; Color c[6];
        int n = WeekNews(wk, ln, c, 6);
        if (n == 0) continue;
        float bh = 22 + n * 26 + 14;
        if (yy + bh > bottom) { if (col == 1) break; col = 1; yy = ny + 6; }
        float bx = cx + col * (colW + 40);
        UiText(UF_BC600, TextFormat("WEEK %d", wk + 1), bx, yy, 14, C_MUTED, 1);
        UiText(UF_JP400, EV[wk].name, bx + 70, yy + 1, 12, C_DIM, 0);
        for (int i = 0; i < n; i++) {
            UiRound(bx, yy + 22 + i * 26 + 8, 6, 6, 3, c[i]);
            UiText(UF_JP400, ln[i], bx + 16, yy + 22 + i * 26, UiFitPx(UF_JP400, ln[i], 15, colW - 16, 11, 0), c[i].r == C_MUTED.r ? C_MUTED : C_TEXT, 0);
        }
        yy += bh;
    }
}

// ---- ランキング ----
static void TabRanking(int me, int myRank, int ev)
{
    int ord[SEASON_POOL]; RankOrder(ord);
    // 左：自分
    UiCard(56, 120, 340, TAB_BOT - 120, 16, C_CARD, 1, C_CARDB);
    UiText(UF_JP500, TR("World ranking", "世界ランキング"), 85, 149, 14, C_MUTED, 0);
    const char *rk = TextFormat("%d", myRank);
    UiTextLH(UF_BC700, rk, 85, 173, 136, 136, WHITE, 0);
    UiText(UF_BC500, TR("th", "位"), 85 + UiTextW(UF_BC700, rk, 136, 0) + 8, 263, 32, C_MUTED, 0);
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
    CardTitle(cx, top, TextFormat(TR("Ranking  -  #%d-%d  (wheel / PgUp PgDn: %d of %d)", "ランキング ・ %d〜%d 位（ホイール・PgUp / PgDn：%d / %d）"), first + 1, last, page + 1, pages), TR("points: the latest result of each event (last year's until this year's is played)", "ポイント：大会ごとに直近の 1 回分（今年まだの大会は去年の分）"), x + w - 1 - 28);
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
    CardTitle(cx, y, TR("Head to head this season", "今シーズンの対戦成績"), TR("most played first", "多く当たった順"), x + w - 1 - 28);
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
        TR("Playing a week: -18, plus 15-35 for each match", "出た週：-18、試合ごとに 15〜35 たまる"),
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

// 戻り値 1 = 出る、2 = 休む、3 = タイトルへ、4 = シーズンを終える（終わった後）、5 = すべての設定
static int sTab = 0, sSub[4];   // タブ：0 ホーム 1 カレンダー 2 ランキング 3 選手。サブ：カレンダー 0 予定表 1 ニュース、選手 0 戦績 1 体調
void SeasonSetTab(int t) { sTab = ((t % 4) + 4) % 4; }
void SeasonSetSub(int t, int sub) { if (t == 1) sSub[t] = sub ? 1 : 0; if (t == 3) sSub[t] = ((sub % 3) + 3) % 3; }   // カレンダー・選手の中のページ
int SeasonScreen(int W, int H, float time)
{
    static int sel = 0;
    int act = 0, tab = sTab;
    int ev = gSeason.week;
    int me = SeasonYou(), myRank = SeasonRank(me);
    if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_RIGHT)) tab = (tab + 1) % 4;
    if (IsKeyPressed(KEY_LEFT)) tab = (tab + 3) % 4;
    if (IsKeyPressed(KEY_R)) tab = 2;
    if (tab == 1 && (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_E))) sSub[tab] = 1 - sSub[tab];
    if (tab == 3 && IsKeyPressed(KEY_E)) sSub[3] = (sSub[3] + 1) % 3;   // 選手：戦績・体調・対戦成績
    if (tab == 3 && IsKeyPressed(KEY_Q)) sSub[3] = (sSub[3] + 2) % 3;
    BeginDrawing();
    UiBegin(W, H, C_BG);
    HubBackdrop();
    int nh = HubHeader(tab, myRank);
    if (nh >= 0) tab = nh;
    if (tab == 0) {   // ---- ホーム ----
        if (HubLeft(me, myRank, ev) == 1) tab = 2;
        int a = HubCenter(ev < SEASON_EVENTS ? ev : SEASON_EVENTS - 1, me, myRank, &sel);
        if (a) act = a;
        HubHistory(ev);
        int s5 = HubSettings(); if (s5) act = s5;
        HubUpcoming(ev);
        bool fin = gSeason.finished;
        int es = fin ? 0 : SeasonEntryStatus(ev);
        bool canEnter = !fin && es <= 1;
        if (canEnter && (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W))) { sel = sKeyFocus ? 1 - sel : sel; sKeyFocus = true; }
        if (Vector2Length(GetMouseDelta()) > 0.0f) sKeyFocus = false;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) act = fin ? 4 : (canEnter && sel == 0) ? 1 : 2;
        if (IsKeyPressed(KEY_S) && canEnter) act = 2;
        const char *K[4] = { "ENTER", "S", "R", "P" };
        const char *Lb[4] = { fin ? TR("Finish", "終える") : canEnter ? TR("Enter", "出場") : TR("Next week", "次の週へ"), TR("Rest", "休む"), TR("Ranking", "ランキング"), TR("Settings", "設定") };
        if (canEnter) HubFooter(K, Lb, 4, "ESC", TR("Save and quit to title", "保存してタイトルへ"));
        else { const char *K2[3] = { "ENTER", "R", "P" }, *L2[3] = { Lb[0], Lb[2], Lb[3] }; HubFooter(K2, L2, 3, "ESC", TR("Save and quit to title", "保存してタイトルへ")); }
    } else {   // ---- カレンダー・ランキング・選手 ----
        if (tab == 1) sSub[1] = SubTabs(TR("Schedule", "予定表"), TR("News", "ニュース"), sSub[1]);
        if (tab == 3) { const char *L3[3] = { TR("Record", "戦績"), TR("Condition", "体調"), TR("Head to head", "対戦成績") }; sSub[3] = SubTabsN(L3, 3, sSub[3]); }
        if (tab == 1 && sSub[1] == 0) TabSchedule(ev, me);
        else if (tab == 1) TabNews(ev);
        else if (tab == 2) TabRanking(me, myRank, ev);
        else if (sSub[3] == 0) TabRecord(ev, me, myRank);
        else if (sSub[3] == 1) TabCondition();
        else TabH2H();
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) tab = 0;   // ほかのタブで Enter：ホームへ
        const char *K[2] = { "ENTER", "Q / E" }, *Lb[2] = { TR("Home", "ホーム"), TR("Switch", "切り替え") };
        HubFooter(K, Lb, tab == 2 ? 1 : 2, "ESC", TR("Save and quit to title", "保存してタイトルへ"));
    }
    sTab = tab;
    if (IsKeyPressed(KEY_ESCAPE)) act = gSeason.finished ? 0 : 3;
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
void SeasonMenuRow(int i, int n, const char *label, const char *value, bool sel, bool action)
{
    int per = MenuRowsPerCol(n), col = i / per, row = i % per;
    float cw = (1488.0f - 2 - 56 - 24) / 2.0f, x = 56 + 1 + 28 + col * (cw + 24), y = MENU_TOP + row * MENU_ROW_H, h = MENU_ROW_H - 8;
    float e = UiAnim(50 + (i % 46), sel);
    UiPushScale(x + cw / 2, y + h / 2, 1.0f + 0.012f * e);
    UiRound(x, y, cw, h, 10, UiLift(UiHex(0x0E1726), 0.05f * e));
    if (e > 0.01f) UiRound(x, y + 8, 3, h - 16, 1.5f, Fade(C_LIME, e));
    UiText(UF_JP400, label, x + 20, y + (h - UiTextH(UF_JP400, 15)) / 2, UiFitPx(UF_JP400, label, 15, cw * 0.48f, 11, 0), UiLift(C_TEXT, 0.4f * e), 0);
    float right = x + cw - 20;
    Color arr = UiLift(C_DIM, 0.5f * e);
    if (value && value[0]) {
        float vp = UiFitPx(UF_JP700, value, 15, cw * 0.46f, 10, 0);
        if (!action) { UiTextR(UF_BC600, ">", right, y + (h - UiTextH(UF_BC600, 16)) / 2, 16, arr, 0); right -= UiTextW(UF_BC600, ">", 16, 0) + 10; }
        UiTextR(UF_JP700, value, right, y + (h - UiTextH(UF_JP700, vp)) / 2, vp, UiLift(C_TEXT, 0.3f * e), 0);
        right -= UiTextW(UF_JP700, value, vp, 0) + 10;
        if (!action) UiTextR(UF_BC600, "<", right, y + (h - UiTextH(UF_BC600, 16)) / 2, 16, arr, 0);
    } else UiTextR(UF_BC600, ">", right, y + (h - UiTextH(UF_BC600, 16)) / 2, 16, arr, 0);   // 開く項目
    UiPopScale();
}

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
                              "Anders", "Bruno", "Cedric", "Damir", "Enzo", "Filip", "Gustavo", "Hamish", "Ivo", "Jonas", "Kai", "Leandro", "Mats", "Nicolas", "Oliver", "Petr" };
static const char *LN_M[] = { "Albrecht", "Barros", "Coelho", "Dubois", "Engstrom", "Ferrante", "Galvez", "Hollander", "Ivanic", "Jaakkola", "Kerr", "Lindahl",
                              "Moreau", "Nakamura", "Ortega", "Pellegrini", "Quist", "Rasmussen", "Schaller", "Tanaka", "Uhlig", "Valdes", "Westbrook", "Zelenko",
                              "Acosta", "Bergmann", "Carvalho", "Delacroix", "Eriksen", "Fontana", "Grimaldi", "Haugen", "Iglesias", "Jovanovski", "Kowalczyk", "Lemaire", "Mancuso", "Novotny", "Oyama", "Paredes" };
static const char *FN_W[] = { "Alba", "Bianca", "Camille", "Daria", "Elise", "Freya", "Greta", "Hana", "Irina", "Jana", "Kaia", "Lucia",
                              "Mira", "Noemi", "Olga", "Paula", "Rosa", "Sofie", "Tamara", "Una", "Vera", "Wiktoria", "Xenia", "Yara",
                              "Agnes", "Beatriz", "Clara", "Dora", "Emma", "Flavia", "Gabriela", "Helena", "Ida", "Julia", "Klara", "Lena", "Marta", "Nadia", "Oriana", "Petra" };
static const char *LN_W[] = { "Andersson", "Bauer", "Castillo", "Dimitrova", "Esposito", "Fischer", "Gomes", "Horvat", "Ishikawa", "Jensen", "Kovac", "Laurent",
                              "Marino", "Nowak", "Olsen", "Pereira", "Romero", "Svoboda", "Takeda", "Urbanova", "Vasquez", "Weber", "Yilmaz", "Zanetti",
                              "Almeida", "Brandt", "Cerny", "Duval", "Ekberg", "Ferraro", "Gallo", "Hartmann", "Ilic", "Juarez", "Kaur", "Lindqvist", "Mendes", "Nyberg", "Okada", "Pavlova" };
#define NFN 40

static float PersonaStr(int p, int surf);   // tour.c の強さの表
float TourPersonaStrength(int p, int surf);
static float PersonaStr(int p, int surf) { return TourPersonaStrength(p, surf); }

const char *SeasonEventName(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].name; }
const char *SeasonEventCourt(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].court; }
const char *SeasonEventPlace(int ev) { const SeasonEvent *e = &EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS]; return gLang == LANG_JA ? e->placeJa : e->placeEn; }
int SeasonEventTier(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].tier; }
int SeasonEventSurface(int ev) { return EV[((ev % SEASON_EVENTS) + SEASON_EVENTS) % SEASON_EVENTS].surface; }
static const char *TierName(int tier)
{
    static const char *EN[4] = { "GRAND SLAM", "MASTERS 1000", "500", "FINALS" }, *JA[4] = { "グランドスラム", "マスターズ 1000", "500", "ファイナル" };
    return gLang == LANG_JA ? JA[tier & 3] : EN[tier & 3];
}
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
    for (int k = 0; k < gSeason.n; k++) {
        int pi = ord[k];
        if (gSeason.pl[pi].persona < 0) continue;   // 自分は別
        if (tier == 3) { if (k < 8 || (forSim && n < 8)) out[n++] = pi; continue; }   // ファイナル：上位 8 人
        float r = RandRange(0.0f, 1.0f);
        float skip = tier == 0 ? 0.04f : tier == 1 ? (k < 5 ? 0.15f : 0.08f) : (k < 8 ? 0.65f : 0.25f);   // 500 は上位の選手ほど休む
        if (r < skip) continue;
        out[n++] = pi;
    }
    return n;
}
// 去年の分のポイント・自分が出ない大会：自分なしで組み合わせを作って結果を決め、ポイントを入れる
static void AwardEvent(int ev, const Tournament *t)
{
    bool in[SEASON_POOL] = { 0 };
    for (int i = 0; i < t->size; i++) {
        int pi = t->pool[i];
        if (pi < 0 || pi >= gSeason.n) continue;
        in[pi] = true;
        int wins = 0;
        for (int r = 1; r <= t->rounds; r++) for (int j = 0; j < (t->size >> r); j++) if (t->ent[r][j] == i) wins = r;
        gSeason.pl[pi].pts[ev] = (short)PointsFor(ev, wins);
    }
    for (int pi = 0; pi < gSeason.n; pi++) if (!in[pi] && gSeason.pl[pi].persona >= 0) gSeason.pl[pi].pts[ev] = 0;   // 出なかった：去年の分はなくなる
}
static void BuildDraw(Tournament *t, int ev, const int *list, int n)
{
    int persona[TOUR_SIZE];
    for (int i = 0; i < n; i++) persona[i] = gSeason.pl[list[i]].persona;
    int size = EV[ev].size;
    TourStartDraw(t, gSeason.women, size, EV[ev].surface, SeasonSetsToWin(ev), list, persona, n, size == 32 ? 8 : size == 16 ? 4 : 2, -1);
    t->event = ev;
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
void SeasonNew(bool women, int lengthMode)
{
    memset(&gSeason, 0, sizeof(gSeason));
    gSeason.active = true; gSeason.women = women; gSeason.lengthMode = lengthMode; gSeason.youPersona = gYouPersona;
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
        p->persona = 0; p->fn = (unsigned char)fo[k % NFN]; p->ln = (unsigned char)lo[k % NFN];
        float base = 58.0f - 15.0f * (float)k / (SEASON_POOL - 12) + RandRange(-2.0f, 2.0f);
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
    int qualOpp = -1;
    int draw[TOUR_SIZE], nd = 0;
    if (myPos < direct || st == 0) {   // 本戦にそのまま
        for (int i = 0; i < na && nd < size; i++) draw[nd++] = all[i];
        bool in = false; for (int i = 0; i < nd; i++) if (draw[i] == me) in = true;
        if (!in) draw[nd - 1] = me;
    } else {   // 予選から：本戦の最後の枠を予選の勝者のために空ける（自分を入れておき、負けたら相手と入れ替える）
        for (int i = 0; i < na && nd < size - 1; i++) if (all[i] != me) draw[nd++] = all[i];
        draw[nd++] = me;
        for (int i = 0; i < na; i++) {   // 予選の相手：本戦に入れなかった中でいちばん上
            bool used = false; for (int j = 0; j < nd; j++) if (draw[j] == all[i]) used = true;
            if (!used && all[i] != me) { qualOpp = all[i]; break; }
        }
        if (qualOpp < 0) for (int pi = 0; pi < gSeason.n; pi++) {
            bool used = false; for (int j = 0; j < nd; j++) if (draw[j] == pi) used = true;
            if (!used && pi != me) { qualOpp = pi; break; }
        }
    }
    BuildDraw(t, ev, draw, nd);
    t->qualOpp = qualOpp;
    t->setsToWin = SeasonSetsToWin(ev);
    if (qualOpp >= 0 && gSeason.lengthMode == 0) t->setsToWin = 2;   // 予選は 3 セット
    gSeason.myRes[ev] = SR_PLAYING;
    return true;
}

// 自分の大会が終わった：ポイント、疲れの回復、次の週へ
int SeasonPointsForResult(const Tournament *t)
{
    if (t->event < 0) return 0;
    if (t->playerOut && t->outRound < 0) return QUAL_POINTS;
    int wins = t->champion ? t->rounds : (t->playerOut ? t->outRound : t->round);
    return PointsFor(t->event, wins);
}
static void Advance(bool rested)
{
    gSeason.fatigue = fmaxf(0.0f, gSeason.fatigue - (rested ? 45.0f : 18.0f));   // 休むと大きく戻る
    if (rested && gSeason.injuryLeft > 0) gSeason.injuryLeft--;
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
    gSeason.myRes[ev] = t->champion ? SR_WON : (t->playerOut && t->outRound < 0) ? SR_QUAL : (signed char)(SR_ROUND0 + (t->playerOut ? t->outRound : t->round));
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
void SeasonInjured(void) { gSeason.injuryLeft = 2; gSeason.fatigue = 50.0f; }

// ---- 保存（sweetspot_season.txt） ----
static const char *SEASON_FILE = "sweetspot_season.txt";
void SeasonSave(void)
{
    FILE *f = fopen(SEASON_FILE, "w");
    if (!f) return;
    fprintf(f, "v=1\nwomen=%d\nlength=%d\nweek=%d\nfatigue=%.1f\ninjury=%d\ntitles=%d\nslams=%d\nfinished=%d\nyou=%d\nn=%d\n",
            gSeason.women, gSeason.lengthMode, gSeason.week, gSeason.fatigue, gSeason.injuryLeft, gSeason.titles, gSeason.slams, gSeason.finished, gSeason.youPersona, gSeason.n);
    for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, "res%d=%d %d\n", e, gSeason.myRes[e], gSeason.myPts[e]);
    for (int i = 0; i < gSeason.n; i++) {
        const SeasonPlayer *p = &gSeason.pl[i];
        fprintf(f, "p%d=%d %d %d %.2f %.2f %.2f", i, p->persona, p->fn, p->ln, p->str[0], p->str[1], p->str[2]);
        for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, " %d", p->pts[e]);
        fprintf(f, "\n");
    }
    fclose(f);
    StorePersist(SEASON_FILE);
}
bool SeasonLoad(void)
{
    StoreRestore(SEASON_FILE);
    FILE *f = fopen(SEASON_FILE, "r");
    if (!f) return false;
    memset(&gSeason, 0, sizeof(gSeason));
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        int i, a, b; float x;
        if (sscanf(line, "women=%d", &a) == 1) gSeason.women = a != 0;
        else if (sscanf(line, "length=%d", &a) == 1) gSeason.lengthMode = a;
        else if (sscanf(line, "week=%d", &a) == 1) gSeason.week = a;
        else if (sscanf(line, "fatigue=%f", &x) == 1) gSeason.fatigue = x;
        else if (sscanf(line, "injury=%d", &a) == 1) gSeason.injuryLeft = a;
        else if (sscanf(line, "titles=%d", &a) == 1) gSeason.titles = a;
        else if (sscanf(line, "slams=%d", &a) == 1) gSeason.slams = a;
        else if (sscanf(line, "finished=%d", &a) == 1) gSeason.finished = a != 0;
        else if (sscanf(line, "you=%d", &a) == 1) gSeason.youPersona = a;
        else if (sscanf(line, "n=%d", &a) == 1) gSeason.n = a > SEASON_POOL ? SEASON_POOL : a;
        else if (sscanf(line, "res%d=%d %d", &i, &a, &b) == 3) { if (i >= 0 && i < SEASON_EVENTS) { gSeason.myRes[i] = (signed char)a; gSeason.myPts[i] = (short)b; } }
        else if (line[0] == 'p' && sscanf(line, "p%d=", &i) == 1 && i >= 0 && i < SEASON_POOL) {
            SeasonPlayer *p = &gSeason.pl[i];
            char *s = strchr(line, '=') + 1;
            int fn, ln; float s0, s1, s2; int used = 0;
            if (sscanf(s, "%d %d %d %f %f %f%n", &a, &fn, &ln, &s0, &s1, &s2, &used) >= 6) {
                p->persona = a; p->fn = (unsigned char)fn; p->ln = (unsigned char)ln; p->str[0] = s0; p->str[1] = s1; p->str[2] = s2;
                s += used;
                for (int e = 0; e < SEASON_EVENTS; e++) { int v, u = 0; if (sscanf(s, "%d%n", &v, &u) != 1) break; p->pts[e] = (short)v; s += u; }
            }
        }
    }
    fclose(f);
    gSeason.active = gSeason.n > 0;
    return gSeason.active;
}
bool SeasonSaveExists(void) { StoreRestore(SEASON_FILE); FILE *f = fopen(SEASON_FILE, "r"); if (!f) return false; fclose(f); return true; }
void SeasonDelete(void) { remove(SEASON_FILE); StorePersist(SEASON_FILE); gSeason.active = false; }

// ---- 予定表の画面 ----
static Color SurfColor(int s) { return s == SURF_CLAY ? (Color){ 200, 100, 55, 255 } : s == SURF_GRASS ? (Color){ 80, 160, 70, 255 } : (Color){ 60, 110, 200, 255 }; }
static const char *ResText(int ev)
{
    int r = gSeason.myRes[ev];
    if (r == SR_NONE) return "";
    if (r == SR_SKIPPED) return TR("rested", "休み");
    if (r == SR_INJURED) return TR("injured", "けがで休み");
    if (r == SR_QUAL) return TR("lost in qualifying", "予選で負け");
    if (r == SR_RETIRED) return TR("retired", "棄権");
    if (r == SR_WON) return TR("CHAMPION", "優勝");
    if (r >= SR_ROUND0) {
        Tournament tmp = { 0 }; tmp.event = ev; tmp.size = EV[ev].size; tmp.rounds = tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3;
        return TextFormat(TR("lost: %s", "%sで負け"), TourRoundNameT(&tmp, r - SR_ROUND0));
    }
    return "";
}
// ボタン（マウスでも押せる）
static bool Button(Rectangle r, const char *label, bool hot, Color base)
{
    Vector2 m = GetMousePosition();
    bool over = CheckCollisionPointRec(m, r);
    DrawRectangleRec(r, Fade(base, over || hot ? 0.95f : 0.6f));
    if (hot) DrawRectangleLinesEx(r, 2.0f, YELLOW);
    int fs = 22;
    UiDrawText(label, (int)(r.x + r.width / 2 - UiMeasureText(label, fs) / 2), (int)(r.y + r.height / 2 - fs / 2), fs, RAYWHITE);
    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
// 予定表：戻り値 1 = 出る、2 = 休む、3 = タイトルへ、4 = シーズンを終える（終わった後）
int SeasonScreen(int W, int H, float time)
{
    static int sel = 0; static bool showRank = false;
    int act = 0;
    int ev = gSeason.week;
    int me = SeasonYou(), myRank = SeasonRank(me);
    BeginDrawing();
    ClearBackground((Color){ 18, 26, 40, 255 });
    const char *ttl = gSeason.finished ? TR("SEASON COMPLETE", "シーズン終了") : TR("SEASON", "シーズン");
    UiDrawText(ttl, 30, 18, 40, YELLOW);
    const char *st = TextFormat(TR("Ranking: #%d  (%d points)   Titles: %d", "ランキング：%d 位（%d ポイント）   優勝：%d"), myRank, SeasonTotal(me), gSeason.titles);
    UiDrawText(st, 30, 66, 22, RAYWHITE);
    // 疲れ
    {
        int x = W - 360, y = 26;
        UiDrawText(TR("Fatigue", "疲れ"), x, y, 20, LIGHTGRAY);
        DrawRectangle(x + 80, y + 2, 200, 18, (Color){ 40, 50, 60, 255 });
        float f = gSeason.fatigue / 100.0f;
        Color fc = f < 0.4f ? (Color){ 90, 200, 110, 255 } : f < 0.65f ? (Color){ 230, 200, 70, 255 } : (Color){ 230, 80, 70, 255 };
        DrawRectangle(x + 80, y + 2, (int)(200 * f), 18, fc);
        UiDrawText(TextFormat("%.0f", gSeason.fatigue), x + 290, y, 20, RAYWHITE);
        if (gSeason.injuryLeft > 0) UiDrawText(TextFormat(TR("INJURED: rest %d more", "けが：あと %d 大会休む"), gSeason.injuryLeft), x, y + 30, 20, (Color){ 240, 110, 100, 255 });
        else if (gSeason.fatigue > 60.0f) UiDrawText(TR("Risk of injury - consider resting", "けがの心配あり - 休むのもあり"), x - 60, y + 30, 18, (Color){ 240, 170, 100, 255 });
    }
    if (showRank) {
        int ord[SEASON_POOL]; RankOrder(ord);
        UiDrawText(TR("RANKING", "ランキング"), 30, 110, 26, YELLOW);
        for (int i = 0; i < gSeason.n && i < 40; i++) {
            int col = i / 20, row = i % 20;
            int x = 40 + col * 600, y = 150 + row * 25;
            bool mine = ord[i] == me;
            if (mine) DrawRectangle(x - 6, y - 2, 560, 24, Fade((Color){ 60, 110, 200, 255 }, 0.6f));
            UiDrawText(TextFormat("%2d", i + 1), x, y, 20, LIGHTGRAY);
            UiDrawText(SeasonPlayerName(ord[i]), x + 40, y, 20, mine ? YELLOW : RAYWHITE);
            const char *pt = TextFormat("%d", SeasonTotal(ord[i]));
            UiDrawText(pt, x + 500 - UiMeasureText(pt, 20), y, 20, RAYWHITE);
        }
        if (myRank > 40) UiDrawText(TextFormat(TR("You: #%d", "自分：%d 位"), myRank), 40, 655, 20, YELLOW);
        const char *k = TR("R / Esc / click: back", "R / Esc / クリック：戻る");
        UiDrawText(k, W / 2 - UiMeasureText(k, 20) / 2, H - 40, 20, LIGHTGRAY);
        EndDrawing();
        if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) showRank = false;
        return 0;
    }
    // 予定表（左）
    int top = 108, rowH = 26;
    for (int e = 0; e < SEASON_EVENTS; e++) {
        int y = top + e * rowH;
        bool cur = e == ev && !gSeason.finished;
        if (cur) DrawRectangle(24, y - 3, 720, rowH - 2, Fade((Color){ 60, 110, 200, 255 }, 0.55f));
        DrawRectangle(30, y + 2, 10, 16, SurfColor(EV[e].surface));
        Color nc = e < ev ? GRAY : RAYWHITE;
        UiDrawText(EV[e].name, 50, y, 18, EV[e].tier == 0 ? (e < ev ? (Color){ 170, 150, 90, 255 } : (Color){ 245, 210, 110, 255 }) : nc);
        UiDrawText(TierName(EV[e].tier), 410, y, 16, e < ev ? GRAY : LIGHTGRAY);
        const char *res = ResText(e);
        if (res[0]) UiDrawText(TextFormat("%s  %d", res, gSeason.myPts[e]), 570, y, 16, gSeason.myRes[e] == SR_WON ? YELLOW : LIGHTGRAY);
        else if (e > ev || gSeason.finished) UiDrawText(TextFormat(TR("defend %d", "去年 %d"), gSeason.pl[me].pts[e]), 570, y, 16, Fade(LIGHTGRAY, 0.5f));
    }
    // 次の大会（右）
    int px = 780, py = 108;
    if (gSeason.finished) {
        UiDrawText(TR("Final ranking", "最終ランキング"), px, py, 24, LIGHTGRAY);
        UiDrawText(TextFormat(TR("#%d", "%d 位"), myRank), px, py + 34, 64, YELLOW);
        UiDrawText(TextFormat(TR("Titles: %d   (Grand Slams: %d)", "優勝：%d   （グランドスラム：%d）"), gSeason.titles, gSeason.slams), px, py + 110, 22, RAYWHITE);
        UiDrawText(TextFormat(TR("Points: %d", "ポイント：%d"), SeasonTotal(me)), px, py + 140, 22, RAYWHITE);
        if (Button((Rectangle){ (float)px, 440, 420, 56 }, TR("Finish season (Enter)", "シーズンを終える（Enter）"), true, (Color){ 60, 110, 200, 255 }) || IsKeyPressed(KEY_ENTER)) act = 4;
        if (Button((Rectangle){ (float)px, 510, 420, 50 }, TR("Ranking (R)", "ランキング（R）"), false, (Color){ 50, 60, 80, 255 }) || IsKeyPressed(KEY_R)) showRank = true;
    } else {
        const SeasonEvent *E = &EV[ev];
        UiDrawText(TR("NEXT", "次の大会"), px, py, 20, LIGHTGRAY);
        UiDrawText(E->name, px, py + 26, 26, E->tier == 0 ? (Color){ 245, 210, 110, 255 } : RAYWHITE);
        UiDrawText(SeasonEventPlace(ev), px, py + 60, 18, LIGHTGRAY);
        UiDrawText(TextFormat("%s  -  %s", E->court, E->surface == SURF_CLAY ? TR("CLAY", "クレー") : E->surface == SURF_GRASS ? TR("GRASS", "芝") : TR("HARD", "ハード")), px, py + 84, 18, SurfColor(E->surface));
        UiDrawText(TextFormat(TR("%s  -  %d players  -  winner %d pts", "%s  -  %d 人  -  優勝 %d ポイント"), TierName(E->tier), E->size, PointsFor(ev, 9)), px, py + 108, 18, LIGHTGRAY);
        const char *len = gSeason.lengthMode == 1 ? TR("1 set", "1 セット") : gSeason.lengthMode == 2 ? TR("tiebreak", "タイブレーク")
                        : SeasonSetsToWin(ev) == 3 ? TR("best of 5 sets", "5 セットマッチ") : TR("best of 3 sets", "3 セットマッチ");
        UiDrawText(TextFormat(TR("Matches: %s", "試合：%s"), len), px, py + 132, 18, LIGHTGRAY);
        UiDrawText(TextFormat(TR("Points to defend: %d", "去年のポイント（守る分）：%d"), gSeason.pl[me].pts[ev]), px, py + 156, 18, LIGHTGRAY);
        int es = SeasonEntryStatus(ev);
        const char *ent = es == 0 ? TR("Entry: main draw", "出場：本戦から") : es == 1 ? TR("Entry: qualifying (1 match)", "出場：予選（1 試合）から")
                        : es == 2 ? TR("Top 8 only - you are not in", "上位 8 人だけ - 入っていない") : TR("Injured - must rest", "けが - 休むしかない");
        UiDrawText(ent, px, py + 186, 20, es <= 1 ? (Color){ 150, 220, 150, 255 } : (Color){ 240, 140, 120, 255 });
        bool canEnter = es <= 1;
        if (!canEnter) sel = 1;
        float by = 330;
        if (canEnter && (Button((Rectangle){ (float)px, by, 420, 56 }, TR("Enter (Enter)", "出る（Enter）"), sel == 0, (Color){ 60, 110, 200, 255 }))) act = 1;
        if (Button((Rectangle){ (float)px, by + 66, 420, 50 }, canEnter ? TR("Rest this week (S)", "休む（S）") : TR("Continue (Enter)", "進む（Enter）"), sel == 1, (Color){ 70, 80, 100, 255 })) act = 2;
        if (Button((Rectangle){ (float)px, by + 126, 420, 50 }, TR("Ranking (R)", "ランキング（R）"), false, (Color){ 50, 60, 80, 255 })) showRank = true;
        if (Button((Rectangle){ (float)px, by + 186, 420, 50 }, TR("Save and quit to title (Esc)", "保存してタイトルへ（Esc）"), false, (Color){ 50, 60, 80, 255 })) act = 3;
        if (canEnter && (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W))) sel = 1 - sel;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) act = (canEnter && sel == 0) ? 1 : 2;
        if (IsKeyPressed(KEY_S) && canEnter) act = 2;
        if (IsKeyPressed(KEY_R)) showRank = true;
        if (IsKeyPressed(KEY_ESCAPE)) act = 3;
        UiDrawText(TR("Gold = Grand Slam. 'defend' = points from last year that drop off when the event is played.", "金色 = グランドスラム。去年の分のポイントは、その大会が来ると今年の結果に入れ替わる"), 30, H - 34, 16, Fade(LIGHTGRAY, 0.7f));
    }
    (void)time;
    EndDrawing();
    return act;
}

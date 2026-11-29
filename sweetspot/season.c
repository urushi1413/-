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

// ---- 保存（sweetspot_season.txt） ----
static const char *SEASON_FILE = "sweetspot_season.txt";
void SeasonSave(void)
{
    FILE *f = fopen(SEASON_FILE, "w");
    if (!f) return;
    fprintf(f, "v=1\nai=%d\nstyle=%d\nwomen=%d\nlength=%d\nweek=%d\nfatigue=%.1f\ninjury=%d\ntitles=%d\nslams=%d\nfinished=%d\nyou=%d\nn=%d\n",
            gSeason.aiLevel, gSeason.style, gSeason.women, gSeason.lengthMode, gSeason.week, gSeason.fatigue, gSeason.injuryLeft, gSeason.titles, gSeason.slams, gSeason.finished, gSeason.youPersona, gSeason.n);
    for (int e = 0; e < SEASON_EVENTS; e++) fprintf(f, "res%d=%d %d\nev%d=%d %d %d %d\n", e, gSeason.myRes[e], gSeason.myPts[e], e, gSeason.champ[e], gSeason.runner[e], gSeason.upset[e], gSeason.rankAfter[e]);
    fprintf(f, "record=%d %d %d %d %d %d %d %d %d %d\nform=%s\n", gSeason.wins, gSeason.losses, gSeason.surfW[0], gSeason.surfW[1], gSeason.surfW[2], gSeason.surfL[0], gSeason.surfL[1], gSeason.surfL[2], gSeason.injuries, gSeason.rankStart, gSeason.form[0] ? gSeason.form : "-");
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
            int c, r, u, k; if (sscanf(strchr(line, '=') + 1, "%d %d %d %d", &c, &r, &u, &k) == 4) { gSeason.champ[i] = (short)c; gSeason.runner[i] = (short)r; gSeason.upset[i] = (short)u; gSeason.rankAfter[i] = (short)k; }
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
            }
        }
    }
    fclose(f);
    gSeason.active = gSeason.n > 0;
    return gSeason.active;
}
bool SeasonSaveExists(void) { StoreRestore(SEASON_FILE); FILE *f = fopen(SEASON_FILE, "r"); if (!f) return false; fclose(f); return true; }
void SeasonDelete(void) { remove(SEASON_FILE); StorePersist(SEASON_FILE); gSeason.active = false; }

// ---- キャリアの画面（予定表・ニュース・戦績・体調・ランキング） ----
static Color SurfColor(int s) { return s == SURF_CLAY ? (Color){ 200, 100, 55, 255 } : s == SURF_GRASS ? (Color){ 80, 160, 70, 255 } : (Color){ 60, 110, 200, 255 }; }
static const char *SurfName(int s) { return s == SURF_CLAY ? TR("CLAY", "クレー") : s == SURF_GRASS ? TR("GRASS", "芝") : TR("HARD", "ハード"); }
static const char *ResText(int ev)
{
    int r = gSeason.myRes[ev];
    if (r == SR_NONE || r == SR_PLAYING) return "";
    if (r == SR_SKIPPED) return TR("rested", "休み");
    if (r == SR_INJURED) return TR("injured", "けがで休み");
    if (r == SR_QUAL) return TR("lost in qualifying", "予選で負け");
    if (r == SR_RETIRED) return TR("retired injured", "けがで棄権");
    if (r == SR_WON) return TR("CHAMPION", "優勝");
    if (r >= SR_ROUND0) {
        Tournament tmp = { 0 }; tmp.event = ev; tmp.size = EV[ev].size; tmp.rounds = tmp.size == 32 ? 5 : tmp.size == 16 ? 4 : 3;
        return TextFormat(TR("lost in %s", "%sで負け"), TourRoundNameT(&tmp, r - SR_ROUND0));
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
static void Bar(int x, int y, int w, int h, float k, Color c)
{
    DrawRectangle(x, y, w, h, (Color){ 40, 50, 60, 255 });
    DrawRectangle(x, y, (int)(w * Clamp01(k)), h, c);
}
static Color FatigueColor(float f) { return f < 40.0f ? (Color){ 90, 200, 110, 255 } : f < 65.0f ? (Color){ 230, 200, 70, 255 } : (Color){ 230, 80, 70, 255 }; }
static const char *FatigueWord(float f)
{
    return gSeason.injuryLeft > 0 ? TR("INJURED", "けが") : f < 25.0f ? TR("Fresh", "万全") : f < 45.0f ? TR("Good", "良好") : f < 65.0f ? TR("Tired", "疲れ気味") : f < 85.0f ? TR("Exhausted", "かなり疲れている") : TR("At the limit", "限界");
}
// 1 週分のニュース（新しい週から）。lines に書いて、数を返す
static int WeekNews(int w, const char **out, Color *col, int max)
{
    int n = 0, me = SeasonYou();
    const Color cRed = { 240, 120, 100, 255 }, cBlue = { 150, 200, 255, 255 }, cOrange = { 240, 180, 110, 255 }, cGreen = { 150, 230, 150, 255 };
    #define ADD(c, ...) do { if (n < max) { out[n] = TextFormat(__VA_ARGS__); col[n] = c; n++; } } while (0)
    int r = gSeason.myRes[w];
    if (r == SR_WON) ADD(YELLOW, TR("%s: YOU WIN THE TITLE! (+%d)", "%s：あなたが優勝！（+%d）"), EV[w].name, gSeason.myPts[w]);
    else if (r == SR_RETIRED) ADD(cRed, TR("%s: you retired injured. Out for 2 events.", "%s：けがで棄権。2 大会休むことに"), EV[w].name);
    else if (r != SR_NONE && r != SR_SKIPPED && r != SR_INJURED) ADD(cBlue, TR("%s: you %s (+%d)", "%s：あなたは%s（+%d）"), EV[w].name, ResText(w), gSeason.myPts[w]);
    if (gSeason.champ[w] >= 0 && gSeason.champ[w] != me)
        ADD(RAYWHITE, TR("%s: %s wins, beating %s in the final", "%s：%s が優勝（決勝で %s を破る）"), EV[w].name, SeasonPlayerName(gSeason.champ[w]), gSeason.runner[w] >= 0 ? SeasonPlayerName(gSeason.runner[w]) : "-");
    if (gSeason.upset[w] >= 0) ADD(cOrange, TR("Upset: top seed %s goes out early in %s", "波乱：第 1 シードの %s が %s で早々に敗退"), SeasonPlayerName(gSeason.upset[w]), EV[w].name);
    int before = w > 0 ? gSeason.rankAfter[w - 1] : gSeason.rankStart, after = gSeason.rankAfter[w];
    if (after > 0 && before > 0 && after < before) ADD(cGreen, TR("Your ranking rises to #%d (up %d)", "あなたのランキングが %d 位に上がった（%d つ上）"), after, before - after);
    else if (after > 0 && before > 0 && after > before) ADD(LIGHTGRAY, TR("Your ranking drops to #%d", "あなたのランキングは %d 位に下がった"), after);
    #undef ADD
    return n;
}
static void DrawTabs(int *tab, int W)
{
    const char *EN[5] = { "CALENDAR", "NEWS", "RECORD", "CONDITION", "RANKING" }, *JA[5] = { "予定表", "ニュース", "戦績", "体調", "ランキング" };
    int x = 30, y = 104;
    for (int i = 0; i < 5; i++) {
        const char *t = gLang == LANG_JA ? JA[i] : EN[i];
        int w = UiMeasureText(t, 22) + 36;
        Rectangle r = { (float)x, (float)y, (float)w, 34 };
        bool on = *tab == i, over = CheckCollisionPointRec(GetMousePosition(), r);
        DrawRectangleRec(r, on ? (Color){ 60, 110, 200, 255 } : Fade((Color){ 50, 60, 80, 255 }, over ? 1.0f : 0.7f));
        UiDrawText(t, x + 18, y + 6, 22, on ? RAYWHITE : LIGHTGRAY);
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) *tab = i;
        x += w + 8;
    }
    UiDrawText(TR("Q / E: switch tabs", "Q / E：切り替え"), W - 220, y + 8, 18, Fade(LIGHTGRAY, 0.7f));
    DrawRectangle(30, y + 34, W - 60, 2, (Color){ 60, 110, 200, 255 });
}
// 戻り値 1 = 出る、2 = 休む、3 = タイトルへ、4 = シーズンを終える（終わった後）
static int sTab = 0;
void SeasonSetTab(int t) { sTab = ((t % 5) + 5) % 5; }
int SeasonScreen(int W, int H, float time)
{
    static int sel = 0; int tab = sTab;
    int act = 0;
    int ev = gSeason.week;
    int me = SeasonYou(), myRank = SeasonRank(me);
    if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_TAB)) tab = (tab + 1) % 5;
    if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_LEFT)) tab = (tab + 4) % 5;
    if (IsKeyPressed(KEY_R)) tab = 4;
    BeginDrawing();
    ClearBackground((Color){ 18, 26, 40, 255 });
    // 見出し：名前・ランキング・ポイント・体調
    UiDrawText(gSeason.finished ? TR("SEASON COMPLETE", "シーズン終了") : TextFormat(TR("SEASON  -  WEEK %d / %d", "シーズン  -  %d / %d 週目"), ev + 1, SEASON_EVENTS), 30, 14, 34, YELLOW);
    UiDrawText(TextFormat(TR("%s   #%d   %d pts   W-L %d-%d   Titles %d", "%s   %d 位   %d ポイント   %d 勝 %d 敗   優勝 %d"), YouName(), myRank, SeasonTotal(me), gSeason.wins, gSeason.losses, gSeason.titles), 30, 60, 22, RAYWHITE);
    {
        int x = W - 470, y = 18;
        UiDrawText(TR("Condition", "体調"), x, y, 20, LIGHTGRAY);
        Bar(x + 70, y + 3, 180, 16, 1.0f - gSeason.fatigue / 100.0f, FatigueColor(gSeason.fatigue));
        UiDrawText(FatigueWord(gSeason.fatigue), x + 262, y, 20, FatigueColor(gSeason.fatigue));
    }
    DrawTabs(&tab, W);
    int top = 156;
    if (tab == 0) {   // ---- 予定表 ----
        int rowH = 24;
        for (int e = 0; e < SEASON_EVENTS; e++) {
            int y = top + e * rowH;
            bool cur = e == ev && !gSeason.finished;
            if (cur) DrawRectangle(24, y - 3, 730, rowH - 2, Fade((Color){ 60, 110, 200, 255 }, 0.55f));
            DrawRectangle(30, y + 2, 10, 15, SurfColor(EV[e].surface));
            Color nc = e < ev ? GRAY : RAYWHITE;
            UiDrawText(EV[e].name, 50, y, 17, EV[e].tier == 0 ? (e < ev ? (Color){ 170, 150, 90, 255 } : (Color){ 245, 210, 110, 255 }) : nc);
            UiDrawText(TierName(EV[e].tier), 410, y, 15, e < ev ? GRAY : LIGHTGRAY);
            const char *res = ResText(e);
            if (res[0]) UiDrawText(TextFormat("%s  %d", res, gSeason.myPts[e]), 570, y, 15, gSeason.myRes[e] == SR_WON ? YELLOW : LIGHTGRAY);
            else if (e >= ev) UiDrawText(TextFormat(TR("defend %d", "去年 %d"), gSeason.pl[me].pts[e]), 570, y, 15, Fade(LIGHTGRAY, 0.5f));
        }
        int px = 790, py = top;
        if (gSeason.finished) {
            UiDrawText(TR("Final ranking", "最終ランキング"), px, py, 24, LIGHTGRAY);
            UiDrawText(TextFormat(TR("#%d", "%d 位"), myRank), px, py + 34, 64, YELLOW);
            UiDrawText(TextFormat(TR("Titles: %d   (Grand Slams: %d)", "優勝：%d   （グランドスラム：%d）"), gSeason.titles, gSeason.slams), px, py + 110, 22, RAYWHITE);
            UiDrawText(TextFormat(TR("Points: %d", "ポイント：%d"), SeasonTotal(me)), px, py + 140, 22, RAYWHITE);
            if (Button((Rectangle){ (float)px, 420, 420, 56 }, TR("Finish season (Enter)", "シーズンを終える（Enter）"), true, (Color){ 60, 110, 200, 255 }) || IsKeyPressed(KEY_ENTER)) act = 4;
        } else {
            const SeasonEvent *E = &EV[ev];
            UiDrawText(TR("NEXT", "次の大会"), px, py, 18, LIGHTGRAY);
            UiDrawText(E->name, px, py + 22, 24, E->tier == 0 ? (Color){ 245, 210, 110, 255 } : RAYWHITE);
            UiDrawText(SeasonEventPlace(ev), px, py + 52, 17, LIGHTGRAY);
            UiDrawText(TextFormat("%s  -  %s", E->court, SurfName(E->surface)), px, py + 74, 17, SurfColor(E->surface));
            UiDrawText(TextFormat(TR("%s  -  %d players  -  winner %d pts", "%s  -  %d 人  -  優勝 %d ポイント"), TierName(E->tier), E->size, PointsFor(ev, 9)), px, py + 96, 17, LIGHTGRAY);
            const char *len = gSeason.lengthMode == 1 ? TR("1 set", "1 セット") : gSeason.lengthMode == 2 ? TR("tiebreak", "タイブレーク")
                            : SeasonSetsToWin(ev) == 3 ? TR("best of 5 sets", "5 セットマッチ") : TR("best of 3 sets", "3 セットマッチ");
            UiDrawText(TextFormat(TR("Matches: %s   Defending: %d pts", "試合：%s   守るポイント：%d"), len, gSeason.pl[me].pts[ev]), px, py + 118, 17, LIGHTGRAY);
            if (gSeason.champ[ev] >= 0) UiDrawText(TextFormat(TR("Last year: %s", "去年の優勝：%s"), SeasonPlayerName(gSeason.champ[ev])), px, py + 140, 17, LIGHTGRAY);
            int es = SeasonEntryStatus(ev);
            const char *ent = es == 0 ? TR("Entry: main draw", "出場：本戦から") : es == 1 ? TR("Entry: qualifying (1 match)", "出場：予選（1 試合）から")
                            : es == 2 ? TR("Top 8 only - you are not in", "上位 8 人だけ - 入っていない") : TR("Injured - must rest", "けが - 休むしかない");
            UiDrawText(ent, px, py + 168, 20, es <= 1 ? (Color){ 150, 220, 150, 255 } : (Color){ 240, 140, 120, 255 });
            if (es <= 1 && gSeason.fatigue >= 65.0f) UiDrawText(TR("You are worn out - injury risk is high", "かなり疲れている - けがの危険が高い"), px, py + 194, 18, (Color){ 240, 150, 100, 255 });
            bool canEnter = es <= 1;
            if (!canEnter) sel = 1;
            float by = 400;
            if (canEnter && Button((Rectangle){ (float)px, by, 420, 52 }, TR("Play this event (Enter)", "出る（Enter）"), sel == 0, (Color){ 60, 110, 200, 255 })) act = 1;
            if (Button((Rectangle){ (float)px, by + 62, 420, 46 }, canEnter ? TR("Rest this week (S)", "休む（S）") : TR("Continue (Enter)", "進む（Enter）"), sel == 1, (Color){ 70, 80, 100, 255 })) act = 2;
            if (Button((Rectangle){ (float)px, by + 118, 420, 46 }, TR("Save and quit to title (Esc)", "保存してタイトルへ（Esc）"), false, (Color){ 50, 60, 80, 255 })) act = 3;
            // 難易度：シーズンの途中でも変えられる（次の試合から）
            static const char *LV_EN[3] = { "EASY", "NORMAL", "PRO" }, *LV_JA[3] = { "やさしい", "ふつう", "プロ" };
            const char *lvName = gLang == LANG_JA ? LV_JA[gSeason.aiLevel % 3] : LV_EN[gSeason.aiLevel % 3];
            if (Button((Rectangle){ (float)px, by + 182, 205, 42 }, TextFormat(TR("AI: %s (L)", "AI：%s（L）"), lvName), false, (Color){ 50, 60, 80, 255 }) || IsKeyPressed(KEY_L)) { gSeason.aiLevel = (gSeason.aiLevel + 1) % 3; SeasonSave(); }
            if (Button((Rectangle){ (float)px + 215, by + 182, 205, 42 }, gSeason.style == STYLE_CASUAL ? TR("CASUAL (C)", "カジュアル（C）") : TR("REAL (C)", "リアル（C）"), false, (Color){ 50, 60, 80, 255 }) || IsKeyPressed(KEY_C)) { gSeason.style = gSeason.style == STYLE_CASUAL ? STYLE_REAL : STYLE_CASUAL; SeasonSave(); }
            if (canEnter && (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_W))) sel = 1 - sel;
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) act = (canEnter && sel == 0) ? 1 : 2;
            if (IsKeyPressed(KEY_S) && canEnter) act = 2;
        }
    } else if (tab == 1) {   // ---- ニュース ----
        int y = top + 4;
        if (!gSeason.finished && ev < SEASON_EVENTS) {
            UiDrawText(TextFormat(TR("NEXT UP: %s (%s, %s)", "次は %s（%s・%s）"), EV[ev].name, TierName(EV[ev].tier), SurfName(EV[ev].surface)), 40, y, 22, YELLOW); y += 34;
        }
        if (ev == 0) UiDrawText(TR("The season starts here. Every result will be reported on this page.", "シーズンが始まる。結果はここに届く"), 40, y, 20, LIGHTGRAY);
        for (int w = ev - 1; w >= 0 && y < H - 60; w--) {
            const char *ln[6]; Color c[6];
            int n = WeekNews(w, ln, c, 6);
            UiDrawText(TextFormat(TR("WEEK %d", "%d 週目"), w + 1), 40, y, 16, Fade(LIGHTGRAY, 0.6f));
            for (int i = 0; i < n && y < H - 60; i++) { UiDrawText(ln[i], 140, y, 19, c[i]); y += 25; }
            if (n == 0) y += 25;
            y += 6;
        }
    } else if (tab == 2) {   // ---- 戦績 ----
        int x = 40, y = top + 4;
        int pct = gSeason.wins + gSeason.losses > 0 ? gSeason.wins * 100 / (gSeason.wins + gSeason.losses) : 0;
        UiDrawText(TextFormat(TR("Matches: %d-%d  (%d%%)", "試合：%d 勝 %d 敗（勝率 %d%%）"), gSeason.wins, gSeason.losses, pct), x, y, 26, RAYWHITE); y += 40;
        UiDrawText(TextFormat(TR("Titles: %d   Grand Slams: %d", "優勝：%d   グランドスラム：%d"), gSeason.titles, gSeason.slams), x, y, 22, YELLOW); y += 36;
        for (int sf = 0; sf < SURF_COUNT; sf++) {
            int tw = gSeason.surfW[sf], tl = gSeason.surfL[sf];
            DrawRectangle(x, y + 3, 12, 16, SurfColor(sf));
            UiDrawText(TextFormat("%s   %d-%d", SurfName(sf), tw, tl), x + 22, y, 20, RAYWHITE);
            Bar(x + 220, y + 4, 200, 14, tw + tl > 0 ? (float)tw / (tw + tl) : 0.0f, SurfColor(sf));
            y += 30;
        }
        y += 10;
        UiDrawText(TR("Recent form", "最近の調子"), x, y, 20, LIGHTGRAY);
        for (int i = 0; gSeason.form[i]; i++) {
            bool w = gSeason.form[i] == 'W';
            DrawRectangle(x + 140 + i * 34, y - 2, 28, 26, w ? (Color){ 70, 170, 90, 255 } : (Color){ 180, 70, 60, 255 });
            UiDrawText(w ? TR("W", "勝") : TR("L", "負"), x + 147 + i * 34, y + 1, 18, RAYWHITE);
        }
        y += 44;
        UiDrawText(TR("Results", "大会の結果"), x, y, 20, LIGHTGRAY); y += 28;
        for (int e = 0; e < ev && e < SEASON_EVENTS; e++) {
            if (gSeason.myRes[e] == SR_SKIPPED || gSeason.myRes[e] == SR_INJURED || gSeason.myRes[e] == SR_NONE) continue;
            int col = 0, yy = y;
            (void)col;
            DrawRectangle(x, yy + 3, 10, 14, SurfColor(EV[e].surface));
            UiDrawText(EV[e].name, x + 18, yy, 17, RAYWHITE);
            UiDrawText(TextFormat("%s  +%d", ResText(e), gSeason.myPts[e]), x + 370, yy, 17, gSeason.myRes[e] == SR_WON ? YELLOW : LIGHTGRAY);
            y += 22;
            if (y > H - 50) break;
        }
        // 右：ランキングの動き
        int gx = 720, gy = top + 10, gw = 500, gh = 260;
        UiDrawText(TR("Ranking this season", "今シーズンのランキングの動き"), gx, gy, 20, LIGHTGRAY);
        DrawRectangleLines(gx, gy + 30, gw, gh, Fade(LIGHTGRAY, 0.4f));
        int worst = gSeason.rankStart > 0 ? gSeason.rankStart : SEASON_POOL;
        for (int w = 0; w < ev; w++) if (gSeason.rankAfter[w] > worst) worst = gSeason.rankAfter[w];
        Vector2 prev = { (float)gx, gy + 30 + gh * (float)(worst > 1 ? (worst - (gSeason.rankStart > 0 ? gSeason.rankStart : worst)) : 0) / fmaxf(1.0f, worst - 1) };
        prev.y = gy + 30 + gh * (1.0f - (float)(worst - (gSeason.rankStart > 0 ? gSeason.rankStart : worst)) / fmaxf(1.0f, worst - 1));
        for (int w = 0; w < ev; w++) {
            int rk = gSeason.rankAfter[w]; if (rk <= 0) continue;
            Vector2 p = { gx + gw * (w + 1) / (float)SEASON_EVENTS, gy + 30 + gh * (1.0f - (float)(worst - rk) / fmaxf(1.0f, worst - 1)) };
            DrawLineEx(prev, p, 3.0f, (Color){ 120, 190, 255, 255 });
            DrawCircleV(p, 4, YELLOW);
            prev = p;
        }
        UiDrawText(TextFormat(TR("start #%d", "開始 %d 位"), gSeason.rankStart), gx, gy + 36 + gh, 16, LIGHTGRAY);
        const char *nowR = TextFormat(TR("now #%d", "今 %d 位"), myRank);
        UiDrawText(nowR, gx + gw - UiMeasureText(nowR, 16), gy + 36 + gh, 16, YELLOW);
    } else if (tab == 3) {   // ---- 体調 ----
        int x = 40, y = top + 10;
        float f = gSeason.fatigue;
        UiDrawText(TR("Condition", "体調"), x, y, 24, LIGHTGRAY);
        UiDrawText(FatigueWord(f), x + 140, y - 4, 32, FatigueColor(f)); y += 46;
        UiDrawText(TR("Fatigue", "疲れ"), x, y, 20, LIGHTGRAY); Bar(x + 140, y + 3, 400, 18, f / 100.0f, FatigueColor(f)); UiDrawText(TextFormat("%.0f / 100", f), x + 556, y, 20, RAYWHITE); y += 36;
        float risk = 0.0f;   // 1 試合（3 セット・約 150 ポイント）でけがをする確率のめやす
        if (f > 60.0f) { float xx = (f - 60.0f) / 40.0f, p = 0.0028f * xx * xx; risk = 1.0f - powf(1.0f - p, 150.0f); }
        UiDrawText(TR("Injury risk per match", "1 試合でけがをする危険"), x, y, 20, LIGHTGRAY); Bar(x + 260, y + 3, 280, 18, risk / 0.4f, risk < 0.05f ? (Color){ 90, 200, 110, 255 } : risk < 0.15f ? (Color){ 230, 200, 70, 255 } : (Color){ 230, 80, 70, 255 });
        UiDrawText(TextFormat("%.0f%%", risk * 100.0f), x + 556, y, 20, RAYWHITE); y += 36;
        UiDrawText(TextFormat(TR("Effect in matches: speed -%.0f%%, errors +%.0f%%", "試合への影響：足 -%.0f%%、ミス +%.0f%%"), 8.0f * SeasonFatigueK(), 15.0f * SeasonFatigueK()), x, y, 20, LIGHTGRAY); y += 36;
        if (gSeason.injuryLeft > 0) { UiDrawText(TextFormat(TR("INJURED: must rest %d more event(s)", "けが：あと %d 大会は休み"), gSeason.injuryLeft), x, y, 22, (Color){ 240, 110, 100, 255 }); y += 34; }
        UiDrawText(TextFormat(TR("Injuries this season: %d", "今シーズンのけが：%d 回"), gSeason.injuries), x, y, 20, LIGHTGRAY); y += 44;
        const char *adv = gSeason.injuryLeft > 0 ? TR("Rest until you are healed.", "治るまで休もう")
                        : f >= 65.0f ? TR("Advice: skip the next small event to recover.", "アドバイス：次の小さな大会は休んで回復しよう")
                        : f >= 45.0f ? TR("Advice: pick your events - Grand Slams and Masters matter most.", "アドバイス：出る大会を選ぼう。グランドスラムとマスターズが大事")
                        : TR("Advice: you are fresh - a good time to play.", "アドバイス：元気いっぱい。どんどん出よう");
        UiDrawText(adv, x, y, 22, (Color){ 150, 220, 150, 255 }); y += 50;
        UiDrawText(TR("Resting a week: fatigue -45.  Playing: -18 per week, plus each match adds 15-35.", "休むと疲れ -45。出た週は -18、試合ごとに 15〜35 たまる"), x, y, 17, Fade(LIGHTGRAY, 0.7f)); y += 40;
        if (gYouPersona == 0) {   // 育成
            UiDrawText(TR("Development", "育成"), x, y, 24, LIGHTGRAY); y += 36;
            UiDrawText(TextFormat(TR("Ability points: %d / %d  (+%d from the season)", "能力の点数：%d / %d（シーズンで +%d）"), CustomPointsUsed(), CpPointsMax(), CpPointsMax() - CP_POINTS), x, y, 20, RAYWHITE); y += 30;
            UiDrawText(TR("Next point", "次の 1 点まで"), x, y, 20, LIGHTGRAY); Bar(x + 160, y + 3, 300, 16, gCustom.xp / 8.0f, (Color){ 120, 190, 255, 255 }); y += 30;
            UiDrawText(TR("Spend new points in Title > Play > Create your player.", "増えた点数は タイトル → プレイ → 自分の選手を作る で割り振れる"), x, y, 17, Fade(LIGHTGRAY, 0.7f));
        }
    } else {   // ---- ランキング ----
        int ord[SEASON_POOL]; RankOrder(ord);
        for (int i = 0; i < gSeason.n && i < 40; i++) {
            int col = i / 20, row = i % 20;
            int x = 40 + col * 600, y = top + row * 25;
            bool mine = ord[i] == me;
            if (mine) DrawRectangle(x - 6, y - 2, 560, 24, Fade((Color){ 60, 110, 200, 255 }, 0.6f));
            UiDrawText(TextFormat("%2d", i + 1), x, y, 20, LIGHTGRAY);
            UiDrawText(SeasonPlayerName(ord[i]), x + 40, y, 20, mine ? YELLOW : RAYWHITE);
            const char *pt = TextFormat("%d", SeasonTotal(ord[i]));
            UiDrawText(pt, x + 500 - UiMeasureText(pt, 20), y, 20, RAYWHITE);
        }
        if (myRank > 40) UiDrawText(TextFormat(TR("You: #%d  (%d pts)", "自分：%d 位（%d ポイント）"), myRank, SeasonTotal(me)), 40, H - 40, 20, YELLOW);
    }
    if (tab != 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) tab = 0;   // ほかのタブで Enter：予定表へ
    sTab = tab;
    if (IsKeyPressed(KEY_ESCAPE)) act = gSeason.finished ? 0 : 3;
    (void)time;
    EndDrawing();
    return act;
}

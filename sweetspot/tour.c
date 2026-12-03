// SWEET SPOT — グランドスラム：16 人の勝ち抜き。4 回戦 → 準々決勝 → 準決勝 → 決勝
//   4 大会（全豪＝ハード、全仏＝クレー、ウィンブルドン＝芝、全米＝ハード）。シーズン：4 大会を続けて回る（全部取ると年間グランドスラム）
//   上位 8 人にシードがつく。足りない枠は予選上がり。自分以外の試合は、コートごとの選手の強さで結果を決める
#include "game.h"

// 選手の強さ：癖なしの NORMAL の AI に取るポイントの割合（%）。HARD, CLAY, GRASS。0 番（予選上がり）は 50
static const float TOUR_STR[PERSONA_COUNT][3] = {
    { 50, 50, 50 },
    { 60, 55, 71 }, { 68, 70, 67 }, { 66, 76, 65 }, { 62, 56, 60 },   // フェデラー、ジョコビッチ、ナダル、マレー
    { 72, 71, 69 }, { 74, 64, 62 }, { 65, 50, 56 }, { 60, 52, 65 },   // アルカラス、シナー、メドベデフ、キルギオス
    { 71, 60, 71 }, { 66, 79, 64 }, { 64, 57, 57 }, { 67, 59, 64 }, { 59, 72, 60 }, { 65, 62, 73 },   // 女子
    { 71, 61, 65 }, { 69, 71, 66 },                                    // 錦織、ズベレフ
};


static const char *SLAM_NAME[SLAM_COUNT]  = { PN("AUSTRALIAN OPENN", "SOUTHERN OPEN"), PN("ROLAND GARROZ", "RED CLAY OPEN"),
                                              PN("WIMBLEDONN", "GREEN LAWN CHAMPIONSHIPS"), PN("US OPENN", "CITY LIGHTS OPEN") };   // 売る版は架空の大会
static const int   SLAM_SURF[SLAM_COUNT]  = { SURF_HARD, SURF_CLAY, SURF_GRASS, SURF_HARD };
static const char *SLAM_PLACE_EN[SLAM_COUNT] = { PN("MELBOURNE  -  JANUARY", "HARBOUR CITY  -  JANUARY"), PN("PARIS  -  MAY", "OLD TOWN  -  MAY"),
                                                 PN("LONDON  -  JULY", "RIVERSIDE  -  JULY"), PN("NEW YORK  -  AUGUST", "METRO CITY  -  AUGUST") };
static const char *SLAM_PLACE_JA[SLAM_COUNT] = { PN("メルボルン  -  1 月", "ハーバーシティ  -  1 月"), PN("パリ  -  5 月", "オールドタウン  -  5 月"),
                                                 PN("ロンドン  -  7 月", "リバーサイド  -  7 月"), PN("ニューヨーク  -  8 月", "メトロシティ  -  8 月") };
#define SLAM_PLACE (gLang == LANG_JA ? SLAM_PLACE_JA : SLAM_PLACE_EN)
// 予選上がりの名前（架空）
static const char *QUAL_MEN[] = { "Lukas Brandtner", "Mateo Varga", "Tomas Ruzicka", "Hugo Lefevre", "Diego Arrieta", "Kenta Moriyama",
                                  "Elias Nordqvist", "Bram Dekker", "Ivan Sokolenko", "Marco Bellandi", "Felix Hartung", "Rui Cardoso" };
static const char *QUAL_WOMEN[] = { "Anna Kowalik", "Lea Fournier", "Mia Lindgren", "Elena Moretti", "Sara Okafor", "Yui Takamura",
                                    "Nina Petrova", "Clara Vidal", "Julia Hoffer", "Ana Ribeiro", "Eva Novakova", "Lily Chen", "Zoe Marchetti" };

// 結果を 1 試合ずつ見せる状態（TourBeginReveal）
static struct { bool on; int n; int r[TOUR_SIZE], m[TOUR_SIZE]; double t0; } gRev;
const char *TourName(int slam) { return SLAM_NAME[((slam % SLAM_COUNT) + SLAM_COUNT) % SLAM_COUNT]; }
int TourSlamSurface(int slam) { return SLAM_SURF[((slam % SLAM_COUNT) + SLAM_COUNT) % SLAM_COUNT]; }
const char *TourTitle(const Tournament *t) { return t->event >= 0 ? SeasonEventName(t->event) : TourName(t->slam); }
// ラウンドの名前：決勝から数える（32 人：1 回戦・2 回戦・準々決勝・準決勝・決勝、16 人：1 回戦・準々決勝…、8 人：準々決勝…）
const char *TourRoundNameT(const Tournament *t, int round)
{
    if (t->event < 0) return TourRoundName(round);
    if (t->rr) return TextFormat(TR("ROUND ROBIN %d/3", "ラウンドロビン 第 %d 戦"), t->rrRound + 1);
    if (round < 0) return t->nQual >= 2 ? (t->qualIdx == 0 ? TR("QUALIFYING R1", "予選 1 回戦") : TR("QUALIFYING FINAL", "予選決勝")) : TR("QUALIFYING", "予選");
    int left = t->rounds - round;
    if (left == 1) return TR("FINAL", "決勝");
    if (left == 2) return TR("SEMIFINAL", "準決勝");
    if (left == 3) return TR("QUARTERFINAL", "準々決勝");
    if (round == 0) return TR("FIRST ROUND", "1 回戦");
    return TR("SECOND ROUND", "2 回戦");
}
const char *TourRoundName(int round)
{
    if (gLang == LANG_JA) return round == 0 ? "4 回戦" : round == 1 ? "準々決勝" : round == 2 ? "準決勝" : round == 3 ? "決勝" : "";
    return round == 0 ? "FOURTH ROUND" : round == 1 ? "QUARTERFINAL" : round == 2 ? "SEMIFINAL" : round == 3 ? "FINAL" : "";
}
const char *TourEntrantName(const Tournament *t, int e)
{
    if (e < 0) return "";
    if (t->slot[e] < 0) return YouName();
    if (t->event >= 0) return SeasonPlayerName(t->pool[e]);
    if (t->slot[e] == 0) return t->women ? QUAL_WOMEN[t->qual[e]] : QUAL_MEN[t->qual[e]];
    return PERSONAS[t->slot[e]].name;
}
float TourPersonaStrength(int p, int surf) { return TOUR_STR[((p % PERSONA_COUNT) + PERSONA_COUNT) % PERSONA_COUNT][surf % 3]; }
static float EntrantStr(const Tournament *t, int e)
{
    int p = t->slot[e];
    if (p < 0) return 50.0f;
    if (t->event >= 0) return SeasonPlayerStr(t->pool[e], t->surface);
    if (p == 0) return t->qstr[e];
    return TOUR_STR[p][t->surface];
}
// ランキング（シード順）：3 つのコートの強さの平均
static float RankStr(int p) { return (TOUR_STR[p][0] + TOUR_STR[p][1] + TOUR_STR[p][2]) / 3.0f; }

// 大会のラウンドごとの相手の強さの上乗せ（4 回戦・準々決勝・準決勝・決勝）。1 回戦はやさしめ、決勝は一段上へ
// シーズン：相手の実力（強さの表）で上乗せ。トップ選手（70 前後）は一段強く、下位（50 前後）は少しだけ弱く。
//   ラウンドの差はほとんどつけない（3 回戦と決勝で同じ選手なら同じ強さ）。準決勝・決勝だけ気持ち強く
static int OpponentEntrant(const Tournament *t);
float TourOpponentBoost(const Tournament *t)
{
    float str;
    if (t->qualOpp >= 0) str = SeasonPlayerStr(t->qualOpp, t->surface);
    else { int e = OpponentEntrant(t); str = e >= 0 ? EntrantStr(t, e) : 55.0f; }
    float b = Clamp((str - 56.0f) / 24.0f, -0.12f, 0.55f);
    if (t->qualOpp < 0 && t->rounds - t->round <= 2) b += 0.05f;
    if (t->event >= 0) b -= SeasonPrepBonus(t->surface) + SeasonMatchMods(t, NULL);   // シーズン：コーチ・コートの慣れ・作戦・地元の声援で相手が少し楽に
    return b;
}
float TourBoostT(const Tournament *t) { return TourBoost(4 - (t->rounds - t->round)); }   // 決勝から数えて同じ上乗せ（決勝 = 最後の値）
float TourBoost(int round) { static const float B[4] = { -0.5f, -0.2f, 0.15f, 0.35f }; return B[round < 0 ? 0 : round > 3 ? 3 : round]; }

void TourStart(Tournament *t, bool women, int slam, int setsToWin)
{
    // シーズンの記録は残す
    bool season = t->season && t->active; int titles = t->seasonTitles; bool won[SLAM_COUNT]; memcpy(won, t->seasonWon, sizeof(won));
    memset(t, 0, sizeof(*t));
    gRev.on = false;
    if (season) { t->season = true; t->seasonTitles = titles; memcpy(t->seasonWon, won, sizeof(won)); }
    t->active = true; t->women = women; t->slam = slam; t->surface = TourSlamSurface(slam); t->setsToWin = setsToWin;
    t->size = 16; t->rounds = 4; t->event = -1; t->qualOpp = -1; t->nEnt = 16;
    #undef TOUR_SIZE
    #define TOUR_SIZE 16   // グランドスラムだけのモードは 16 人
    // 出る選手：そのツアーの選手を全員（強い順に並べる）
    int pool[TOUR_SIZE], np = 0;
    for (int i = 0; i < TourPersonaCount(women) && np < TOUR_SIZE - 1; i++)
        if (TourPersonaAt(women, i) != gYouPersona) pool[np++] = TourPersonaAt(women, i);   // 自分が使う選手は出ない
    for (int i = 0; i < np; i++) for (int j = i + 1; j < np; j++) if (RankStr(pool[j]) > RankStr(pool[i])) { int x = pool[i]; pool[i] = pool[j]; pool[j] = x; }
    // シードは 4 人：1 は一番上、2 は一番下、3・4 は 5 番目と 12 番目（くじ）。前は 8 人で、1 回戦の 8 試合すべてにシードがいた（自分の初戦は必ずシード）
    for (int i = 0; i < TOUR_SIZE; i++) t->slot[i] = -2;   // まだ空き
    int nSeed = np < 4 ? np : 4;
    int pos34[2] = { 4, 11 };
    if (GetRandomValue(0, 1)) { pos34[0] = 11; pos34[1] = 4; }
    for (int s = 0; s < nSeed; s++) {
        int pos = s == 0 ? 0 : s == 1 ? TOUR_SIZE - 1 : pos34[s - 2];
        t->slot[pos] = pool[s]; t->seed[pos] = s + 1;
    }
    // 自分は 7〜10 番目のどれか（くじ）：1 回戦はシードなし、準々決勝で第 3 か第 4 シード、準決勝で第 1 か第 2 シード
    { static const int MINE[4] = { 6, 7, 8, 9 }; t->slot[MINE[GetRandomValue(0, 3)]] = -1; }
    // 残り：シードのない選手と予選上がりを、空いた枠にくじで
    int rest[TOUR_SIZE], nr = 0;
    for (int s = nSeed; s < np; s++) rest[nr++] = pool[s];
    int free[TOUR_SIZE], nf = 0;
    for (int i = 0; i < TOUR_SIZE; i++) if (t->slot[i] == -2) free[nf++] = i;
    while (nr < nf) rest[nr++] = 0;
    for (int i = nr - 1; i > 0; i--) { int j = GetRandomValue(0, i); int x = rest[i]; rest[i] = rest[j]; rest[j] = x; }
    int nq = women ? (int)(sizeof(QUAL_WOMEN) / sizeof(char *)) : (int)(sizeof(QUAL_MEN) / sizeof(char *));
    int qorder[16]; for (int i = 0; i < nq; i++) qorder[i] = i;
    for (int i = nq - 1; i > 0; i--) { int j = GetRandomValue(0, i); int x = qorder[i]; qorder[i] = qorder[j]; qorder[j] = x; }
    int qi = 0;
    for (int i = 0; i < nf; i++) {
        int e = free[i]; t->slot[e] = rest[i];
        if (rest[i] == 0) { t->qual[e] = qorder[qi++ % nq]; t->qstr[e] = RandRange(44.0f, 56.0f); }
    }
    for (int i = 0; i < TOUR_SIZE; i++) t->ent[0][i] = i;
    for (int r = 0; r < 4; r++) for (int m = 0; m < TOUR_SIZE / 2; m++) t->winner[r][m] = -1;
    #undef TOUR_SIZE
    #define TOUR_SIZE 32
}

// シーズン：出場者（強い順）を組み合わせ表に入れる。シードは決まった位置、ほかはくじ。youAt：自分の順番（-1 = 出ない）
void TourStartDraw(Tournament *t, bool women, int size, int surface, int setsToWin, const int *poolIdx, const int *persona, int n, int nSeeds, int youAt)
{
    memset(t, 0, sizeof(*t));
    gRev.on = false;
    t->active = true; t->women = women; t->slam = 0; t->surface = surface; t->setsToWin = setsToWin;
    t->size = size; t->rounds = size == 32 ? 5 : size == 16 ? 4 : 3; t->event = -1; t->qualOpp = -1; t->nEnt = size;
    for (int i = 0; i < size; i++) { t->slot[i] = -2; t->pool[i] = -1; }
    // シードの位置（0 始まり）：1 は一番上、2 は一番下、3・4 は四分の一の境目、5〜8 は八分の一の境目（くじ）
    int pos[8] = { 0, size - 1 }, np = 2;
    if (size >= 16) { int a = size / 4, b = size - 1 - size / 4; if (size == 16) { a = 4; b = 11; } if (GetRandomValue(0, 1)) { int x = a; a = b; b = x; } pos[np++] = a; pos[np++] = b; }
    if (size >= 32) { int q[4] = { 7, 15, 16, 24 }; for (int i = 3; i > 0; i--) { int j = GetRandomValue(0, i); int x = q[i]; q[i] = q[j]; q[j] = x; } for (int i = 0; i < 4; i++) pos[np++] = q[i]; }
    if (nSeeds > np) nSeeds = np;
    if (nSeeds > n) nSeeds = n;
    for (int s2 = 0; s2 < nSeeds; s2++) { int e = pos[s2]; t->slot[e] = persona[s2]; t->pool[e] = poolIdx[s2]; t->seed[e] = s2 + 1; }
    int freeS[TOUR_SIZE], nf = 0;
    for (int i = 0; i < size; i++) if (t->slot[i] == -2) freeS[nf++] = i;
    for (int i = nf - 1; i > 0; i--) { int j = GetRandomValue(0, i); int x = freeS[i]; freeS[i] = freeS[j]; freeS[j] = x; }
    int k = 0;
    for (int s2 = nSeeds; s2 < n && k < nf; s2++, k++) { int e = freeS[k]; t->slot[e] = persona[s2]; t->pool[e] = poolIdx[s2]; }
    (void)youAt;
    for (int i = 0; i < size; i++) if (t->slot[i] == -2) { t->slot[i] = 0; t->pool[i] = -2; }   // 足りない枠（ないはず）
    for (int i = 0; i < size; i++) t->ent[0][i] = i;
    for (int r = 0; r < TOUR_ROUNDS; r++) for (int m = 0; m < TOUR_SIZE / 2; m++) t->winner[r][m] = -1;
}

void TourStartSeason(Tournament *t, bool women, int setsToWin)
{
    memset(t, 0, sizeof(*t));
    t->season = true; t->active = true;   // TourStart にシーズンを引き継がせる
    TourStart(t, women, 0, setsToWin);
}

// シーズンの次の大会へ。もうなければ false
bool TourNextSlam(Tournament *t)
{
    if (!t->season || t->slam >= SLAM_COUNT - 1) return false;
    TourStart(t, t->women, t->slam + 1, t->setsToWin);
    return true;
}

// 自分の今の試合の相手（選手の番号。0 = 予選上がり）。もう試合がなければ -1
static int RROpponent(const Tournament *t);
static void RRPlayRound(Tournament *t, int mineWon, const Score *ms);
static int OpponentEntrant(const Tournament *t)
{
    if (t->active && t->rr && !t->playerOut) return RROpponent(t);
    if (!t->active || t->playerOut || t->champion || t->round >= t->rounds) return -1;
    int n = t->size >> t->round;
    for (int i = 0; i < n; i++) {
        int e = t->ent[t->round][i];
        if (t->slot[e] < 0) return t->ent[t->round][i ^ 1];
    }
    return -1;
}
int TourOpponent(const Tournament *t)
{
    if (t->active && t->qualOpp >= 0) return SeasonPlayerPersona(t->qualOpp);   // シーズンの予選
    int e = OpponentEntrant(t);
    return e < 0 ? -1 : t->slot[e];
}
const char *TourOpponentName(const Tournament *t)
{
    if (t->active && t->qualOpp >= 0) return SeasonPlayerName(t->qualOpp);
    int e = OpponentEntrant(t);
    return e < 0 ? "" : TourEntrantName(t, e);
}

void TourScoreText(const Score *s, int a, char *out, int n);
static void ScoreText2(const Score *s, int a, char *out, int n) { TourScoreText(s, a, out, n); }
int TourOpponentPool(const Tournament *t)
{
    if (!t->active || t->event < 0) return -1;
    if (t->qualOpp >= 0) return t->qualOpp;
    int e = OpponentEntrant(t);
    return e >= 0 ? t->pool[e] : -1;
}
void TourScoreText(const Score *s, int a, char *out, int n)
{
    out[0] = 0;
    for (int k = 0; k < s->nSetsDone && k < 5; k++) {
        char b[16];
        snprintf(b, sizeof(b), "%s%d-%d", k ? " " : "", s->setScore[k][a], s->setScore[k][1 - a]);
        strncat(out, b, n - strlen(out) - 1);
    }
}

// 選手どうしの試合：1 ポイントずつ、強さの差で取る確率を決める
static int SimMatch(const Tournament *t, int ea, int eb, char *score, int n)
{
    float sa = EntrantStr(t, ea) / 100.0f, sb = EntrantStr(t, eb) / 100.0f;
    float p = Clamp(0.5f + (sa - sb) * (t->event >= 0 ? 0.65f : 0.40f), 0.28f, 0.72f);   // シーズン：強さの差をはっきり効かせる（前の 0.32 では上位シードが初戦で 15〜45% 負けていた）。たまに番狂わせ
    Score s = { 0 };
    // シーズン：ほかの選手どうしの試合は、自分の試合の長さ（1 セット・タイブレーク）にかかわらず本当の形式で決める
    //   （タイブレーク 1 本で決めると番狂わせだらけになり、上位の選手が初戦でどんどん消えていた。ランキングも荒れる）
    int stw = t->event >= 0 ? ((SeasonEventTier(t->event) == 0 && !t->women) ? 3 : 2) : t->setsToWin;
    s.setsToWin = LenSets(stw); s.setGames = LenGames(stw);
    if (stw == 0) { s.tbOnly = true; s.tiebreak = true; }   // タイブレークだけの大会：ほかの試合もタイブレーク
    for (int i = 0; i < 4000 && !s.over; i++) AwardPoint(&s, RandRange(0.0f, 1.0f) < p ? 0 : 1);
    int w = s.sets[0] > s.sets[1] ? 0 : 1;
    ScoreText2(&s, w, score, n);
    return w == 0 ? ea : eb;
}

// 自分の試合が終わった：結果を記録して、同じラウンドのほかの試合を決め、次のラウンドへ
void TourRecordPlayerMatch(Tournament *t, bool playerWon, const Score *s)
{
    if (!t->active || t->round >= t->rounds) return;
    if (t->qualOpp >= 0) {   // シーズンの予選：全部勝てば本戦（予選上がりの枠へ）、負ければ大会はここまで
        int me = -1;
        for (int i = 0; i < t->size; i++) if (t->slot[i] < 0) me = i;
        if (playerWon && t->qualIdx + 1 < t->nQual) { t->qualIdx++; t->qualOpp = t->qualList[t->qualIdx]; return; }   // 予選の次の試合へ
        if (!playerWon && me >= 0) { t->slot[me] = SeasonPlayerPersona(t->qualOpp); t->pool[me] = t->qualOpp; t->qmark[me] = 1; }   // 予選の相手が本戦へ
        t->qualOpp = -1;
        if (!playerWon) { t->playerOut = true; t->outRound = -1; TourSimRest(t); }
        return;
    }
    if (t->rr) { RRPlayRound(t, playerWon, s); return; }   // ファイナルの総当たり
    int r = t->round, n = t->size >> r;
    for (int m = 0; m < n / 2; m++) {
        int ea = t->ent[r][2 * m], eb = t->ent[r][2 * m + 1];
        bool mine = t->slot[ea] < 0 || t->slot[eb] < 0;
        if (mine) {
            int me = t->slot[ea] < 0 ? ea : eb, other = me == ea ? eb : ea;
            t->winner[r][m] = playerWon ? me : other;
            ScoreText2(s, playerWon ? 0 : 1, t->score[r][m], sizeof(t->score[r][m]));
        } else {
            t->winner[r][m] = SimMatch(t, ea, eb, t->score[r][m], sizeof(t->score[r][m]));
        }
        t->ent[r + 1][m] = t->winner[r][m];
    }
    if (!playerWon) {
        t->playerOut = true;
        // 残りのラウンドも決めて、優勝者まで出す
        t->outRound = r;
        t->round = r + 1;
        TourSimRest(t);
        return;
    }
    if (r == t->rounds - 1) {
        t->champion = true; t->round = t->rounds;
        if (t->season && !t->seasonWon[t->slam]) { t->seasonWon[t->slam] = true; t->seasonTitles++; }
        return;
    }
    t->round++;
}

// ---- ファイナルの総当たり ----
// 組の中の対戦（試合目 k）：0 試合目 0-1・2-3、1 試合目 0-2・1-3、2 試合目 0-3・1-2
static const int RR_PAIR[3][2][2] = { { { 0, 1 }, { 2, 3 } }, { { 0, 2 }, { 1, 3 } }, { { 0, 3 }, { 1, 2 } } };
static int GroupMember(const Tournament *t, int g, int pos) { for (int e = 0; e < t->nEnt; e++) if (t->grp[e] == g && t->gpos[e] == pos) return e; return -1; }
void TourSetupRR(Tournament *t)
{
    // シードの順（組み合わせ表の seed）：1 は A、2 は B、3・4 は分けてくじ、5〜8 も分けてくじ
    int bySeed[8], n = 0;
    for (int sd = 1; sd <= 8; sd++) for (int e = 0; e < t->size; e++) if (t->seed[e] == sd) bySeed[n++] = e;
    for (int e = 0; e < t->size && n < 8; e++) { bool in = false; for (int k = 0; k < n; k++) if (bySeed[k] == e) in = true; if (!in) bySeed[n++] = e; }
    int cnt[2] = { 0, 0 };
    for (int k = 0; k < 8; k++) {
        int g = k == 0 ? 0 : k == 1 ? 1 : (k % 2 == 0 ? GetRandomValue(0, 1) : 1 - t->grp[bySeed[k - 1]]);
        if (cnt[g] >= 4) g = 1 - g;
        t->grp[bySeed[k]] = (signed char)g; t->gpos[bySeed[k]] = (signed char)cnt[g]++;
    }
    t->nEnt = 8; t->rr = true; t->rrRound = 0;
    memset(t->rrW, 0, sizeof(t->rrW)); memset(t->rrL, 0, sizeof(t->rrL)); memset(t->rrBeat, 0, sizeof(t->rrBeat));
}
static int RROpponent(const Tournament *t)
{
    int me = -1; for (int e = 0; e < t->nEnt; e++) if (t->slot[e] < 0) me = e;
    if (me < 0 || t->rrRound >= 3) return -1;
    for (int m = 0; m < 2; m++) {
        int a = GroupMember(t, t->grp[me], RR_PAIR[t->rrRound][m][0]), b = GroupMember(t, t->grp[me], RR_PAIR[t->rrRound][m][1]);
        if (a == me) return b;
        if (b == me) return a;
    }
    return -1;
}
static int SimMatch(const Tournament *t, int ea, int eb, char *score, int n);
// 総当たりの 1 試合目分を決める（自分の試合は mineWon で）。終わったら準決勝の表を作る
static void RRPlayRound(Tournament *t, int mineWon, const Score *ms)
{
    for (int g = 0; g < 2; g++) for (int m = 0; m < 2; m++) {
        int a = GroupMember(t, g, RR_PAIR[t->rrRound][m][0]), b = GroupMember(t, g, RR_PAIR[t->rrRound][m][1]);
        if (a < 0 || b < 0) continue;
        int w; char *sc = t->rrScore[t->rrRound][g * 2 + m];
        if (t->slot[a] < 0 || t->slot[b] < 0) {
            int me = t->slot[a] < 0 ? a : b, other = me == a ? b : a;
            w = mineWon ? me : other;
            if (ms) TourScoreText(ms, mineWon ? 0 : 1, sc, 24); else sc[0] = 0;
        } else w = SimMatch(t, a, b, sc, 24);
        int l = w == a ? b : a;
        t->rrW[w]++; t->rrL[l]++; t->rrBeat[w][l] = 1;
    }
    t->rrRound++;
    if (t->rrRound < 3) return;
    // 順位：勝ち数、同じなら直接対決、それでも同じならくじ
    int top[2][2];
    for (int g = 0; g < 2; g++) {
        int mem[4]; for (int p = 0; p < 4; p++) mem[p] = GroupMember(t, g, p);
        for (int i = 0; i < 4; i++) for (int j = i + 1; j < 4; j++) {
            int x = mem[i], y = mem[j];
            bool swap = t->rrW[y] > t->rrW[x] || (t->rrW[y] == t->rrW[x] && t->rrBeat[y][x]);
            if (swap) { mem[i] = y; mem[j] = x; }
        }
        top[g][0] = mem[0]; top[g][1] = mem[1];
    }
    // 準決勝：A1 対 B2、B1 対 A2。ここからは 4 人の勝ち抜き（表は size 4・2 ラウンド）
    t->rr = false;
    t->size = 4; t->rounds = 2; t->round = 0;
    t->ent[0][0] = top[0][0]; t->ent[0][1] = top[1][1]; t->ent[0][2] = top[1][0]; t->ent[0][3] = top[0][1];
    for (int r = 0; r < TOUR_ROUNDS; r++) for (int m = 0; m < TOUR_SIZE / 2; m++) t->winner[r][m] = -1;
    bool meIn = false; for (int i = 0; i < 4; i++) if (t->slot[t->ent[0][i]] < 0) meIn = true;
    bool meThere = false; for (int e = 0; e < t->nEnt; e++) if (t->slot[e] < 0) meThere = true;
    if (meThere && !meIn) { t->rrOut = true; t->playerOut = true; t->outRound = -2; TourSimRest(t); }
}
int TourEntrantWins(const Tournament *t, int e)
{
    int wins = 0, last = t->rr ? -1 : t->rounds;
    for (int r = 1; r <= last; r++) for (int j = 0; j < (t->size >> r); j++) if (t->ent[r][j] == e) wins = r;
    return wins;
}

// 自分がいない残りの試合（今のラウンドから決勝まで）をすべて決める
void TourSimRest(Tournament *t)
{
    while (t->rr) RRPlayRound(t, 0, NULL);   // ファイナル：総当たりの残りから
    for (int rr = t->round; rr < t->rounds; rr++) {
        int nn = t->size >> rr;
        for (int m = 0; m < nn / 2; m++) {
            if (t->winner[rr][m] >= 0) continue;
            t->winner[rr][m] = SimMatch(t, t->ent[rr][2 * m], t->ent[rr][2 * m + 1], t->score[rr][m], sizeof(t->score[rr][m]));
            t->ent[rr + 1][m] = t->winner[rr][m];
        }
    }
    t->round = t->rounds;
}

// 組み合わせ表
static void DrawTrophy(int cx, int cy, float s, float time)
{
    Color gold = { 235, 190, 60, 255 }, dark = { 170, 125, 30, 255 };
    DrawRectangle(cx - (int)(40 * s), cy + (int)(70 * s), (int)(80 * s), (int)(16 * s), dark);       // 台
    DrawRectangle(cx - (int)(10 * s), cy + (int)(30 * s), (int)(20 * s), (int)(42 * s), gold);       // 柄
    DrawCircleSector((Vector2){ (float)cx, (float)cy - 10 * s }, 48 * s, 0, 180, 24, gold);          // 杯
    DrawRectangle(cx - (int)(48 * s), cy - (int)(40 * s), (int)(96 * s), (int)(30 * s), gold);
    DrawRing((Vector2){ cx - 52 * s, cy - 20 * s }, 12 * s, 18 * s, 90, 270, 16, dark);               // 取っ手
    DrawRing((Vector2){ cx + 52 * s, cy - 20 * s }, 12 * s, 18 * s, -90, 90, 16, dark);
    for (int i = 0; i < 40; i++) {   // 紙吹雪
        float x = cx + sinf(i * 12.9898f) * 300.0f, y = fmodf(i * 37.0f + time * (60.0f + i % 7 * 15.0f), 520.0f) - 260.0f + cy;
        Color c = (Color[]){ RED, YELLOW, SKYBLUE, GREEN, PINK, ORANGE }[i % 6];
        DrawRectangle((int)x, (int)y, 8, 5, c);
    }
}

static Color SlamColor(int slam)
{
    return slam == 0 ? (Color){ 20, 70, 130, 255 } : slam == 1 ? (Color){ 120, 55, 30, 255 } : slam == 2 ? (Color){ 30, 70, 40, 255 } : (Color){ 25, 40, 95, 255 };
}

// ---- 結果を 1 試合ずつ見せる（自分の試合が終わって組み合わせ表に戻ったとき） ----
//   その試合の 2 人が光る → 負けた方が暗くなる → 勝った方の名前が次のラウンドへ進む → スコアが出る
static float StepLen(int r) { return r >= 2 ? 1.25f : 0.95f; }   // 準決勝と決勝はゆっくり
void TourBeginReveal(const Tournament *t, int fromRound)
{
    gRev.n = 0;
    for (int r = fromRound; r < t->rounds; r++) {
        int n = t->size >> r;
        int mine = -1;
        for (int m = 0; m < n / 2; m++) if (t->slot[t->ent[r][2 * m]] < 0 || t->slot[t->ent[r][2 * m + 1]] < 0) mine = m;
        if (mine >= 0 && t->winner[r][mine] >= 0) { gRev.r[gRev.n] = r; gRev.m[gRev.n++] = mine; }   // 自分の試合を最初に
        for (int m = 0; m < n / 2 && gRev.n < TOUR_SIZE; m++)
            if (m != mine && t->winner[r][m] >= 0) { gRev.r[gRev.n] = r; gRev.m[gRev.n++] = m; }
    }
    gRev.on = gRev.n > 0;
    gRev.t0 = GetTime() + 0.5;   // 表が出てから少し待って始める
}
static double RevealTotal(void) { double s = 0; for (int i = 0; i < gRev.n; i++) s += StepLen(gRev.r[i]); return s; }
bool TourRevealActive(void) { return gRev.on && GetTime() - gRev.t0 < RevealTotal(); }
void TourRevealSkip(void) { gRev.t0 = GetTime() - RevealTotal() - 1.0; }
// 試合 (r, m) の見せ方：-1 = まだ見せない、0〜1 = 見せている途中、2 = 見せ終わった（または見せる対象でない）
static float RevPhase(int r, int m)
{
    if (!gRev.on) return 2.0f;
    double t = GetTime() - gRev.t0;
    for (int i = 0; i < gRev.n; i++) {
        float len = StepLen(gRev.r[i]);
        if (gRev.r[i] == r && gRev.m[i] == m) return t < 0.0 ? -1.0f : (t < len ? (float)(t / len) : 2.0f);
        t -= len;
    }
    return 2.0f;
}
static float Ease(float x) { x = Clamp01(x); return x * x * (3.0f - 2.0f * x); }
// 2 つの色の間（raylib の色を混ぜる関数は古い版にないので自前で）
static Color MixColor(Color a, Color b, float k)
{
    k = Clamp01(k);
    return (Color){ (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k),
                    (unsigned char)(a.b + (b.b - a.b) * k), (unsigned char)(a.a + (b.a - a.a) * k) };
}

// 大会の案内（優勝・負け・次の試合）
const char *TourEndMessage(const Tournament *t)
{
    const char *msg;
    if (t->event >= 0) {   // シーズンの大会
        int pts = SeasonPointsForResult(t);
        if (t->champion) msg = TextFormat(TR("CHAMPION!  +%d points   Enter: calendar", "優勝！  +%d ポイント   Enter：予定表へ"), pts);
        else if (t->playerOut && t->rrOut) msg = TextFormat(TR("Out in the round robin.  +%d points   Enter: calendar", "ラウンドロビンで敗退  +%d ポイント   Enter：予定表へ"), pts);
        else if (t->playerOut && t->retired) msg = TextFormat(TR("Retired injured (%s).  +%d points   Enter: calendar", "けがで棄権（%s）  +%d ポイント   Enter：予定表へ"), TourRoundNameT(t, t->outRound), pts);
        else if (t->playerOut) msg = TextFormat(TR("You lost in the %s.  +%d points   Enter: calendar", "%sで負けた  +%d ポイント   Enter：予定表へ"), TourRoundNameT(t, t->outRound), pts);
        else if (t->qualOpp >= 0) msg = TextFormat(TR("%s: vs %s   -   Enter: play", "%s：対 %s   -   Enter：試合開始"), TourRoundNameT(t, -1), TourOpponentName(t));
        else msg = TextFormat(TR("Next: %s vs %s (%s, win chance %d%%)   -   Enter: play", "次：%s  対 %s（%s・予想勝率 %d%%）   -   Enter：試合開始"), TourRoundNameT(t, t->round), TourOpponentName(t), SeasonH2HText(TourOpponentPool(t)), SeasonPredPct(TourOpponentPool(t)));
        return msg;
    }
    if (t->champion) {
        if (t->season && t->slam < SLAM_COUNT - 1) msg = TextFormat(TR("CHAMPION!   Enter: next slam (%s)", "優勝！   Enter：次の大会（%s）"), SLAM_NAME[t->slam + 1]);
        else if (t->season && t->seasonTitles == SLAM_COUNT) msg = TR("CALENDAR GRAND SLAM!!   Enter: back to title", "年間グランドスラム達成！！   Enter：タイトルに戻る");
        else if (t->season) msg = TextFormat(TR("CHAMPION!   Season: %d of 4 slams   Enter: back to title", "優勝！   シーズン：4 大会中 %d 大会   Enter：タイトルに戻る"), t->seasonTitles);
        else msg = TR("CHAMPION!   Enter: back to title", "優勝！   Enter：タイトルに戻る");
    } else if (t->playerOut) {
        if (t->season && t->slam < SLAM_COUNT - 1)
            msg = TextFormat(TR("You lost in the %s.   Enter: next slam (%s)", "%sで負けた   Enter：次の大会（%s）"), TourRoundName(t->outRound), SLAM_NAME[t->slam + 1]);
        else if (t->season)
            msg = TextFormat(TR("You lost in the %s.   Season: %d of 4 slams   Enter: back to title", "%sで負けた   シーズン：4 大会中 %d 大会   Enter：タイトルに戻る"), TourRoundName(t->outRound), t->seasonTitles);
        else
            msg = TextFormat(TR("You lost in the %s.   Enter: back to title", "%sで負けた   Enter：タイトルに戻る"), TourRoundName(t->outRound));
    } else {
        float tb = TourBoost(t->round);
        const char *hard = tb < -0.3f ? TR("  (easier)", "（やさしめ）") : tb > 0.25f ? TR("  (tougher)", "（手ごわい）") : "";
        msg = TextFormat(TR("Next: %s vs %s%s   -   Enter: play", "次：%s  対 %s%s   -   Enter：試合開始"), TourRoundName(t->round), TourOpponentName(t), hard);
    }
    return msg;
}

// シーズンの画面の色（ハブと同じ。release/mock/Main.dc.html）
#define T_BG    UiHex(0x0A111C)
#define T_CARD  UiHex(0x111B2A)
#define T_CARDB UiHex(0x1E2B3F)
#define T_LIME  UiHex(0xC9F04A)
#define T_GOLD  UiHex(0xE8C24A)
#define T_MUTED UiHex(0x8A97AB)
#define T_TEXT  UiHex(0xE8EDF5)
#define T_ME    UiHex(0x1F3156)
static void TCard(float x, float y, float w, float h, Color fill)   // 角丸のカード（枠つき）
{
    DrawRectangleRounded((Rectangle){ x, y, w, h }, 12.0f / fminf(w, h), 8, T_CARDB);
    DrawRectangleRounded((Rectangle){ x + 1, y + 1, w - 2, h - 2 }, 11.0f / fminf(w - 2, h - 2), 8, fill);
}
static Color SurfAccent(int s) { return s == SURF_CLAY ? UiHex(0xD9733B) : s == SURF_GRASS ? UiHex(0x3FA35B) : UiHex(0x2F6FE0); }
// シーズンの予選：本戦の組み合わせ表は、予選を勝ち抜いてから出す。ここでは予選の道のりだけ
static void DrawQualifying(const Tournament *t, int W, int H, float time)
{
    ClearBackground(T_BG);
    DrawRectangle(0, 0, W, 6, SurfAccent(t->surface));
    const char *title = TourTitle(t);
    UiDrawText(title, W / 2 - UiMeasureText(title, 44) / 2, 30, 44, SeasonEventTier(t->event) == 0 ? T_GOLD : T_TEXT);
    const char *sub = TextFormat("%s  -  %s", SeasonEventPlace(t->event), TR("QUALIFYING", "予選"));
    UiDrawText(sub, W / 2 - UiMeasureText(sub, 20) / 2, 84, 20, LIGHTGRAY);
    const char *ex = TextFormat(TR("Win %d qualifying match%s to reach the main draw of %d.", "予選を %d 試合勝ち抜くと、%d 人の本戦に入れる"), t->nQual, t->nQual > 1 ? "es" : "", t->size);
    if (gLang == LANG_JA) ex = TextFormat("予選を %d 試合勝ち抜くと、%d 人の本戦に入れる", t->nQual, t->size);
    UiDrawText(ex, W / 2 - UiMeasureText(ex, 20) / 2, 124, 20, RAYWHITE);
    int bw = 360, gap = 60, x0 = W / 2 - (t->nQual * bw + (t->nQual - 1) * gap) / 2, y0 = 220;
    for (int q = 0; q < t->nQual; q++) {
        int x = x0 + q * (bw + gap);
        bool cur = q == t->qualIdx, done = q < t->qualIdx;
        TCard((float)x, (float)y0, (float)bw, 200, cur ? T_ME : T_CARD);
        if (cur) DrawRectangleRoundedLinesEx((Rectangle){ (float)x, (float)y0, (float)bw, 200 }, 12.0f / 200.0f, 8, 2.0f, Fade(T_LIME, 0.6f + 0.4f * sinf(time * 4.0f)));
        const char *rn = t->nQual >= 2 ? (q == 0 ? TR("QUALIFYING R1", "予選 1 回戦") : TR("QUALIFYING FINAL", "予選決勝")) : TR("QUALIFYING", "予選");
        UiDrawText(rn, x + 20, y0 + 16, 22, cur ? T_LIME : T_MUTED);
        int op = t->qualList[q];
        UiDrawText(TR("vs", "対"), x + 20, y0 + 60, 20, LIGHTGRAY);
        UiDrawText(SeasonPlayerName(op), x + 20, y0 + 88, 28, done ? GRAY : RAYWHITE);
        UiDrawText(TextFormat(TR("Ranking #%d", "ランキング %d 位"), SeasonRank(op)), x + 20, y0 + 128, 18, LIGHTGRAY);
        const char *h2h = SeasonH2HText(op);
        if (h2h[0]) UiDrawText(h2h, x + 20, y0 + 154, 18, (Color){ 150, 200, 255, 255 });
        if (done) UiDrawText(TR("WON", "勝ち"), x + bw - 80, y0 + 16, 22, (Color){ 120, 220, 130, 255 });
        if (q + 1 < t->nQual) DrawTriangle((Vector2){ (float)x + bw + 18, (float)y0 + 85 }, (Vector2){ (float)x + bw + 18, (float)y0 + 115 }, (Vector2){ (float)x + bw + 42, (float)y0 + 100 }, Fade(RAYWHITE, 0.6f));
    }
    const char *nd = TextFormat(TR("Main draw: %d players  -  shown after you qualify", "本戦：%d 人  -  予選を勝ち抜いたら組み合わせが出る"), t->size);
    UiDrawText(nd, W / 2 - UiMeasureText(nd, 18) / 2, y0 + 240, 18, Fade(LIGHTGRAY, 0.8f));
    const char *msg = TourEndMessage(t);
    UiDrawText(msg, W / 2 - UiMeasureText(msg, 24) / 2, H - 70, 24, T_LIME);
}

// ファイナルの総当たり：2 つの組の表（勝敗）と、終わった試合の結果
static void DrawRR(const Tournament *t, int W, int H, float time)
{
    ClearBackground(T_BG);
    DrawRectangle(0, 0, W, 6, T_GOLD);
    const char *title = TourTitle(t);
    UiDrawText(title, W / 2 - UiMeasureText(title, 44) / 2, 24, 44, T_GOLD);
    const char *sub = TextFormat("%s  -  %s", SeasonEventPlace(t->event), TR("ROUND ROBIN: top 2 of each group reach the semifinals", "ラウンドロビン：各組の上位 2 人が準決勝へ"));
    UiDrawText(sub, W / 2 - UiMeasureText(sub, 18) / 2, 78, 18, LIGHTGRAY);
    for (int g = 0; g < 2; g++) {
        int x = 80 + g * 580, y = 130, w = 520;
        TCard((float)x, (float)y, (float)w, 230, T_CARD);
        UiDrawText(g == 0 ? TR("GROUP A", "グループ A") : TR("GROUP B", "グループ B"), x + 20, y + 14, 24, T_LIME);
        UiDrawText(TR("W-L", "勝敗"), x + w - 90, y + 18, 18, LIGHTGRAY);
        int mem[4]; for (int p = 0; p < 4; p++) mem[p] = GroupMember(t, g, p);
        for (int i = 0; i < 4; i++) for (int j = i + 1; j < 4; j++) if (mem[i] >= 0 && mem[j] >= 0 && (t->rrW[mem[j]] > t->rrW[mem[i]] || (t->rrW[mem[j]] == t->rrW[mem[i]] && t->rrBeat[mem[j]][mem[i]]))) { int x2 = mem[i]; mem[i] = mem[j]; mem[j] = x2; }
        for (int i = 0; i < 4; i++) {
            int e = mem[i]; if (e < 0) continue;
            int ry = y + 56 + i * 42;
            bool me = t->slot[e] < 0;
            if (me) DrawRectangleRounded((Rectangle){ (float)x + 10, (float)ry - 4, (float)w - 20, 36 }, 0.3f, 6, T_ME);
            if (i == 1) DrawRectangle(x + 10, ry + 34, w - 20, 2, Fade(T_LIME, 0.4f));   // 準決勝に進める線
            UiDrawText(TextFormat("%d", i + 1), x + 20, ry, 22, i < 2 ? T_LIME : T_MUTED);
            UiDrawText(t->seed[e] ? TextFormat("[%d] %s", t->seed[e], TourEntrantName(t, e)) : TourEntrantName(t, e), x + 56, ry, 22, me ? T_LIME : T_TEXT);
            UiDrawText(TextFormat("%d-%d", t->rrW[e], t->rrL[e]), x + w - 90, ry, 22, RAYWHITE);
        }
    }
    // 終わった試合
    int y = 390;
    for (int k = 0; k < t->rrRound && k < 3; k++) {
        UiDrawText(TextFormat(TR("Match day %d", "第 %d 戦"), k + 1), 80, y, 18, LIGHTGRAY);
        for (int g = 0; g < 2; g++) for (int m = 0; m < 2; m++) {
            int a = GroupMember(t, g, RR_PAIR[k][m][0]), b = GroupMember(t, g, RR_PAIR[k][m][1]);
            if (a < 0 || b < 0) continue;
            int w = t->rrBeat[a][b] ? a : b, l = w == a ? b : a;
            UiDrawText(TextFormat(TR("%s d. %s  %s", "%s が %s に勝ち  %s"), TourEntrantName(t, w), TourEntrantName(t, l), t->rrScore[k][g * 2 + m]), 200 + g * 540, y + m * 24, 16, (t->slot[w] < 0 || t->slot[l] < 0) ? T_LIME : T_TEXT);
        }
        y += 58;
    }
    const char *msg = TourEndMessage(t);
    UiDrawText(msg, W / 2 - UiMeasureText(msg, 24) / 2, H - 60, 24, T_LIME);
    (void)time;
}

static void TourDrawInner(const Tournament *t, int W, int H, float time);
static void DrawRivalLine(const Tournament *t, int W, int y)   // 因縁の対決なら、次の試合の上に理由を出す
{
    if (t->event < 0 || t->playerOut || t->champion) return;
    const char *rv = SeasonRivalText(TourOpponentPool(t));
    if (!rv[0]) return;
    int fs = 20, w = UiMeasureText(rv, fs) + 30;
    DrawRectangleRounded((Rectangle){ (float)(W / 2 - w / 2), (float)y - 4, (float)w, (float)fs + 10 }, 0.5f, 8, Fade(UiHex(0xE86A9A), 0.22f));
    UiDrawText(rv, W / 2 - (w - 30) / 2, y, fs, UiHex(0xF2A0BE));
}
void TourDraw(const Tournament *t, int W, int H, float time)
{
    if (t->event >= 0) UiSdfTextMode(true);   // シーズン：ハブと同じ字
    TourDrawInner(t, W, H, time);
    if (!TourRevealActive()) {   // 次の試合：予想勝率と対戦成績（シーズン）、因縁ならその理由
        int yb = H - (t->event >= 0 && t->qualOpp >= 0 ? 106 : t->rr ? 96 : 92);
        const char *pl = (t->event >= 0 && t->active && !t->playerOut && !t->champion) ? SeasonPreMatchLine(TourOpponentPool(t), t->round, t->rr) : "";
        (void)pl;   // 予想勝率は「次：」の行に入れた
        DrawRivalLine(t, W, yb);
        if (t->event >= 0) SeasonBracketExtras(t, W, yb - 62);   // 分析担当の報告と作戦（1〜4）
    }
    if (t->event >= 0 && !t->champion) {   // 試合のあと：ニュースの見出し
        const char *nh = SeasonLatestMatchHeadline();
        if (nh[0]) {
            const char *tag = TR("NEWS", "ニュース");
            int tw = UiMeasureText(tag, 16) + 16, y0 = H - 30;
            DrawRectangleRounded((Rectangle){ 20, (float)y0 - 4, (float)tw, 24 }, 0.5f, 6, Fade((Color){ 201, 240, 74, 255 }, 0.2f));
            UiDrawText(tag, 28, y0, 16, (Color){ 201, 240, 74, 255 });
            UiDrawText(nh, 20 + tw + 10, y0, 18, Fade(WHITE, 0.9f));
        }
    }
    if (t->event >= 0) { const char *h = TR("Esc: season home (news, ranking...)", "Esc：ホームへ（ニュース・ランキングなど）"); UiDrawText(h, W - UiMeasureText(h, 16) - 20, H - 26, 16, Fade(LIGHTGRAY, 0.7f)); }
    UiSdfTextMode(false);
}
static void TourDrawInner(const Tournament *t, int W, int H, float time)
{
    if (t->event >= 0 && t->qualOpp >= 0) { DrawQualifying(t, W, H, time); return; }
    if (t->rr || (t->rrOut && t->nEnt == 8 && t->size == 4 && false)) { DrawRR(t, W, H, time); return; }
    bool ev = t->event >= 0;
    ClearBackground(ev ? T_BG : SlamColor(t->slam));
    if (ev) DrawRectangle(0, 0, W, 6, SurfAccent(t->surface));
    Color accent = ev ? (SeasonEventTier(t->event) == 0 ? T_GOLD : T_LIME) : t->slam == 2 ? (Color){ 200, 170, 230, 255 } : YELLOW;   // ウィンブルドンは紫
    const char *title = TourTitle(t);
    UiDrawText(title, W / 2 - UiMeasureText(title, 44) / 2, 18, 44, accent);
    const char *surfName = t->surface == SURF_CLAY ? TR("CLAY", "クレー") : t->surface == SURF_GRASS ? (gAllWhite ? TR("GRASS (all white)", "芝（服は白だけ）") : TR("GRASS", "芝")) : TR("HARD", "ハード");
    const char *sub = ev ? TextFormat("%s  -  %s  -  %s  -  %s", SeasonEventPlace(t->event), SeasonEventCourt(t->event), t->women ? TR("WOMEN'S SINGLES", "女子シングルス") : TR("MEN'S SINGLES", "男子シングルス"), surfName)
                         : TextFormat("%s  -  %s  -  %s", SLAM_PLACE[t->slam], t->women ? TR("WOMEN'S SINGLES", "女子シングルス") : TR("MEN'S SINGLES", "男子シングルス"), surfName);
    UiDrawText(sub, W / 2 - UiMeasureText(sub, 18) / 2, 66, 18, LIGHTGRAY);
    // シーズン：4 大会の結果
    if (t->season && !ev) {
        int x = W / 2 - 2 * 150;
        for (int k = 0; k < SLAM_COUNT; k++) {
            Color c = t->seasonWon[k] ? (Color){ 235, 190, 60, 255 } : k == t->slam ? RAYWHITE : k < t->slam ? GRAY : (Color){ 120, 130, 140, 255 };
            const char *nm = TextFormat("%s%s", SLAM_NAME[k], t->seasonWon[k] ? " *" : "");
            DrawText(nm, x + k * 150 + 75 - MeasureText(nm, 14) / 2, 92, 14, c);
        }
    }
    bool revealing = TourRevealActive();
    // 列：4 回戦 / 準々決勝 / 準決勝 / 決勝 / 優勝
    int cols = t->rounds + 1;
    int colW = (W - 60) / cols, top = t->size >= 32 ? 118 : 140, h = H - top - (t->size >= 32 ? 76 : 100);
    #define BOX_X(r)     (30 + (r) * colW)
    #define BOX_Y(r, i)  (top + ((float)h / (t->size >> (r))) * ((i) + 0.5f))
    #define BOX_H(r)     ((int)fminf(30.0f, (float)h / (t->size >> (r)) - ((t->size >> (r)) >= 32 ? 2.0f : ((r) > 0 && (t->size >> (r)) >= 16) ? 15.0f : 4.0f)))   // スコアを下に書く列は、その分あける
    #define BOX_FS(bh)   ((bh) >= 24 ? 16 : (bh) >= 16 ? 14 : 12)
    // 名前（シード・予選上がりの印つき）
    #define ENT_NAME(e)  (t->seed[e] ? TextFormat("[%d] %s", t->seed[e], TourEntrantName(t, e)) : ((t->slot[e] == 0 && t->event < 0) || (t->event >= 0 && t->qmark[e])) ? TextFormat("(Q) %s", TourEntrantName(t, e)) : TourEntrantName(t, e))
    // 勝ち上がりの線（勝者が決まって見せ終わった線は明るく）
    for (int r = 0; r < t->rounds; r++) {
        int n = t->size >> r;
        for (int m = 0; m < n / 2; m++) {
            float ya = BOX_Y(r, 2 * m), yb = BOX_Y(r, 2 * m + 1), yn = BOX_Y(r + 1, m);
            int xr = BOX_X(r) + colW - 16, xm = BOX_X(r) + colW - 8, xn = BOX_X(r + 1);
            Color dim = Fade(RAYWHITE, 0.18f);
            DrawLine(xr, (int)ya, xm, (int)ya, dim); DrawLine(xr, (int)yb, xm, (int)yb, dim);
            DrawLine(xm, (int)ya, xm, (int)yb, dim); DrawLine(xm, (int)yn, xn, (int)yn, dim);
            float ph = RevPhase(r, m);
            int w = t->winner[r][m];
            if (w >= 0 && ph >= 0.4f) {   // 勝った方の道を明るく（見せている間は伸びていく）
                float yw = (t->ent[r][2 * m] == w) ? ya : yb;
                float k = ph >= 2.0f ? 1.0f : Ease((ph - 0.4f) / 0.35f);
                Color lit = Fade(accent, ph >= 2.0f ? 0.55f : 0.95f);
                DrawLineEx((Vector2){ (float)xr, yw }, (Vector2){ xr + (xm - xr) * Clamp01(k * 3.0f), yw }, 2.0f, lit);
                if (k > 0.33f) DrawLineEx((Vector2){ (float)xm, yw }, (Vector2){ (float)xm, yw + (yn - yw) * Clamp01((k - 0.33f) * 3.0f) }, 2.0f, lit);
                if (k > 0.66f) DrawLineEx((Vector2){ (float)xm, yn }, (Vector2){ xm + (xn - xm) * Clamp01((k - 0.66f) * 3.0f), yn }, 2.0f, lit);
            }
        }
    }
    for (int r = 0; r <= t->rounds; r++) {
        int n = t->size >> r, x = BOX_X(r);
        const char *rn = r < t->rounds ? TourRoundNameT(t, r) : TR("CHAMPION", "優勝");
        UiDrawText(rn, x + 4, top - 22, 16, (r == t->round && !t->playerOut && !t->champion && !revealing) ? accent : LIGHTGRAY);
        int bh = BOX_H(r);
        int fs = BOX_FS(bh);
        for (int i = 0; i < n; i++) {
            float y = BOX_Y(r, i);
            int e = t->ent[r][i];
            float inPh = r > 0 ? RevPhase(r - 1, i) : 2.0f;   // この枠に入る勝者を見せている途中か
            if (r > 0 && (t->winner[r - 1][i] < 0 || inPh < 0.75f)) e = -1;   // まだ決まっていない（見せていない）
            float myPh = r < t->rounds ? RevPhase(r, i / 2) : 2.0f;     // この枠の人の試合
            bool active = myPh >= 0.0f && myPh < 1.0f;
            Color box = (e >= 0 && t->slot[e] < 0) ? (ev ? T_ME : (Color){ 60, 110, 200, 255 }) : (ev ? T_CARD : (Color){ 30, 35, 45, 255 });
            if (ev) DrawRectangleRounded((Rectangle){ (float)x, y - bh / 2, (float)colW - 16, (float)bh }, 0.3f, 6, box);
            else DrawRectangle(x, (int)y - bh / 2, colW - 16, bh, Fade(box, 0.9f));
            if (active && e >= 0) {   // 試合中：枠が光る
                float pulse = 0.5f + 0.5f * sinf(time * 14.0f);
                DrawRectangleLinesEx((Rectangle){ (float)x - 1, y - bh / 2 - 1, (float)colW - 14, (float)bh + 2 }, 2.0f, Fade(accent, 0.5f + 0.5f * pulse * (1.0f - Clamp01((myPh - 0.4f) * 3.0f))));
            }
            if (e >= 0) {
                bool decided = r < t->rounds && t->winner[r][i / 2] >= 0 && myPh >= 0.4f;
                bool lost = decided && t->winner[r][i / 2] != e;
                Color nc = lost ? GRAY : RAYWHITE;
                if (lost && myPh < 1.0f) nc = MixColor(RAYWHITE, GRAY, Ease((myPh - 0.4f) / 0.2f));
                if (r == t->rounds && inPh < 1.0f) nc = accent;   // 優勝者の登場
                DrawText(ENT_NAME(e), x + 6, (int)y - fs / 2, fs, nc);
                if (lost) DrawLine(x + 6, (int)y, x + 6 + (int)(MeasureText(ENT_NAME(e), fs) * (myPh >= 1.0f ? 1.0f : Ease((myPh - 0.4f) / 0.25f))), (int)y, Fade(GRAY, 0.8f));   // 負けた人に線
            }
            // 前のラウンドの試合のスコア（勝った人の箱の下に）。名前が着いてから出す
            if (r > 0 && t->winner[r - 1][i] >= 0 && inPh >= 0.8f)
                DrawText(t->score[r - 1][i], x + 6, (int)y + bh / 2 + 1, 12, Fade((Color){ 200, 220, 160, 255 }, inPh >= 2.0f ? 1.0f : Ease((inPh - 0.8f) / 0.2f)));
        }
    }
    // 勝った人の名前が次のラウンドの枠へ進む
    if (revealing)
        for (int i = 0; i < gRev.n; i++) {
            int r = gRev.r[i], m = gRev.m[i];
            float ph = RevPhase(r, m);
            if (ph < 0.4f || ph >= 0.75f) continue;
            int w = t->winner[r][m];
            int from = t->ent[r][2 * m] == w ? 2 * m : 2 * m + 1;
            float k = Ease((ph - 0.4f) / 0.35f);
            float x0 = (float)BOX_X(r), y0 = BOX_Y(r, from), x1 = (float)BOX_X(r + 1), y1 = BOX_Y(r + 1, m);
            int fs = BOX_FS(BOX_H(r + 1));
            Vector2 p = { x0 + (x1 - x0) * k + 6, y0 + (y1 - y0) * k - fs / 2 - 10.0f * sinf(PI * k) };
            DrawText(ENT_NAME(w), (int)p.x, (int)p.y, fs, accent);
        }
    #undef BOX_X
    #undef BOX_Y
    #undef BOX_H
    #undef ENT_NAME
    #undef BOX_FS
    if (revealing) {
        const char *sk = TR("Results coming in...   Enter: skip", "ほかの試合の結果   Enter：飛ばす");
        DrawText(sk, W / 2 - MeasureText(sk, 22) / 2, H - 56, 22, LIGHTGRAY);
        return;
    }
    if (t->champion) DrawTrophy(W - 150, H - 250, 0.8f, time);
    const char *msg = TourEndMessage(t);
    DrawText(msg, W / 2 - MeasureText(msg, 24) / 2, H - 56, 24, accent);
}

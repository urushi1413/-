// SWEET SPOT — 記録（sweetspot_records.txt）：通算成績と自己ベスト。次に起動したときに「前の自分」がいるように
//   保存は設定と同じ「key=値」の 1 行ずつ。配列は played_0_1=3 のように添え字を名前に入れる。知らないキーは読み飛ばす（後で足しても壊れない）
//   ブラウザ版は localStorage にも写す（storage.c）
#include "game.h"

Career gCareer;
static const char *CAREER_FILE = "sweetspot_records.txt";

void CareerLoad(void)
{
    memset(&gCareer, 0, sizeof(gCareer));
    StoreRestore(CAREER_FILE);
    FILE *f = fopen(SaveFile(CAREER_FILE), "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char key[64]; float v; int a, b;
        if (!strncmp(line, "hof_", 4)) {   // 殿堂：hof_3=年 順位 優勝 GS 勝 敗 女子 名前
            int i, y, r, t, sl, w, l, wo; char nm[32] = { 0 };
            if (sscanf(line, "hof_%d=%d %d %d %d %d %d %d %31s", &i, &y, &r, &t, &sl, &w, &l, &wo, nm) >= 8 && i >= 0 && i < 24) {
                gCareer.hof[i].year = (short)y; gCareer.hof[i].rank = (short)r; gCareer.hof[i].titles = (short)t; gCareer.hof[i].slams = (short)sl;
                gCareer.hof[i].wins = (short)w; gCareer.hof[i].losses = (short)l; gCareer.hof[i].women = wo != 0;
                snprintf(gCareer.hof[i].name, sizeof(gCareer.hof[i].name), "%s", nm);
                for (char *c = gCareer.hof[i].name; *c; c++) if (*c == '_') *c = ' ';
                if (gCareer.hofN < i + 1) gCareer.hofN = i + 1;
            }
            continue;
        }
        if (!strncmp(line, "great_", 6)) {   // 偉人：great_3=優勝 GS 1位週 最高 年数 自分 女子 id 名前
            int i, t, sl, w1, b, y, me, wo, xw = 0, xl = 0; unsigned id; char nm[40] = { 0 };
            bool ok = sscanf(line, "great_%d=%d %d %d %d %d %d %d %u %d %d %39s", &i, &t, &sl, &w1, &b, &y, &me, &wo, &id, &xw, &xl, nm) == 12;   // エキシビションの成績つき
            if (!ok) { xw = xl = 0; ok = sscanf(line, "great_%d=%d %d %d %d %d %d %d %u %39s", &i, &t, &sl, &w1, &b, &y, &me, &wo, &id, nm) == 10; }
            if (ok && i >= 0 && i < GREAT_MAX) {
                Great *g = &gCareer.greats[i];
                g->exW = (short)xw; g->exL = (short)xl;
                g->titles = (short)t; g->slams = (short)sl; g->w1 = (short)w1; g->best = (short)b; g->years = (short)y; g->you = me != 0; g->women = wo != 0; g->id = id;
                snprintf(g->name, sizeof(g->name), "%s", nm); for (char *c = g->name; *c; c++) if (*c == '_') *c = ' ';
                if (gCareer.nGreats < i + 1) gCareer.nGreats = i + 1;
            }
            continue;
        }
        if (sscanf(line, "%63[^=]=%f", key, &v) != 2) continue;
        int iv = (int)v;
        if (sscanf(key, "played_%d_%d", &a, &b) == 2) { if (a >= 0 && a < 3 && b >= 0 && b < 2) gCareer.played[a][b] = iv; }
        else if (sscanf(key, "won_%d_%d", &a, &b) == 2) { if (a >= 0 && a < 3 && b >= 0 && b < 2) gCareer.won[a][b] = iv; }
        else if (sscanf(key, "vs_played_%d", &a) == 1) { if (a >= 0 && a < PERSONA_COUNT) gCareer.vsPlayed[a] = iv; }
        else if (sscanf(key, "vs_won_%d", &a) == 1) { if (a >= 0 && a < PERSONA_COUNT) gCareer.vsWon[a] = iv; }
        else if (sscanf(key, "titles_%d", &a) == 1) { if (a >= 0 && a < SLAM_COUNT) gCareer.titles[a] = iv; }
        else if (!strcmp(key, "loss_streak"))   gCareer.lossStreak = iv;
        else if (!strcmp(key, "best_serve"))    gCareer.bestServeKmh = v;
        else if (!strcmp(key, "best_shot"))     gCareer.bestShotKmh = v;
        else if (!strcmp(key, "longest_rally")) gCareer.longestRally = iv;
        else if (!strcmp(key, "rally_best"))    gCareer.rallyBest = iv;
        else if (!strcmp(key, "target_best"))   gCareer.targetBest = iv;
        else if (!strcmp(key, "aces"))          gCareer.aces = iv;
        else if (!strcmp(key, "winners"))       gCareer.winners = iv;
        else if (!strcmp(key, "hint_lower"))    gCareer.hintLower = iv != 0;
        else if (!strcmp(key, "ach"))           gCareer.ach = (unsigned)strtoul(strchr(line, '=') + 1, NULL, 10);
        else if (!strcmp(key, "best_rank"))     gCareer.bestRank = iv;
    }
    fclose(f);
}

void CareerSave(void)
{
    FILE *f = fopen(SaveFile(CAREER_FILE), "w");
    if (!f) return;
    for (int a = 0; a < 3; a++) for (int b = 0; b < 2; b++) fprintf(f, "played_%d_%d=%d\nwon_%d_%d=%d\n", a, b, gCareer.played[a][b], a, b, gCareer.won[a][b]);
    for (int p = 0; p < PERSONA_COUNT; p++) if (gCareer.vsPlayed[p]) fprintf(f, "vs_played_%d=%d\nvs_won_%d=%d\n", p, gCareer.vsPlayed[p], p, gCareer.vsWon[p]);
    for (int k = 0; k < SLAM_COUNT; k++) fprintf(f, "titles_%d=%d\n", k, gCareer.titles[k]);
    fprintf(f, "loss_streak=%d\nbest_serve=%.1f\nbest_shot=%.1f\nlongest_rally=%d\nrally_best=%d\ntarget_best=%d\naces=%d\nwinners=%d\nhint_lower=%d\n",
            gCareer.lossStreak, gCareer.bestServeKmh, gCareer.bestShotKmh, gCareer.longestRally, gCareer.rallyBest, gCareer.targetBest,
            gCareer.aces, gCareer.winners, gCareer.hintLower ? 1 : 0);
    fprintf(f, "ach=%u\nbest_rank=%d\n", gCareer.ach, gCareer.bestRank);
    for (int i = 0; i < gCareer.hofN && i < 24; i++) {
        char nm[16]; snprintf(nm, sizeof(nm), "%s", gCareer.hof[i].name[0] ? gCareer.hof[i].name : "-");
        for (char *c = nm; *c; c++) if (*c == ' ') *c = '_';
        fprintf(f, "hof_%d=%d %d %d %d %d %d %d %s\n", i, gCareer.hof[i].year, gCareer.hof[i].rank, gCareer.hof[i].titles, gCareer.hof[i].slams,
                gCareer.hof[i].wins, gCareer.hof[i].losses, gCareer.hof[i].women ? 1 : 0, nm);
    }
    for (int i = 0; i < gCareer.nGreats && i < GREAT_MAX; i++) {
        const Great *g = &gCareer.greats[i];
        char nm[32]; snprintf(nm, sizeof(nm), "%s", g->name[0] ? g->name : "-");
        for (char *c = nm; *c; c++) if (*c == ' ') *c = '_';
        fprintf(f, "great_%d=%d %d %d %d %d %d %d %u %d %d %s\n", i, g->titles, g->slams, g->w1, g->best, g->years, g->you ? 1 : 0, g->women ? 1 : 0, g->id, g->exW, g->exL, nm);
    }
    fclose(f);
    StorePersist(CAREER_FILE);
}

// 新記録なら書き換えて true（演出は呼んだ側）
bool CareerBestF(float *slot, float v) { if (v > *slot) { *slot = v; return true; } return false; }
bool CareerBestI(int *slot, int v)     { if (v > *slot) { *slot = v; return true; } return false; }

int CareerPlayed(void) { int n = 0; for (int a = 0; a < 3; a++) for (int b = 0; b < 2; b++) n += gCareer.played[a][b]; return n; }
int CareerWon(void)    { int n = 0; for (int a = 0; a < 3; a++) for (int b = 0; b < 2; b++) n += gCareer.won[a][b]; return n; }
int CareerTitles(void) { int n = 0; for (int k = 0; k < SLAM_COUNT; k++) n += gCareer.titles[k]; return n; }

// ---- シーズンの実績（セーブをまたいで残る） ----
static const char *ACH[ACH_COUNT][4] = {
    { "First title",        "初優勝",           "Win any event in a season",                    "シーズンでどれかの大会に優勝" },
    { "Grand Slam champion","グランドスラム王者", "Win a Grand Slam",                             "グランドスラムで優勝" },
    { "Masters champion",   "マスターズ王者",    "Win a Masters 1000",                           "マスターズ 1000 で優勝" },
    { "Master of the Finals","ファイナル王者",   "Win the season Finals",                        "年末のファイナルで優勝" },
    { "From nowhere",       "予選からの頂点",    "Win an event after coming through qualifying",  "予選から勝ち上がって優勝" },
    { "Top 10",             "トップ10",         "Reach the top 10",                             "世界ランキング 10 位以内に入る" },
    { "World No.1",         "世界1位",          "Reach world No.1",                             "世界ランキング 1 位になる" },
    { "Calendar Slam",      "年間グランドスラム", "Win all four Grand Slams in one season",       "1 年で 4 つのグランドスラムをすべて取る" },
    { "King of clay",       "クレーの王",        "Win 3 clay events in one season",              "1 年でクレーの大会を 3 つ取る" },
    { "All-court player",   "オールコーター",    "Win on hard, clay and grass",                  "ハード・クレー・芝のすべてで優勝" },
    { "Dominant year",      "圧倒の 1 年",       "Win 5 events in one season",                   "1 年で 5 大会優勝" },
    { "Unbeatable",         "無敵",             "Win 20 matches in a row",                      "20 連勝" },
    { "Year-end No.1",      "年間 1 位",         "Finish a season as world No.1",                "世界 1 位で年を終える" },
    { "Giant killer",       "大金星",           "Beat a top-5 player while ranked 50th or lower","50 位以下でトップ 5 の選手に勝つ" },
    { "Millionaire",        "ミリオネア",        "Earn $1,000,000 in career prize money",        "通算の賞金 100 万ドル" },
    { "Veteran",            "ベテラン",          "Complete 5 seasons with one player",           "1 人の選手で 5 シーズンを終える" },
    { "Brand ambassador",   "広告塔",           "Meet a sponsor's goal",                         "スポンサーの目標を達成" },
    { "Fan favourite",      "ファンの人気者",    "Reach the top reputation",                      "評判が「ファンの人気者」になる" },
};
const char *AchName(int i) { i = ((i % ACH_COUNT) + ACH_COUNT) % ACH_COUNT; return gLang == LANG_JA ? ACH[i][1] : ACH[i][0]; }
const char *AchDesc(int i) { i = ((i % ACH_COUNT) + ACH_COUNT) % ACH_COUNT; return gLang == LANG_JA ? ACH[i][3] : ACH[i][2]; }
bool CareerUnlock(int i)
{
    if (i < 0 || i >= ACH_COUNT || (gCareer.ach & (1u << i))) return false;
    gCareer.ach |= 1u << i;
    CareerSave();
    return true;
}
// 殿堂：終えたシーズンを前に足す（24 件まで）
void CareerAddHof(int year, int rank, int titles, int slams, int wins, int losses, bool women, const char *name)
{
    int n = gCareer.hofN < 24 ? gCareer.hofN : 23;
    memmove(&gCareer.hof[1], &gCareer.hof[0], sizeof(gCareer.hof[0]) * (size_t)n);
    gCareer.hof[0].year = (short)year; gCareer.hof[0].rank = (short)rank; gCareer.hof[0].titles = (short)titles; gCareer.hof[0].slams = (short)slams;
    gCareer.hof[0].wins = (short)wins; gCareer.hof[0].losses = (short)losses; gCareer.hof[0].women = women;
    snprintf(gCareer.hof[0].name, sizeof(gCareer.hof[0].name), "%s", name && name[0] ? name : "PLAYER");
    gCareer.hofN = n + 1;
    CareerSave();
}

// 偉人を足す・書き換える（同じキャリアの同じ名前なら上書き）。多すぎたら記録の小さい方から消す
static int GreatScore(const Great *g) { return g->slams * 6 + g->titles * 2 + g->w1 / 4 + (g->you ? 1 : 0); }
void CareerUpsertGreat(const Great *g)
{
    int at = -1;
    for (int i = 0; i < gCareer.nGreats; i++) if (gCareer.greats[i].id == g->id && !strcmp(gCareer.greats[i].name, g->name)) at = i;
    if (at < 0) {
        if (gCareer.nGreats < GREAT_MAX) at = gCareer.nGreats++;
        else {   // いちばん記録の小さい偉人と入れ替える（自分のキャリアは残す）
            int lo = -1; for (int i = 0; i < gCareer.nGreats; i++) if (!gCareer.greats[i].you && (lo < 0 || GreatScore(&gCareer.greats[i]) < GreatScore(&gCareer.greats[lo]))) lo = i;
            if (lo < 0 || GreatScore(&gCareer.greats[lo]) >= GreatScore(g)) return;
            at = lo;
        }
    }
    short xw = gCareer.greats[at].exW, xl = gCareer.greats[at].exL;
    bool keepEx = at < gCareer.nGreats && gCareer.greats[at].id == g->id && !strcmp(gCareer.greats[at].name, g->name);
    gCareer.greats[at] = *g;
    if (keepEx) { gCareer.greats[at].exW = xw; gCareer.greats[at].exL = xl; }   // 書き換えても、エキシビションの成績は残す
    CareerSave();
}

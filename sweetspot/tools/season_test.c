// シーズンのキャリアを画面なしで何年も回して確かめる（お金・チーム・スポンサー・記者会見・年の変わり目・セーブ）。画面も撮る
//   make season-test   （sweetspot/ で。画面のない環境では xvfb-run make season-test）
#define main sweetspot_main
#include "../main.c"
#undef main
#include <assert.h>
int SeasonDebugNews(FILE *f);
void SeasonNewsSelect(int i);
void SeasonSelectExhibition(int gi);
void SeasonDebugSeedStats(FILE *f, int reps);

static void FakeScore(Score *s, bool won, int setsToWin)
{
    memset(s, 0, sizeof(*s));
    s->setsToWin = setsToWin;
    float p = won ? 0.58f : 0.42f;
    for (int i = 0; i < 4000 && !s->over; i++) AwardPoint(s, RandRange(0.0f, 1.0f) < p ? 0 : 1);
    if ((s->sets[0] > s->sets[1]) != won) { memset(s, 0, sizeof(*s)); s->setsToWin = setsToWin; for (int i = 0; i < 4000 && !s->over; i++) AwardPoint(s, won ? 0 : 1); }
}
static void Shot(const char *name, int tab, int sub)
{
    SeasonSetTab(tab); if (sub >= 0) SeasonSetSub(tab, sub);
    for (int k = 0; k < 14; k++) SeasonScreen(GetScreenWidth(), GetScreenHeight(), (float)GetTime());
    TakeScreenshot(name);
}
static int PlayEvent(float skill, int *pressCount)
{
    static Tournament t;
    if (!SeasonEnter(&t)) return 0;
    int ev = t.event, matches = 0;
    for (int guard = 0; guard < 12; guard++) {
        int opp = TourOpponentPool(&t);
        if (opp < 0 || t.playerOut || t.champion) break;
        int myR = SeasonRank(SeasonYou()), oR = SeasonRank(opp);
        float p = Clamp(skill + 0.004f * (oR - myR), 0.15f, 0.9f);
        bool won = RandRange(0.0f, 1.0f) < p;
        Score sc; FakeScore(&sc, won, t.setsToWin > 0 ? t.setsToWin : 1);
        char txt[40]; TourScoreText(&sc, 0, txt, sizeof(txt));
        int round = t.qualOpp >= 0 ? -1 - t.qualIdx : t.rr ? 50 : t.round;
        int why = SeasonRivalWhy(opp);
        SeasonSetMatchFlow(GetRandomValue(0, 5), GetRandomValue(0, 5), GetRandomValue(0, 5) == 0, GetRandomValue(0, 5) == 0);   // 試合の流れ（記事の種類を試す）
        SeasonRecordH2H(opp, won, ev, round, txt);
        if (why) SeasonRecordRival(opp, won, why);
        bool press = SeasonPressDue(&t, won, false);
        TourRecordPlayerMatch(&t, won, &sc);
        SeasonAfterMatch(won, 120, ev);
        if (press) { SeasonPressBegin(opp, won, won ? TourOpponentPool(&t) : -1, ev, round); SeasonPressAnswer(GetRandomValue(0, 2)); (*pressCount)++; }
        matches++;
    }
    SeasonFinishEvent(&t);
    return matches;
}
int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1600, 900, "season test");
    SetRandomSeed(12345);
    gLang = getenv("SEASON_TEST_EN") ? LANG_EN : LANG_JA;   // SEASON_TEST_EN=1 で英語の画面
    CareerLoad();
    UiFontsReady();
    SeasonSetSlot(3);
    gYouPersona = 0;
    SeasonNew(false, 1, 1, 0);
    if (getenv("SEASON_LOAD_SLOT")) {   // 前の版のセーブを読めるか（新しい項目がないセーブ）
        SeasonSetSlot(atoi(getenv("SEASON_LOAD_SLOT")));
        bool ok = SeasonLoad();
        printf("load %s: week %d rank %d money %d sponsor %d offers %d %d %d goal %s, ages %d %d, press[0][0] %d, prac[0] %d\n", ok ? "ok" : "FAILED", gSeason.week, SeasonRank(SeasonYou()), gSeason.money, gSeason.sponsor,
               gSeason.offer[0], gSeason.offer[1], gSeason.offer[2], SeasonGoalText(gSeason.goalKind, gSeason.goalTarget), gSeason.pl[1].age, gSeason.pl[50].age, gSeason.press[0][0], gSeason.prac[0]);
        int pr = 0; while (!gSeason.finished && pr < 30) { SeasonSkip(); pr++; }
        SeasonNextYear();
        printf("after finishing the year: year %d, money %d, nYears %d\n", gSeason.year, gSeason.money, gSeason.nYears);
        CloseWindow(); return 0;
    }
    if (getenv("SEASON_QUICK")) {   // 見どころだけプレイ：どの長さでも試合が終わるか、1 試合で自分が打つポイントの数
        const char *nm[4] = { "tiebreak", "1 set", "best of 3", "best of 5" }; int lens[4] = { 0, 1, 2, 3 };
        for (int L = 0; L < 4; L++) {
            long keyPts = 0, simPts = 0, wins = 0, maxKey = 0, minKey = 1 << 30; int bad = 0;
            for (int m = 0; m < 3000; m++) {
                Score sc = { 0 }; sc.setsToWin = LenSets(lens[L]); sc.setGames = LenGames(lens[L]);
                if (lens[L] == 0) { sc.tbOnly = true; sc.tiebreak = true; }
                int tr = 0, ld = 0, keys = 0, guard = 0;
                while (!sc.over && guard++ < 2000) {
                    simPts += QuickSimToKeyPoint(&sc, 0.02f, &tr, &ld);
                    if (sc.over) { bad++; break; }   // 自動で試合が終わってはいけない（最後は必ず自分が打つ）
                    if (!KeyPoint(&sc)) { bad++; break; }
                    keys++; AwardPoint(&sc, RandRange(0.0f, 1.0f) < 0.5f ? 0 : 1);   // 見どころは自分が打つ（ここでは五分）
                }
                if (!sc.over) bad++;
                keyPts += keys; if (keys > maxKey) maxKey = keys; if (keys < minKey) minKey = keys;
                if (sc.sets[0] > sc.sets[1]) wins++;
            }
            printf("%-10s  key points per match %.1f (min %ld, max %ld), auto %.1f, you won %.0f%%, problems %d\n", nm[L], keyPts / 3000.0, minKey, maxKey, simPts / 3000.0, wins / 30.0, bad);
        }
        CloseWindow(); return 0;
    }
    if (getenv("SEASON_FLOW")) {   // 試合の流れで記事の見出しが変わるか（決まった流れとスコア）
        struct { bool won; const char *sc; int trail, lead, myMP, oppMP; const char *what; int bp[4]; } C[] = {
            { true,  "7-6", 1, 1, 1, 4, "won, saved 4 match points",  { 2, 1, 2, 0 } },
            { false, "6-7", 1, 1, 5, 0, "lost, missed 5 match points", { 2, 1, 2, 1 } },
            { false, "4-6", 1, 1, 0, 1, "lost, 1 of 8 break points", { 8, 1, 3, 1 } },
            { true,  "6-4", 1, 1, 1, 0, "won, saved 6 of 7 BPs",      { 2, 1, 7, 1 } },
            { true,  "6-0", 0, 6, 1, 0, "won 6-0 (bagel)",            { 3, 2, 0, 0 } },
            { false, "0-6", 6, 0, 0, 1, "lost 0-6 (bageled)",         { 1, 0, 4, 2 } },
            { false, "4-6", 1, 1, 0, 1, "lost, 2 of 5 BPs (normal)",  { 5, 2, 2, 1 } },
            { true,  "7-6", 0, 1, 1, 1, "won, saved match point" },
            { false, "6-7", 1, 0, 2, 0, "lost, missed match point" },
            { false, "4-6", 0, 3, 0, 0, "lost after leading 3 games" },
            { false, "1-6", 4, 0, 0, 0, "lost 1-6" },
            { true,  "6-4", 3, 0, 1, 0, "won after trailing 3 games" },
            { true,  "6-1", 0, 5, 1, 0, "won 6-1" },
            { true,  "6-4", 1, 2, 1, 0, "plain win" },
            { false, "4-6", 2, 1, 0, 1, "plain loss" },
        };
        int ev = gSeason.week;
        for (int i = 0; i < (int)(sizeof(C) / sizeof(C[0])); i++) {
            int opp = 40 + i;
            SeasonSetMatchFlow(C[i].trail, C[i].lead, C[i].myMP, C[i].oppMP);
            SeasonSetMatchBP(C[i].bp[0], C[i].bp[1], C[i].bp[2], C[i].bp[3]);
            SeasonRecordH2H(opp, C[i].won, ev, 0, C[i].sc);
            printf("%-28s %-5s -> %s\n", C[i].what, C[i].sc, SeasonLatestMatchHeadline());
            if (i < 2) { FILE *f = fopen("/dev/stdout", "w"); SeasonDebugNews(f); fclose(f); }
            gSeason.nM[ev] = 0;
        }
        CloseWindow(); return 0;
    }
    if (getenv("SEASON_SEEDS")) {   // シードの勝ち上がりだけ見る：1 年目と、何年か回した後
        printf("year 1:\n"); SeasonDebugSeedStats(stdout, 30);
        for (int y = 0; y < 5; y++) { while (!gSeason.finished) SeasonSkip(); SeasonNextYear(); }
        printf("after 5 years:\n"); SeasonDebugSeedStats(stdout, 30);
        CloseWindow(); return 0;
    }
    printf("start: rank %d, money %d, offers %d %d %d, goal %s\n", SeasonRank(SeasonYou()), gSeason.money, gSeason.offer[0], gSeason.offer[1], gSeason.offer[2], SeasonGoalText(gSeason.goalKind, gSeason.goalTarget));
    int press = 0, years = getenv("SEASON_TEST_YEARS") ? atoi(getenv("SEASON_TEST_YEARS")) : 10;
    float skill = 0.52f;
    for (int y = 0; y < years; y++) {
        while (!gSeason.finished) {
            int ev = gSeason.week;
            if (gSeason.sponsor < 0 && gSeason.offer[0] >= 0 && ev >= 1) SeasonAcceptOffer(0);
            if (ev == 2 && y == 0) { SeasonSetCoach(1); SeasonSetPhysio(true); SeasonSetPractice(PR_SURFACE); gSeason.analyst = true; gSeason.plan = 1; }
            if (y == 0 && ev == 8) {   // 組み合わせ表（分析担当の報告・作戦）
                static Tournament bt;
                if (SeasonEntryStatus(ev) <= 1 && SeasonEnter(&bt)) {
                    for (int k = 0; k < 3 && bt.qualOpp >= 0; k++) { Score q; FakeScore(&q, true, 1); TourRecordPlayerMatch(&bt, true, &q); }
                    for (int k = 0; k < 20; k++) { BeginDrawing(); TourDraw(&bt, GetScreenWidth(), GetScreenHeight(), (float)GetTime()); EndDrawing(); }
                    TakeScreenshot("shot_bracket.png");
                    SeasonFinishEvent(&bt); continue;
                }
            }
            if (ev == 3 && y == 0) Shot("shot_home.png", 0, -1);
            int st = SeasonEntryStatus(ev);
            if (st <= 1 && (ev % 4 != 3 || SeasonEventTier(ev) == 0)) PlayEvent(skill, &press);
            else SeasonSkip();
            if (y == 0 && ev == 6) Shot("shot_team.png", 4, -1);
            if (y == 0 && ev == 12) {   // 選手のページ：いちばん多く当たった相手
                int b = 1; for (int i = 1; i < gSeason.n; i++) if (gSeason.h2h[i].w + gSeason.h2h[i].l > gSeason.h2h[b].w + gSeason.h2h[b].l) b = i;
                SeasonSetTab(2); SeasonOpenProfile(b); Shot("shot_profile.png", 2, -1);
            }
            if (y == 1 && ev == 0) { FILE *f = fopen("news_y2.txt", "w"); SeasonDebugNews(f); fclose(f); }
            if (y == 0 && ev == 10) {   // 画像に保存：新聞の一面（ニュースのタブで選んでいる記事）
                SeasonSetTab(1); SeasonSetSub(1, 1); SeasonNewsSelect(0);
                for (int k = 0; k < 6; k++) SeasonScreen(GetScreenWidth(), GetScreenHeight(), (float)GetTime());
                SeasonRequestCard(0); for (int k = 0; k < 3; k++) SeasonScreen(GetScreenWidth(), GetScreenHeight(), (float)GetTime());
                printf("card: %s\n", SeasonAchToast());
                SeasonSetTab(0);
            }
            if (y == 0 && ev == 11) {   // 名場面：作り物の 2 本を入れて、保存して読み直す
                static RFrame fr[120]; for (int k = 0; k < 120; k++) { fr[k].dt = 1.0f / 60.0f; fr[k].ball = (Vector3){ 0, 1, (float)k * 0.1f }; fr[k].ballOn = true; }
                ReelOffer(fr, 120, "test clip A", 5.0f, 3); ReelOffer(fr, 60, "test clip B", 9.0f, 5); SeasonReelSave();
                ReelReset(); SeasonLoad();
                int n = 0, rev = -1; const char *cap = ""; ReelClip(1, &n, &cap, &rev);
                printf("reel after reload: %d clips, second = '%s' (%d frames, event %d)\n", ReelCount(), cap, n, rev);
            }
        }
        int me = SeasonYou();
        if (gSeason.rival >= 0) printf("  rival %s: rank %d, age %d, str %.1f/%.1f/%.1f, titles %d, h2h %d-%d\n", SeasonPlayerName(gSeason.rival), SeasonRank(gSeason.rival), gSeason.pl[gSeason.rival].age,
                                        gSeason.pl[gSeason.rival].str[0], gSeason.pl[gSeason.rival].str[1], gSeason.pl[gSeason.rival].str[2], gSeason.pl[gSeason.rival].cT, gSeason.h2h[gSeason.rival].w, gSeason.h2h[gSeason.rival].l);
        else printf("  (no rival)\n");
        printf("year %d: you age %d, rank %d, titles %d (slams %d), %d-%d, money %d, coach %d physio %d, sponsor %d, rep %d, press %d, acclim %.2f %.2f %.2f\n",
               2027 + gSeason.year, gSeason.youAge, SeasonRank(me), gSeason.titles, gSeason.slams, gSeason.wins, gSeason.losses, gSeason.money, gSeason.coach, gSeason.physio, gSeason.sponsor, gSeason.rep, press,
               gSeason.acclim[0], gSeason.acclim[1], gSeason.acclim[2]);
        if (y == 0) { FILE *f = fopen("news_y1.txt", "w"); SeasonDebugNews(f); fclose(f); Shot("shot_awards.png", 5, -1);
                      if (DEMO_ONLY) { SeasonNextYear(); printf("demo: after NextYear year %d finished %d (must stay 0 / 1)\n", gSeason.year, gSeason.finished); }
                      SeasonRequestCard(1); for (int k = 0; k < 3; k++) SeasonScreen(GetScreenWidth(), GetScreenHeight(), (float)GetTime()); printf("card: %s\n", SeasonAchToast()); }
        // セーブして読み直しても同じか
        int rk = SeasonRank(me), money = gSeason.money, wk = gSeason.week, ny = gSeason.nYears;
        SeasonSave(); assert(SeasonLoad());
        assert(SeasonRank(SeasonYou()) == rk && gSeason.money == money && gSeason.week == wk && gSeason.nYears == ny);
        SeasonNextYear();
        printf("  -> new year %d: retired %d (%s...), rookies %d (%s, %d), rankStart %d, offers %d %d %d, goal %s\n", 2027 + gSeason.year, gSeason.nLeft, gSeason.nLeft ? gSeason.leftName[0] : "-",
               gSeason.nRookie, gSeason.nRookie ? SeasonPlayerName(gSeason.rookie[0]) : "-", gSeason.nRookie ? gSeason.pl[gSeason.rookie[0]].age : 0, gSeason.rankStart,
               gSeason.offer[0], gSeason.offer[1], gSeason.offer[2], SeasonGoalText(gSeason.goalKind, gSeason.goalTarget));
        {   // 年齢の分布と強さの上位
            int young = 0, old = 0; float top = 0; for (int i = 0; i < gSeason.n; i++) { if (gSeason.pl[i].persona < 0) continue; if (gSeason.pl[i].age <= 22) young++; if (gSeason.pl[i].age >= 32) old++; for (int s = 0; s < 3; s++) top = fmaxf(top, gSeason.pl[i].str[s]); }
            printf("     ages: <=22 %d, >=32 %d, top strength %.1f\n", young, old, top);
        }
        skill += 0.04f;
        SeasonSave(); assert(SeasonLoad());
    }
    Shot("shot_hall.png", 3, 3);
    SeasonOpenProfile(-1); Shot("shot_records.png", 3, 4);
    {   // AI 選手の物語：異名・決勝の再戦
        int nick = 0, styles[PS_COUNT] = { 0 }, best = -1;
        for (int i = 0; i < gSeason.n; i++) { styles[gSeason.pl[i].style % PS_COUNT]++; if (gSeason.pl[i].nick) { nick++; if (best < 0 || gSeason.pl[i].cT > gSeason.pl[best].cT) best = i; } }
        printf("styles: none %d big %d base %d counter %d all %d net %d; nicknames %d; final pairs %d\n", styles[0], styles[1], styles[2], styles[3], styles[4], styles[5], nick, gSeason.nfp);
        for (int i = 0; i < gSeason.nfp && i < 4; i++) printf("  final pair: %s vs %s, %d finals, %d-%d\n", SeasonPlayerName(gSeason.fpair[i].a), SeasonPlayerName(gSeason.fpair[i].b), gSeason.fpair[i].meet, gSeason.fpair[i].aw, gSeason.fpair[i].meet - gSeason.fpair[i].aw);
        if (best >= 0) { printf("  nickname: %s = %s (%s)\n", SeasonPlayerName(best), SeasonNickname(best), SeasonStyleName(gSeason.pl[best].style)); SeasonOpenProfile(best); Shot("shot_nick.png", 2, -1); SeasonOpenProfile(-1); }
    }
    if (gCareer.nGreats > 0) {   // 偉人とのエキシビション
        int gi = 0; for (int i = 0; i < gCareer.nGreats; i++) if (!gCareer.greats[i].you) gi = i;
        SeasonSelectExhibition(gi); Shot("shot_exhib.png", 3, 4); SeasonSelectExhibition(-1);
        gExhibGreat = gi; int ps, ls, stw, sf; float bst; char nm[48];
        bool ok = SeasonExhibitionSetup(&ps, &ls, nm, sizeof(nm), &bst, &stw, &sf);
        printf("exhibition vs %s: ok %d persona %d boost %.2f sets %d surface %d\n", nm, ok, ps, bst, stw, sf);
        SeasonExhibitionResult(true, "6-4"); printf("  %s\n", SeasonAchToast());
    }
    {   // 偉人
        printf("greats: %d\n", gCareer.nGreats);
        for (int i = 0; i < gCareer.nGreats && i < 8; i++) printf("  %s%s titles %d slams %d w1 %d\n", gCareer.greats[i].name, gCareer.greats[i].you ? " (you)" : "", gCareer.greats[i].titles, gCareer.greats[i].slams, gCareer.greats[i].w1);
    }
    { gSeason.finished = true; gSeason.awardsSeen = true; Shot("shot_retire.png", 6, -1); gSeason.finished = false; }
    {   // 記者会見の画面
        SeasonPressBegin(5, true, 8, 3, 2);
        for (int k = 0; k < 14; k++) SeasonPressScreen(GetScreenWidth(), GetScreenHeight(), (float)GetTime());
        TakeScreenshot("shot_press.png");
    }
    {   // 試合の前・マッチポイントの文
        static Tournament t; SeasonEnter(&t);
        printf("stake: %s\nmatch point: %s\n", SeasonStakeText(&t, false), SeasonStakeText(&t, true));
        Score sc; FakeScore(&sc, true, 1);
        for (int k = 0; k < 3 && t.qualOpp >= 0; k++) TourRecordPlayerMatch(&t, true, &sc);   // 予選を勝ち抜いて本戦へ
        for (int r = 0; r < 4 && TourOpponentPool(&t) >= 0; r++) { printf("main draw round %d: %s\n", t.round, SeasonStakeText(&t, false)); TourRecordPlayerMatch(&t, true, &sc); }
        printf("before final: %s / %s\n", SeasonStakeText(&t, false), SeasonStakeText(&t, true));
    }
    printf("achievements: %u, hall %d, best rank %d\n", gCareer.ach, gCareer.hofN, gCareer.bestRank);
    CloseWindow();
    return 0;
}

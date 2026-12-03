// SWEET SPOT — 試合のスコア（ポイント・ゲーム・タイブレーク）
#include "game.h"

// ================= 試合のスコア =================

const char *PointName(int p) { static const char *n[] = { "0", "15", "30", "40" }; return p < 4 ? n[p] : "?"; }

// このポイントのサーバー（タイブレークは 1, 2, 2, 2... で交代）
int CurrentServer(const Score *s)
{
    if (!s->tiebreak) return s->server;
    int n = s->points[0] + s->points[1];
    if (n == 0) return s->server;
    return (((n - 1) / 2) % 2 == 0) ? 1 - s->server : s->server;
}

// デュースサイドか（ゲーム内のポイント数が偶数ならデュース）
bool DeuceCourt(const Score *s) { return (s->points[0] + s->points[1]) % 2 == 0; }

// 試合の長さ（メニューの値）→ 何セット取れば勝ちか・1 セットのゲーム数。0〜3 の意味は前のまま（保存した設定がそのまま使える）
int LenSets(int len)  { return len == 2 ? 2 : len == 3 ? 3 : 1; }
int LenGames(int len) { return len == 4 ? 4 : 6; }

void AwardPoint(Score *s, int w)
{
    int l = 1 - w;
    int G = s->setGames > 0 ? s->setGames : 6;   // 1 セットのゲーム数（ショートセットは 4）
    s->points[w]++;
    bool gameWon;
    if (s->tiebreak) gameWon = s->points[w] >= 7 && s->points[w] - s->points[l] >= 2;
    else             gameWon = s->points[w] >= 4 && s->points[w] - s->points[l] >= 2;
    if (!gameWon) {
        // デュース後は 3-3 に戻して表示を簡単にする（アドバンテージは 4-3）
        if (!s->tiebreak && s->points[0] >= 4 && s->points[1] >= 4) { s->points[0]--; s->points[1]--; }
        return;
    }
    int tp0 = s->points[0], tp1 = s->points[1];   // タイブレークの点（タイブレークだけの試合の結果に使う）
    s->games[w]++;
    int firstServer = s->server;
    if (s->nGames < 16) { s->gameWinner[s->nGames] = w; s->gameServer[s->nGames] = firstServer; s->nGames++; }
    s->points[0] = s->points[1] = 0;
    bool setWon = (s->games[w] >= G && s->games[w] - s->games[l] >= 2) || (s->tiebreak);
    s->tiebreak = false;
    s->server = 1 - firstServer;
    if (setWon) {
        if (s->nSetsDone < 5) {
            s->setScore[s->nSetsDone][0] = s->tbOnly ? tp0 : s->games[0];
            s->setScore[s->nSetsDone][1] = s->tbOnly ? tp1 : s->games[1];
            s->nSetsDone++;
        }
        s->sets[w]++;
        s->games[0] = s->games[1] = 0;
        s->nGames = 0;    // ゲームの流れはセットごと
        s->over = s->sets[w] >= (s->setsToWin > 0 ? s->setsToWin : 1);
    } else if (s->games[0] == G && s->games[1] == G) {
        s->tiebreak = true;
    }
}

// スコア表に出す、プレイヤー k のポイント（0/15/30/40/AD。タイブレークは数）
const char *PointLabel(const Score *s, int k)
{
    int a = s->points[k], b = s->points[1 - k];
    if (s->tiebreak) return TextFormat("%d", a);
    if (a >= 3 && b >= 3) return a > b ? "AD" : "40";
    return PointName(a);
}

// スコアはサーバーの点を先に言う（サーバーが 15、レシーバーが 0 なら "15 - 0"）
const char *ScoreText(const Score *s)
{
    int sv = CurrentServer(s), rv = 1 - sv;
    if (s->tiebreak) return TextFormat(TL("Tiebreak %d - %d", "タイブレーク %d - %d"), s->points[sv], s->points[rv]);
    int a = s->points[0], b = s->points[1];
    if (a >= 3 && b >= 3) {
        if (a == b) return TL("Deuce", "デュース");
        return TextFormat("Advantage %s", a > b ? YouName() : gOppName);
    }
    return TextFormat("%s - %s", PointName(s->points[sv]), PointName(s->points[rv]));
}

// 見どころ（見どころだけプレイで自分が打つポイント）：マッチ・セット・ブレークポイント、タイブレークの終盤（どちらかが 4 点以上）
bool KeyPoint(const Score *s)
{
    int sv = CurrentServer(s), rv = 1 - sv;
    Score t1 = *s, t2 = *s; AwardPoint(&t1, rv); AwardPoint(&t2, sv);
    if (t1.over || t2.over) return true;
    if (t1.sets[0] + t1.sets[1] != s->sets[0] + s->sets[1] || t2.sets[0] + t2.sets[1] != s->sets[0] + s->sets[1]) return true;
    if (!s->tiebreak && (t1.games[rv] != s->games[rv] || t1.sets[rv] != s->sets[rv])) return true;
    return s->tiebreak && (s->points[0] >= 4 || s->points[1] >= 4);
}
// 見どころまで自動で進める。サーブの側が 62% で取り、edge は自分（0）の上乗せ。離された・離した最大の差も更新する
int QuickSimToKeyPoint(Score *s, float edge, int *trail, int *lead)
{
    int n = 0;
    for (; n < 600 && !s->over && !KeyPoint(s); n++) {
        int sv = CurrentServer(s);
        float pw = Clamp((sv == 0 ? 0.62f : 0.38f) + edge, 0.15f, 0.85f);
        AwardPoint(s, RandRange(0.0f, 1.0f) < pw ? 0 : 1);
        int d = s->tbOnly ? (s->sets[1] - s->sets[0]) * 7 + s->points[1] - s->points[0] : (s->sets[1] - s->sets[0]) * 6 + s->games[1] - s->games[0];
        if (trail && d > *trail) *trail = d;
        if (lead && -d > *lead) *lead = -d;
    }
    return n;
}

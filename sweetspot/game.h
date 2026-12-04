// SWEET SPOT — 共通の定数・型・関数の宣言
// 単位はすべてメートル・秒・ラジアン。座標系: x=横, y=上, z=縦（自分側が +z、相手側が -z）
#ifndef SWEETSPOT_GAME_H
#define SWEETSPOT_GAME_H

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

// ゲームパッド（input.c）：メニューでは十字キー・スティック＝矢印と WASD、A＝Enter、B＝Esc。試合中は START＝Esc、BACK＝Enter
//   どの画面もキーのまま書けるように、IsKeyPressed にゲームパッドを足す（マクロの中の IsKeyPressed は raylib のもの）
void PadUpdate(bool inPlay);
bool PadKeyPressed(int key);
bool GamepadPressedAny(void);
bool PadActive(void);   // 最後に触ったのがゲームパッド
#ifndef PAD_NO_WRAP
#define IsKeyPressed(k) (IsKeyPressed(k) || PadKeyPressed(k))
#endif
#include <string.h>
#include <time.h>

// 言語：英語 / 日本語（メニューの Language で切り替え）。TR("英語", "日本語") で表示する文字を選ぶ
enum { LANG_EN, LANG_JA };
extern int gLang;
extern int gLook;   // 見た目：0 = ふつう、1 = アニメ調、2 = ドット風（render.c）
void PixelBegin(void);   // ドット風：DrawSky の前に
void PixelEnd(void);     // ドット風：AtmosOverlay の後に（ふつうの見た目ならここでポスト処理をかける）
// ---- 見た目の底上げ（「ふつう」の見た目のときだけ効く。アニメ調・ドット風は今までどおり） ----
//   1 = 入れる、0 = 切る。作るときに make CFLAGS="... -DFX_POST=0" のようにも切れる
#ifndef FX_SOFT_SHADOW
#define FX_SOFT_SHADOW 1      // 選手とボールの下の柔らかい影
#endif
#ifndef FX_POST
#define FX_POST        1      // ポスト処理のシェーダー：色調補正＋軽いビネット
#endif
#ifndef FX_BLOOM
#define FX_BLOOM       1      // ポスト処理の中の軽いブルーム（FX_POST が 1 のときだけ。重ければこれだけ切れる）
#endif
#ifndef FX_BALL_TRAIL
#define FX_BALL_TRAIL  1      // ボールの短い残像
#endif
#define FX_SATURATION   1.10f   // 色の濃さ（1 = そのまま）
#define FX_CONTRAST     0.22f   // 明暗のめりはり（0 = そのまま。S 字のカーブをこの割合だけ混ぜる）
#define FX_VIGNETTE     0.20f   // ビネット：画面の四隅をこの割合まで暗くする
#define FX_BLOOM_K      0.32f   // ブルームの強さ
#define FX_BLOOM_THRESH 0.80f   // この明るさより上だけがにじむ
#define FX_TRAIL_TIME   0.12f   // 残像の長さ（秒）
#define FX_TRAIL_V0     7.0f    // この速さ（m/s）から残像が出始め
#define FX_TRAIL_V1     22.0f   //   この速さで最大
#define FX_TRAIL_N      16      // 残像に使う点の数の上限
void DrawBallShadow(Vector3 ball, float vr);   // ボールの影（真下。高いほど大きく薄くぼける）
void DrawBallAfterimage(const Vector3 *pts, int n, Vector3 camPos, float vr, float strength, Color col);   // pts は古い順
#define TR(en, ja) (gLang == LANG_JA ? (ja) : (en))
#define TL(en, ja) (en)   // 試合中のテロップ（コール・判定・警告）は英語のまま（いずれ音声のコールにする）
void UiFontInit(void);
const Font *UiSmoothFont(void);
bool UiJapaneseOk(void);
void UiDrawText(const char *t, int x, int y, int size, Color c);
// ---- 新しい画面の部品（ui_kit.c）。座標・大きさは HTML のモック（1600×900）の値のまま ----
typedef enum { UF_JP400, UF_JP500, UF_JP700, UF_BC500, UF_BC600, UF_BC700, UF_COUNT } UiFontId;   // Noto Sans JP 400/500/700、Barlow Condensed 500/600/700
typedef struct { float s, ox, oy; float tk, tcx, tcy; } UiState;   // 縮める倍率・左上のずれ、拡大中の倍率と中心（画面）
extern UiState gUi;
#define UI_ANIM_TIME 0.18f   // カーソルが乗った・選ばれたときに明るく・大きくなるまでの時間（秒）
bool  UiFontsReady(void);
bool  UiFontsLoaded(void);
void  UiBegin(int W, int H, Color bg);
void  UiScaleOnly(int W, int H);
int   UiFontsLoadStep(void);
void  UiFontsDisable(void);
void  DrawLoadingScreen(int W, int H, float prog, const char *hint, const char *title);
Rectangle UiR(float x, float y, float w, float h);
Vector2 UiMouse(void);
bool  UiOver(float x, float y, float w, float h);
void  UiPushScale(float cx, float cy, float k);
void  UiPopScale(void);
void  UiRect(float x, float y, float w, float h, Color c);
void  UiRound(float x, float y, float w, float h, float rad, Color c);
void  UiCard(float x, float y, float w, float h, float rad, Color fill, float bw, Color border);
void  UiRoundTopBand(float x, float y, float w, float h, float rad, float bandH, Color c);
float UiTextW(UiFontId f, const char *t, float px, float ls);
float UiTextH(UiFontId f, float px);
void  UiText(UiFontId f, const char *t, float x, float top, float px, Color c, float ls);
void  UiTextLH(UiFontId f, const char *t, float x, float boxTop, float px, float lineH, Color c, float ls);
void  UiTextR(UiFontId f, const char *t, float right, float top, float px, Color c, float ls);
void  UiTextC(UiFontId f, const char *t, float cx, float top, float px, Color c, float ls);
float UiFitPx(UiFontId f, const char *t, float px, float maxW, float minPx, float ls);
Color UiHex(unsigned int rgb);
Color UiLift(Color c, float k);
float UiAnim(int id, bool on);
void  UiSdfTextMode(bool on);   // lang.c：UiDrawText を新しいフォントで描く（シーズンのハブの中の前からの画面）
float UiKeyChip(const char *k, float x, float top, float px, Color text, Color border, Color bg, float bw, float padX, float padY);

int  UiMeasureText(const char *t, int size);
#ifndef UI_NO_TEXT_OVERRIDE   // 文字はすべて言語に合ったフォントで描く
#define DrawText(...) UiDrawText(__VA_ARGS__)
#define MeasureText(...) UiMeasureText(__VA_ARGS__)
#endif
const char *ShotNameUI(int t);
const char *ServeNameUI(int t);
const char *LevelNameUI(int l);
const char *SurfNameUI(int s);
const char *StyleNameUI(int s);
const char *ResultTextUI(int r);

// SWEET SPOT — 打点と球種がちゃんと結果に効く、球足の速いリアル系テニス
// AI と試合をする（練習モード：ラリー・リターン・サーブもある）。
// 打点（タイミング・体からの距離・高さ）の良し悪しで、球速・回転・コースのずれが決まる。
// 単位はすべてメートル・秒・ラジアン。座標系: x=横, y=上, z=縦（自分側が +z、相手側が -z）

// ---- コート寸法（ITF 規格） ----
#define COURT_LEN        23.77f
#define HALF_LEN         (COURT_LEN * 0.5f)
#define SINGLES_W        8.23f
#define DOUBLES_W        10.97f
#define SERVICE_Z        6.40f              // ネットからサービスラインまで
#define NET_H_CENTER     0.914f
#define NET_H_POST       1.07f
#define NET_POST_X       (DOUBLES_W * 0.5f + 0.914f)
#define LINE_W           0.05f

// ---- ボールの物理 ----
#define BALL_R           0.0335f
#define BALL_MASS        0.057f
#define GRAVITY          9.81f
#define AIR_RHO          1.21f
#define DRAG_CD          0.55f
#define BALL_AREA        (PI * BALL_R * BALL_R)
#define K_AIR            (0.5f * AIR_RHO * BALL_AREA / BALL_MASS)   // 空気の力 = K_AIR * 係数 * 速さ^2
#define SPIN_DECAY_TAU   4.0f    // 回転が空気で弱まる時定数（秒）

// ---- コートの種類 ----
// 摩擦（mu）：バウンドで横の速さがどれだけ落ちるか。大きいほど遅いコート
// 反発（e）  ：どれだけ跳ねるか
// ITF のコート速度（Court Pace Rating）= 100(1 - mu) + 150(e - 0.81) で、クレー 約 19（遅い）、ハード 約 34、芝 約 45（速い）
typedef enum { SURF_HARD, SURF_CLAY, SURF_GRASS, SURF_COUNT } SurfaceType;
typedef struct {
    const char *name;
    float mu, e;
    float keep;           // 表面のめり込みで、回転に関係なく横の速さがこれだけ残る（クレーは柔らかいので減る）
    float slideDecel;     // 滑るときの減速（m/s^2）。小さいほど長く滑る
    float slideMin;       // これより速く走っていると滑れる
    Color court, outside, lines;
} Surface;
extern float gSurfK;   // コートの差の強さ（1 = そのまま。かんたんモードは弱める：ハードに寄せる）
float SurfMu(void); float SurfE(void); float SurfKeep(void);

#define BOUNCE_E         (SurfE())    // 反発（ハードは 0.77：空気抵抗込みで 2.54m から落として 1.40m、規格 1.35〜1.47m）
#define COURT_MU         (SurfMu())   // 摩擦
#define ROLL_FRICTION    1.5f    // 転がり中の減速（1/秒）

#define RPM_TO_RADS      (2.0f * PI / 60.0f)
#define PHYS_DT          (1.0f / 240.0f)   // 物理は固定ステップで回す（速い球でもすり抜けない）
#define TRAIL_N          900
#define CHARGE_TIME      0.5f              // 押す長さ：これだけ押すとベースライン近くまで深く（強さも最大）
#define HOLD_MAX         1.0f              // 押し続けても一番深いところで止まる（ボールを待つ間押していてもアウトにはならない）
#define HOLD_DEEP_MARGIN 0.5f              // 一番深いところは、球種の一番深い狙いより 0.5m 浅く（ベースラインの約 2m 手前）
#define HOLD_POWER_BASE  0.60f             // 押す長さ 0 でも、強さはこの割合から（強い球に溜めは要らない）
#define SLICE_SIDE_RATIO 0.80f  // スライスの横回転：逆回転の何割（フォアは右、バックは左に曲がる）
#define REBOUND_VY_KEEP  0.60f   // 跳ね返りの分が持ち続ける、来た球の上下の速さの割合
#define RETURN_REACH     0.45f   // リターンは跳んで伸びて取る：届く範囲と、距離の許容幅の上乗せ（m）
#define RETURN_SWING     0.65f   // リターンはコンパクトに合わせる：自分のスイングの分はこの割合（入るが浮きやすい）
#define LUNGE_TIME       0.40f   // 跳んで伸びる見た目の長さ（秒）
#define OFFBALANCE_R     1.80f   // これより遠い球は体勢が崩れて取る（ぎりぎりの音を鳴らす）
#define LUNGE_R          1.35f   // これより遠い球は、足を大きく踏み出して取る（見た目）
#define VOLLEY_MIN_KMH   35.0f   // ボレーで勢いを殺すときの下限
#define VOLLEY_PITCH_ERR 0.55f   // ボレーの上下のぶれの倍率（面を固めて当てる）
#define CROUCH_LIFT      0.30f   // しゃがむと、低い球をこれだけ高い球として打てる（腰を落として目線と面を下げる）
#define CROUCH_SPEED     0.60f   // しゃがんでいる間の走る速さの割合
#define SERVE_SPEED_ERR  0.4f   // 速いサーブのぶれの増え方（125km/h を超えた分）
#ifndef RETURN_X
#define RETURN_X           3.2f    // レシーブの立ち位置：センターから横へ（m）。サーバーが真ん中寄りから打つとき。センターとワイドの真ん中（レシーバーが打つ深さで）
#endif
#ifndef SERVE_READ
#define SERVE_READ         0.5f    // サーブへの反応の速さ（ふつうの球の反応時間に掛ける）。トスとフォームで読めるので短い
#endif
#ifndef RETURN_MOVE_K
#define RETURN_MOVE_K      1.6f    // 横へ大きく動かされた速いサーブを、慌てて返し損なう強さ（センターでもワイドでも）
#endif
#define RETURN_MISS_EASY   0.40f   // 速いサーブ（150km/h〜）をレシーバーが返せない（ラケットに当てられない・枠に当たる）起きやすさ：EASY
#define RETURN_MISS_NORMAL 0.20f   //   NORMAL
#define RETURN_MISS_PRO    0.13f   //   PRO
#define TOUCH_READ_DELAY 0.20f  // ロブ・ドロップに AI が反応するまでの遅れ（打つ形が普通のストロークと同じで読めない）。強い AI ほど短い
#define BACKPEDAL_SLOW   0.32f  // AI が後ろ（ネットと反対）へ走るときに遅くなる割合（向きを変えて走るので）
#define AI_LAPSE_EASY    0.220f  // AI の打ち損じの起きやすさ（1 球あたり。楽な体勢のラリーの球だけ）
#define AI_LAPSE_NORMAL  0.120f
// フォアとバックの違い：フォアは速く、攻めるとぶれる。バックは遅めで、ラリーでは堅いが、走らされた・高い打点では崩れる
#define FH_SPEED_K      1.04f
#define BH_SPEED_K      0.97f    // フォアとの差は約 7%
#define FH_RISK_ERR     1.18f    // フォアで攻めた（強打・ライン際・タイミングのずれ）ときのぶれ
#define BH_RALLY_ERR    0.88f    // 普通のラリーのバックのぶれ（堅い）
#define BH_STRETCH_ERR  1.35f    // 走らされた・高い打点（BH_HIGH_H より上）のバックのぶれ
#define BH_HIGH_H       1.30f
#define AI_LAPSE_PRO     0.060f
// 長いラリーほど AI の集中が切れる：この打数（サーブも 1）を超えたら、凡ミスの起きやすさが 1 打ごとに K ずつ増える（上限 MAX 倍）
#ifndef RALLY_PRESSURE_START
#define RALLY_PRESSURE_START 6
#endif
#ifndef RALLY_PRESSURE_K
#define RALLY_PRESSURE_K     0.12f
#endif
#ifndef RALLY_PRESSURE_MAX
#define RALLY_PRESSURE_MAX   3.0f
#endif
extern int gRallyHits;   // 今のラリーの打数（サーブも 1）。AI が打つ直前に入れる
#define AI_LAPSE_ATTACK  3.0f    //   決めにいく球はこの倍
#define AI_LAPSE_ERR     2.0f    //   打ち損じたときのぶれの倍率
#define AI_LAPSE_Q       0.35f   //   打ち損じたときの当たりの質の倍率
#define AI_ATTACK_ERR    3.0f    // 決めにいく球のぶれの倍率（力み）
#define AI_LAPSE_ATTACK_MIN 0.12f  // 決めにいく球の打ち損じの最低の起きやすさ
#define KNEE_BEND        0.10f   // 構えで腰を落とす量（m）。脚の長さ 0.88m に対して
#define KNEE_LOAD        0.07f   // ストロークで引いたときにさらに沈む量（打つときに脚で押し上げる）
#define SPLIT_TIME       0.32f   // スプリットステップ（跳んで着地するまで）の長さ（秒）
#define CELEB_TIME       1.7f    // ポイント後のしぐさの長さ（秒）
// 版：リリースまでは表紙（タイトル画面の右上）に出す。どの版で遊んでいるかがすぐわかるように
//   GAME_VERSION は手で上げる。BUILD_ID はビルドのときに Makefile が git から入れる（コミット・その日時・ブランチ。手元の変更があれば +）
//   リリースのときは SHOW_VERSION を 0 にする（それでも小さな版の表示 VersionLabel はいつも出す：遊んでいる人がどの版かわかるように）
#define GAME_VERSION "0.10.0"
#ifndef SHOW_VERSION
#define SHOW_VERSION 0   // 試してもらう版は make CFLAGS="... -DSHOW_VERSION=1" で出せる
#endif
#ifndef BUILD_ID
#define BUILD_ID "unknown"
#endif
// 売る版（make SALE=1）：実在の選手・大会に似せたものを架空のものにする。PN(自分用, 売る版)
#ifdef SALE_BUILD
#define PN(real, sale) sale
#define SALE_ONLY 1
#else
#define PN(real, sale) real
#define SALE_ONLY 0
#endif
enum { CELEB_NONE, CELEB_FIST, CELEB_VAMOS, CELEB_ROAR, CELEB_COMEON, CELEB_RANT,
       CELEB_HANDS_HEAD, CELEB_RACKET_UP, CELEB_RACKET_POINT, CELEB_JUMP_FIST, CELEB_ARMS_UP, CELEB_KNEES, CELEB_HEART,
       CELEB_EAR,       // 耳に手を当てて観客をあおる（ジョコビッチ、アルカラス）
       CELEB_SHRUG,     // 両手を小さく広げるだけ（メドベデフ：喜ばない）
       CELEB_THROW,     // 怒ってラケットを前の地面へ投げつける
       CELEB_SWAT,      // 怒って、ポイントが終わった球を観客席へかっ飛ばす
       RIT_BOUNCE,      // サーブ前：ボールをつく（回数は ritBounces）
       RIT_NADAL,       // ナダルの儀式：パンツを引っぱり、肩・鼻・耳を触ってから、ボールをつく
       RIT_HAIR,        // 髪を耳にかけてから、ボールをつく（フェデラー、シフィオンテク）
       RIT_STRINGS,     // 後ろを向いてガットを直してから、ボールをつく（シャラポワ）
       CELEB_TROPHY,    // 優勝：トロフィーを頭の上に掲げる（ラケットは足もとに置く）
       CELEB_PRESS,     // 記者会見：ラケットを持たず、両手を机の上に置く（ニュースの写真）
       CELEB_COUNT };
#define RIT_BOUNCE_T 0.42f
// 髪型
enum { HS_SHORT, HS_SWEPT, HS_CURLY, HS_CURLY_SHORT, HS_NADAL, HS_FADE, HS_SPIKY, HS_PONY, HS_BUN };   // ボールを 1 回つく長さ（秒）
float RitualStart(int kind);              // 儀式のうち、ボールをつき始めるまでの時間
float RitualDuration(int kind, int bounces);
// 選手の気持ちの癖：サーブ前の儀式、ポイント間のしぐさ、プレッシャーへの強さ（リサーチより）
typedef struct {
    int   serveRit, bMin, bMax, bBig;   // サーブ前の儀式と、ボールをつく回数（大事なポイントでは bBig 回増える）
    int   betweenRit; float betweenChance;   // ポイントの間のしぐさ（自分が打たないとき）
    float dfNerves;    // 大事なポイントのセカンドサーブでぶれる（ダブルフォールト）
    float decider;     // 最終セットでの強さ（錦織）
    float tilt;        // 大事なポイントやセットを落とすと崩れる量
    float tank;        // セットを先に取られると気持ちが切れる量（キルギオス）
    float underarm;    // ファーストサーブでアンダーサーブを打つ割合（相手が下がっているとき）
} Mental;
extern const Mental MENTAL[];
extern bool gDecidingSet;   // 最終セット
#define SMASH_TIME       6.2f    // ラケットを叩きつける見た目の長さ（秒）
#define SMASH_NHITS      5       // 地面に叩きつける回数
#define SMASH_HITS       { 0.60f, 1.80f, 3.00f, 4.20f, 5.40f }   // 地面に当たる時間（秒。約 1.2 秒おき。render.c の動きと同じ）
#define RAGE_TIMING      0.35f   // 怒りが最大のとき：タイミングのばらつきがこれだけ減る
#define RAGE_POS         0.30f   //   立ち位置のずれが減る
#define RAGE_SPEED       0.25f   //   走る速さの上乗せ（m/s）
#define RAGE_ERR         0.25f   //   打球のぶれが減る
#define RAGE_LAPSE       0.50f   //   打ち損じが減る
#define RAGE_DECAY_GAME  0.80f   // ゲームが終わるたびに怒りがこの割合に弱まる
#define FWD_ASSIST_Z0    11.0f   // 前で打つストロークの手助け：ネットからこの距離より前で効き始め
#define FWD_ASSIST_Z1     6.5f   //   ここ（サービスラインのあたり）より前で最大
#define FWD_SPIN_ADD      0.8f   //   トップスピンの上乗せ（最大で 1.8 倍）
#define FWD_SPIN_ADD_FLAT 1.6f   //   フラットドライブは（最大で 2.6 倍）
#define FWD_PITCH_CUT     0.45f  //   上下のぶれを減らす割合
#define FWD_REBOUND_CUT   0.60f  //   沈んでくる球で下へずれる分を減らす割合
#define STAGGER_T0       0.10f   // よろめき：打った後に体勢を立て直す時間 = T0 + T1 × 崩れ具合（0〜1）
#define STAGGER_T1       1.40f
#define STAGGER_REACT    1.0f    //   相手が打ったときにまだよろめいていたら、残りの時間 × これだけ反応が遅れる（AI）
#define STAGGER_HUMAN    0.5f    //   自分（人間）は崩れ具合をこれだけに（方向を読む分、AI より不利なので）
#define STAGGER_SPEED0   0.10f   //   立て直し始めの走る速さの割合（だんだん戻る）
#define FOOT_ASSIST_R     1.4f    // 足の自動調整：理想の立ち位置からこの距離以内なら寄せる（m）
#define FOOT_ASSIST_SPEED 2.5f   //   寄せる速さの上限（m/s）
#define FOOT_ASSIST_T     0.7f   //   打つ予定の時刻まで、この秒数以内で効く
#define SLICE_NET_MARGIN  0.30f  // スライス（ストローク）がネットの上を通る余裕の目標（m）。足りなければ少し遅くする
#define HUMAN_TIMING_TOL  1.5f   // 人間のタイミングの許容幅の倍率（マウスを離す瞬間で合わせるのは AI より不利なので）
#define QUALITY_EXP      0.60f   // 当たりの質＝（タイミング×距離×高さ）のこの乗
#define SIT_H0           1.10f   // 上から叩ける球：この高さから効き始め
#define SIT_H1           1.70f   //   この高さで最大
#define SIT_BONUS        0.60f   //   当たりの悪さを最大でこの割合だけ取り戻す（質 30% → 72%）
#define SIT_POS_BONUS    0.80f   //   前後（タイミング）と左右（距離）の許容幅を最大でこの割合だけ広げる
#define AIM_SIDE_SAFE    2.90f   // これより外（サイドラインの約 1.2m 内側から先）はライン際：印の動きが重くなり、印の色が変わる
#define AIM_SIDE_HEAVY   0.35f   //   ライン際で外へ動かすときの重さ（マウスの動きのこの割合しか動かない）
#define AIM_SIDE_REAL    3.85f   // 左右の狙いの限界（サイドラインの約 0.25m 内側）
#define REAL_SIDE_MARGIN   0.05f  // リアルでも、当たりが良ければ落ちる所をサイドラインのこれだけ内側に収める
#define SIDE_ASSIST_Q0     0.30f  //   この質から補正が効き始め
#define SIDE_ASSIST_Q1     0.65f  //   この質で完全に補正
#define CASUAL_SIDE_MARGIN 0.25f  // カジュアルでは、落ちる所をサイドラインのこれだけ内側に収める（横にはアウトしない）
#define AIM_CURVE_K      1.6f    // 曲線の狙い方：マウスをこれだけ振ると、ライン際までの約 76%（大きく振るほど近づくが外には出ない）
#define AIM_LANE_STEP    1.0f    // マウスをこれだけ振る（狙いの単位で）と、隣の位置へ移る
#define AIM_LANE_MID     1.9f    // 左右の位置：真ん中から 1.9m
#define AIM_LANE_WIDE    3.5f    //   ライン際：真ん中から 3.5m（サイドラインの約 0.6m 内側）
#define AIM_LANE_WIDE_CASUAL 3.3f
#define AIM_SIDE_CASUAL  3.60f   // カジュアルは横にアウトしないので、サイドラインの約 0.5m 内側まで狙える
#define HOLD_POWER_MAX   1.00f             // 押しきったときの強さ（全力で振り切るのとは違う）

// ---- 打点（右利き。体の右がフォア、左がバック） ----
#define PLAYER_SPEED     6.0f    // 走る速さ（m/s）
#define PLAYER_ACCEL     9.0f    // 加速（m/s^2）。最高速まで 0.67 秒
#define PLAYER_BRAKE     20.0f   // 減速（m/s^2）。最高速から 0.3 秒・0.9m で止まる
#define CHARGE_MOVE      1.00f   // 溜めている（テイクバックしている）間の走る速さの割合
// スライド：溜めながら速く走っていて減速・切り返しをすると、足を滑らせながら打てる（止まる必要がない）
#define SLIDE_MIN_SPEED  (SURFACES[gSurface].slideMin)     // これより速く走っているとスライドになる（クレーは遅くても滑れる）
#define SLIDE_DECEL      (SURFACES[gSurface].slideDecel)   // 滑っている間の減速。ハード 7（6m/s から 2.6m）、クレー 4.5（4m）、芝 9
#define SLIDE_END_SPEED  0.8f
#define SLIDE_REACH      0.30f   // スライド中は低く広い構えになり、リーチがこれだけ伸びる
#define NO_BRAKE         1e6f    // TravelTime に渡すと「止まらずに滑り込む」計算になる
// 打点は「体のまわりの立体的な範囲」で考える。上から見て、体の中心からボールまでの
//   距離 r と、向き θ（真横が 0°、真正面が 90°、後ろがマイナス）で評価する
#define IDEAL_FWD        0.40f   // 理想の打点：体より 40cm 前
#define IDEAL_SIDE       0.85f   // 理想の打点：体から横に 85cm
#define IDEAL_R          0.94f   //   → 体からの距離 94cm
#define IDEAL_ANGLE      25.0f   //   → 向き 25°（横やや前）
#define VOLLEY_ANGLE     40.0f   // ボレーはもっと前で触る
#define TOL_ANG_COMPACT  55.0f   // タイミング（向き）の許容幅。溜めなしのコンパクトなスイング
#define TOL_ANG_FULL     40.0f   //   〃 フルスイング。大きく振るほどシビア
#define VOLLEY_TOL_BONUS 1.30f   // ボレーはテイクバックが小さいので許容幅が広い
// 股抜き（トゥイーナー）：後ろへ走って追いついた低い球を、股の間から打つ（shots.c）
#define TWEENER_RUN      2.0f    // ネットから離れる向きにこれ以上の速さ（m/s）で走っている
#define TWEENER_DZ0     -0.05f   // 球が体よりこれだけ後ろ（走る先）から
#define TWEENER_DZ1     -1.30f   //   ここまで（m。マイナスが後ろ）
#define TWEENER_DX       0.60f   // 体の真ん中から横にこれ以内（股の下を通せる）
#define TWEENER_IDEAL_DZ -0.50f  // 理想：体の 50cm 先
#define TWEENER_IDEAL_H  0.55f   //   膝の上くらいの高さ
#define TWEENER_Q_MAX    0.70f   // 当たりの質の上限
#define TWEENER_CHARGE   0.30f   // 振りの強さの上限
#define TWEENER_ERR      2.6f    // ぶれの倍率
#define TWEENER_YAW_ERR  9.0f    // 横のぶれの上乗せ（度）
#define BEHIND_LIMIT    -55.0f   // これより後ろに入られたら振り遅れ（空振り）。それより手前なら、遅れても押し出すように当たる（当たりは悪い）
                                 //   前は -75°（ほぼ真後ろまで取れた）→ -35° にしたら厳しすぎた：速い球は体の横で 1 コマに 25° ほど進むので、1 コマ遅れただけで空振りになっていた
#define BEHIND_LIMIT_CASUAL -65.0f   //   カジュアル（前は -80° → -50°）
// 空振りにするのは、角度が後ろすぎて、しかも体の面よりこれだけ後ろに抜けた球だけ。体のすぐ近くの球は角度が一気に変わる
//   （30cm の所を通る速い球は 1 コマで前から後ろへ抜ける）ので、角度だけで決めると詰まった球まで空振りになっていた。詰まった球は弱く当たる
#define BEHIND_DIST      0.45f
#define BEHIND_DIST_CASUAL 0.60f
// ハーフバウンドのリターン（SABR：サービスラインまで詰めて、弾んだ直後の低い球を打つ）：速いサーブほど面を合わせにくい。
//   低く上がり際（0.75m より下で上向き）で、来た球が 60km/h より速いほど当たりの質が落ちる（0.25m 以下・120km/h 以上で最大）
#define HALFVOL_H0       0.75f
#define HALFVOL_H1       0.25f
#define HALFVOL_KMH0     60.0f
#define HALFVOL_KMH1    120.0f
#define HALFVOL_Q_LOSS   0.65f   // 最大でこれだけ質が落ちる
// 振っている途中でもラケットはボールに合わせにいく（人間は振りながら微調整している）。
// 早く振っても、この時間先までなら当たる。ただし早かった分だけ質が落ち、引っ張り気味になる
#define ADAPT_EARLY      0.20f   // 秒
#define ADAPT_PENALTY_T  0.30f   // この時間早いと、タイミングの質が最低（10%）になる
#define REACH_SIDE       2.10f   // これ以上遠いと届かない。腕＋ラケット 1.6m ＋最後の踏み込み 0.5m
#define REACH_DIVE       2.80f   // 走っている勢いで飛びつけば、ここまで届く（打った後は倒れる）
#define DIVE_MIN_SPEED   2.5f    // 飛びつくには、ボールの方向にこの速さ（m/s）以上で走っている必要がある
#define DIVE_QUALITY     0.35f   // 飛びついた球の質は 35% に落ちる
// バトルモード：体力と、減り方
#define BATTLE_HP          100.0f
#define BATTLE_DMG_WINNER  14.0f   // ウィナーを決められた（自分のミスでは体力は減らない）
#define BATTLE_DMG_ACE     16.0f   // エース
#define BATTLE_DMG_BODY    24.0f   // 体にボールを当てられた
#define BATTLE_BODY_R      0.40f   // 体に当たったとみなす、体の中心からの距離（m）
#define BATTLE_AI_BODY     0.20f   // AI が体を狙う割合
// ボディショット（ふつうの試合も。現実のルール：打った球が相手の体・服に当たったら、打った側のポイント）
//   体は足元を中心にした円柱とみなす（腕とラケットは入れない：ラケットに当たったら打ち返したのと同じ）
#define BODY_HIT_R         0.24f   // 円柱の半径（m）：肩幅の半分 ＋ 球の半径
#define BODY_CROUCH_K      0.35f   // しゃがむ（Q）と、円柱の高さがこの割合だけ低くなる（ネット前で顔をよける）
#define BODY_DODGE         0.75f   // AI が見送る球が体に向かってくるとき、横へよける距離（m）
// ネット：選手はネットをすり抜けない。ルール「ネットタッチ」があれば、ポイント中に体が触れるかラケットがネットを越えたら失点
#define NET_BODY_R         0.20f   // 体の前後の厚みの半分（つま先まで、m）。体の中心がネットからこれだけの所で、体がネットに触れる。ここより先へは進めない
#define NET_RACKET_R       0.13f   // ラケットの面の半分の幅。打った瞬間、球がネットからこれより近いと、ラケットがネットを越える（触れる）
#define NET_AI_KEEP        0.45f   // AI（自動操作も）は、体の中心がこれより前へ出ない（走ってネットに触れない）
// ルールの設定（設定 → ルール。保存される）。バトルのボディショットは設定に関係なくいつもあり
extern bool gRuleNetTouch;   // ネットタッチ：体がネットに触れる・ラケットがネットを越えたら失点
extern bool gRuleBodyShot;   // ボディショット：生きている球が体に当たったら、打った方のポイント
extern bool gBattle;   // バトルモードの試合中（AI が体を狙う）
extern bool gRallyPartner;   // ラリー練習：AI は打ちやすい所へつなぐ
// 「お静かに」：サーブの前に観客がざわつく（QUIET_TIME 秒）→ 残り QUIET_SAY 秒で主審が注意 → 残り QUIET_THANKS 秒で「ありがとう」→ サーブ
#define QUIET_TIME   4.2f
#define QUIET_SAY    3.0f
#define QUIET_THANKS 1.0f
#define RETURN_POINT_GAP 2.0f   // リターン練習：ポイントが終わってから、相手が次のサーブの準備（儀式）を始めるまで。試合と同じ（その間に主審のスコアコール）
#define INPUT_LOCK 0.6f   // 試合・練習に入った直後、打つ・サーブの入力を受けない時間（秒）
#define CINE_COUNT 4   // 撮影モードのカメラの数
#define TUT_SPOT ((Vector3){ 2.6f, 0.02f, HALF_LEN - 1.2f })   // 練習：最初に動いていく場所（自分のコートの右寄り）
#define DIVE_DOWN_TIME   1.10f   // 飛びついた後、起き上がるまでの時間（秒）
// 踏み込み（ランジ）：打点に入れていない球へ、体ごと倒れ込んで届かせる。止まっていても使える
#define STRETCH_VOLLEY   0.80f   // ボレーで届く範囲の上乗せ（m）。ネット前で横を抜かれにくくなる
#define STRETCH_GROUND   0.50f   // ストローク（バウンド後）の上乗せ
// ぎりぎり届く球は、足を大きく踏み出し、腕とラケットを伸ばしきって取る（現実のテニスと同じ）。
//   届く限界は体の大きさで決まる：身長 185cm で、踏み出し＋体の傾き＋肩＋腕＋ラケット ≒ 2.6m（REACH_SIDE ＋ STRETCH_GROUND）。
//   背が高いほど遠くまで届き、低いほど届かない。伸びるほど面を合わせるだけになる（当たりの質が落ちる）。
//   走っていても、伸びて届く球には飛びつかずに伸びて取る（飛びつきは、伸びても届かない球だけ）
#define STRETCH_Q_NEAR   0.70f   // 伸びて取った球の当たりの質の倍率：届く範囲を少し超えただけのとき
#define STRETCH_Q_FAR    0.35f   //   伸びきって、ぎりぎり届いたとき（面を合わせるだけ）
#define STRETCH_PER_CM   0.0095f // 伸びきったときの届く範囲が、身長 1cm あたりどれだけ変わるか（m）。ふつうの届く範囲の分（REACH_PER_CM）と合わせて 2.6m ÷ 185cm
#define STRETCH_TIME     0.60f   // 伸びた体を戻すまでの見た目の長さ（秒）。STRETCH_RECOVER と同じ
#define STRETCH_RECOVER  0.60f   // 打ったあと、体勢を立て直すまで（秒）。この間は動きが遅い
#define STRETCH_MOVE     0.35f   //   その間の走る速さの割合
#define OVERHEAD_MIN_H   1.85f   // これより高い球は頭上で打つ（スマッシュ・ハイボレー）
#define OVERHEAD_IDEAL_H 2.55f   // 頭上の理想の打点
#define OVERHEAD_TOL_H   0.70f
#define OVERHEAD_TOL_H_LOW 1.20f // 理想より低い頭上の球（2m 前後）は、少し低くても叩ける
#define OVERHEAD_MAX_H   3.05f   // ふつうに跳んで届く高さ
#define JUMP_MAX_H       3.45f   // 思い切り跳べば届く高さ（届かない高い球は自動で大きく跳ぶ。当たりは難しい）
#define OVERHEAD_FWD     0.45f   // 頭上の理想の打点：体より少し前、少し右
#define OVERHEAD_SIDE    0.30f
#define OVERHEAD_TOL_R   0.90f

// ---- 難易度：本格（REAL）/ 簡単（CASUAL）----
// 簡単モードは「ボールの近くなら返る」：届く範囲と許容幅を広げ、当たりの質に下限をつけ、ぶれを小さくする。
// 早めに離しても、一番いい瞬間まで待って振る。AI には効かない（自分の打球を評価するときだけ）
typedef enum { STYLE_REAL, STYLE_CASUAL, STYLE_COUNT } PlayStyle;

#define CASUAL_REACH     0.50f   // 届く範囲 +50cm
#define CASUAL_TOL       1.8f    // タイミング・距離の許容幅 1.8 倍
#define CASUAL_TOL_H     1.6f    // 高さの許容幅 1.6 倍
#define CASUAL_QFLOOR    0.35f   // 当たりの質は最低 35%
#define CASUAL_ERR       0.45f   // ぶれ 45%
#define CASUAL_WAIT      1.00f   // 早く離したとき、この時間まで先の一番いい瞬間を待って振る
// タイミングのずれによる方向ずれ。早いと引っ張り、遅いと流れる。
// コースはマウスの印で決める。人間の手で揃えられる ±30ms の中では方向は変わらず、それを超えた分だけずれる
#define TIMING_PULL_DEAD_MS 30.0f
#define TIMING_PULL_DEG_MS  0.03f  // 30ms を超えた 1ms ごとに 0.03°（100ms 遅れで約 2°＝向こうのベースラインで約 0.9m）

// ---- 来た球の勢い ----
// ラケットに当たったボールの速さ ≒ EA × 来た球の速さ ＋ (1 + EA) × ラケットの速さ
// （EA はラケットとボールの「見かけの反発係数」。実測で 0.4 前後）
// 球種表の km/h は「REF_IN_KMH の球を打ち返したとき」の値として、そこからラケットの速さを逆算する
#define RACKET_EA        0.40f
#define REF_IN_KMH       60.0f
#define VOLLEY_POWER     0.60f   // ボレーは大きく振らない（パンチ）ので、自分の力は 6 割。スマッシュ（頭上）は全力で振るので減らさない

// ---- 打球のばらつき（標準偏差、度）----
// 実際のばらつき = (BASE + (1 - 質)^2 * Q) × 勢いの倍率
// 2 乗にしているのは、普通にいい当たり（質 60% 前後）ではぶれが小さく、悪い当たりで急に大きくなるように
// 勢いの倍率：ラケット面が δ ずれると、跳ね返る成分は 2δ、自分で振った成分は δ ずれる。
//            なので来た球が速いほど、同じ面のずれでも狙いが大きく狂う（1〜2 倍）
#define ERR_YAW_BASE     0.5f
#define ERR_YAW_Q        2.5f
#define ERR_PITCH_BASE   0.2f
#define ERR_PITCH_Q      3.5f
#define PITCH_ERR_REF_MS 22.0f   // この速さ（約 80km/h）の球で、上下のぶれが基準どおり。速い球ほど小さく
#define PITCH_ERR_MAX    4.0f    // 上下のぶれの上限（度）
// 芯を外したときのラケットのねじれ。来た球が重い（速い）ほど大きい
// 倍率 = 1 + (1 - 質) × (来た球の速さ - TWIST_FREE_KMH) / TWIST_KMH
// ラリーの普通の球（45km/h 以下）では効かず、速いサーブや強打で効く
#define TWIST_FREE_KMH   45.0f
#define TWIST_KMH        18.0f

// ---- 踏み込み ----
// 前に踏み込みながら打つと、体重が乗って球が重くなり、ラケットもぶれにくい。下がりながらだと逆
#define STEP_FULL        3.0f    // この速さ（m/s）で踏み込むと効果が最大
#define STEP_POWER_KMH   12.0f   // 最大の踏み込みでラケットの速さに上乗せされる量
#define STEP_STABILITY   0.35f   // 最大の踏み込みで、ねじれ・ばらつきが 35% 減る（下がると 35% 増える）

// ---- サーブ ----
#define SERVE_REACH      2.80f   // 腕とラケットを伸ばした打点の高さ
#define SERVE_IDEAL_H    2.90f   // これ以上の高さで打てば満点（腕を伸ばしきった一番高いところ）。低いと減点
#define SERVE_CHARGE_TIME 0.45f  // サーブの溜めが最大になるまで（トスの一番上までに溜めきれる）
// サーブの深さ：トスを上げてから離すまでの時間で決まる（0.30 秒で浅い、0.70 秒でサービスラインの 0.8m 外）
#define SERVE_DEPTH_T0    0.30f
#define SERVE_DEPTH_T1    0.70f
#define SERVE_DEPTH_SHORT (-4.0f)
#define SERVE_DEPTH_LONG  (-7.2f)
#define VOICE_NET_Z       (SERVICE_Z + 1.5f)   // これよりネットに近いところから打つときは声を出さない
#define GRUNT_LEAD        0.235f  // 打つ前の声（grunt_pre）を、打つこの秒数前から鳴らす
#define AI_TOSS_HIT_T     0.52f   // AI はトスを上げてからこの時間で打つ（一番上を少し過ぎたところ）
#define SERVE_TOL_H      0.30f   // 打点の高さがこれだけずれると質 0
#define SERVE_OVERREACH  0.25f   // 理想の打点よりこれだけ高い球まで、背伸びして届く。トスの最高点（2.95m）は必ず届く
#define TOSS_SPEED       4.55f   // トスの初速（上向き、m/s）。手から 1.9m で離すと最高点 2.95m（届く高さの中）
#define TOSS_SPREAD      0.06f   // トスのぶれ（標準偏差、m）。悪いトスは見送れる（押しっぱなしで落とす）
#define TOSS_TOL         0.50f   // トスがこれだけずれると質 0

typedef enum { RESULT_NONE, RESULT_IN, RESULT_OUT, RESULT_NET } ShotResult;
// 前の3つが通常ショット、後ろの3つが Shift を押しながら打つタッチショット
typedef enum {
    SHOT_FLAT, SHOT_TOP, SHOT_SLICE,             // L / J / K
    SHOT_SLICE_LOB, SHOT_TOP_LOB, SHOT_DROP,     // Shift + L / J / K
    SHOT_COUNT
} ShotType;
#define SHOT_NORMAL_COUNT 3
typedef enum { HITTER_NONE, HITTER_OPP, HITTER_PLAYER } Hitter;   // OPP = 相手（球出しマシンか AI）

// 球種ごとの性格。溜め 0→1 で min→max に変わる
// rpm はプラスがトップスピン、マイナスがバックスピン（スライス）
// idealHeight / tolHeight: その球種が一番打ちやすい打点の高さと、許容幅
// depth / shortDepth / deepDepth: 狙う深さ（何も押さない / S / W）
// highArc: 同じ着地点に落ちる2つの弾道のうち、高い方を選ぶ（守りのロブ）
// touchAngle: 0 以外なら、打ち出し角をこの角度に固定して「届く速さ」を逆算する（ドロップ）。
//             このとき min/maxKmh は使わず、溜めは回転量だけに効く
typedef struct {
    const char *name;
    float minKmh, maxKmh;
    float minRpm, maxRpm;
    float idealHeight, tolHeight;
    float tolSide;          // 体からの距離の許容幅。スライスは腕を伸ばしても打てるので広い
    float depth, shortDepth, deepDepth;
    bool  highArc;
    float touchAngle;
    Color color;
    float tolTiming;        // タイミングの許容幅の倍率（スライスは面を合わせるだけなので広い、フラットは狭い）
    float reach;            // リーチの上乗せ（m）。スライスは片手で腕を伸ばして届く
    float highBand;         // 理想の高さより上でも質が落ちない幅（m）。フラットは肩の高さから上から叩ける、トップスピンは肩より上だと振り上げにくい
} ShotSpec;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    Vector3 spin;          // 角速度ベクトル（rad/s）。向き＝回転軸、長さ＝回転の速さ
    bool    active;
    bool    hitNet;
    bool    netCord;       // ネットの白帯をかすめて越えた（ネットイン。サーブならレット）
    int     side;          // 狙った側：-1=相手コート(z<0)、+1=自分のコート(z>0)
    int     shotId;        // 自分の打球の通し番号（プレイ記録で結果と結び付ける）
    bool    touch;         // ロブ・ドロップ（打つ形からは読みにくい）
    int     bounces;
    float   netClearance;  // ネット上を通過したときの余裕（m）。マイナスならネットに当たった
    float   peakAfterFirstBounce;
    ShotResult result;
    Hitter  lastHitter;
    float   age;           // 打たれてからの時間（秒）
    bool    isServe;       // サーブならサービスボックスで判定する
    float   boxX0, boxX1;  // サービスボックスの横の範囲
    Vector3 firstBounce;   // 最初に弾んだ位置（イン・アウトの判定に使った点）
    float   outBy;         // アウトなら、球の端がラインの外側からどれだけ外れたか（m）
    float   lineDist;      // 一番際どいラインの外側の縁から、球の中心までの距離（外向きがプラス）。BALL_R 以下ならライン上でイン
    int     lineAxis;      // そのラインの向き：0 = サイドライン（x）、1 = ベースライン・サービスライン（z）
} Ball;

// 打点の評価結果
typedef enum { MISS_NONE, MISS_EARLY, MISS_LATE, MISS_FAR, MISS_HIGH, MISS_LOW, MISS_NO_BALL } MissReason;
typedef struct {
    MissReason miss;
    bool  forehand;
    bool  overhead;    // 頭上で打った（スマッシュ・ハイボレー）
    bool  dive;        // 飛びついて打った
    bool  jumpHit;     // 届かない高さの球に大きく跳んで打った
    float angleDeg;    // 上から見たボールの向き（真横 0°、正面 90°）
    float fwdErr;      // プラス＝早い（ボールがまだ前）、マイナス＝遅い（食い込まれた）
    float timeErrMs;   // fwdErr を時間に直したもの（参考表示用）
    float inKmh;       // 来た球の速さ
    bool  isReturn;    // サーブのリターン
    bool  lunge;       // 足を大きく踏み出して（跳んで）伸びて取った
    bool  stretch;     // 届く範囲を超えた球に、体ごと倒れ込んで届かせた（体勢が崩れる）
    float stretchK;    //   どれだけ伸びたか（0 = 届く範囲を少し超えた、1 = 伸びきってぎりぎり）
    float sit;         // 上から叩ける球の度合い（0〜1）。高くて遅い球ほど大きい
    float easeKmh;     // 「遅い球なので余裕がある」の判定に使う速さ（サーブのリターンは反応で打つので余裕なし扱い）
    bool  volley;      // ノーバウンドで打った
    float stepIn;      // 打つ瞬間に前（ネット方向）へ踏み込んでいた速さ（m/s）。マイナスは下がりながら
    float side;        // 体からの横距離
    float height;      // 打点の高さ
    float vyBall;      // 打った瞬間のボールの上下の速さ（プラス＝上がり際＝ライジング）
    float qTiming, qDist, qHeight;
    float quality;     // 0〜1。3つの積
    bool  tweener;     // 股抜き（トゥイーナー）：後ろへ走って追いついた低い球を、背中を向けたまま股の間から打ち返した
} Contact;

// 見た目用：体とラケットの動き
typedef struct {
    float   swingT;        // 振ってからの時間（秒）。マイナスなら振っていない
    Contact lastContact;   // 最後のスイングの評価
    Vector3 contactLocal;  // 振った瞬間のボールの位置（体から見た座標：x=右, y=高さ, z=前）
    float   downT;         // 飛びついて倒れている残り時間
    float   windup;        // 溜め（0〜1）
    int     windStroke;    // 構え：0=フォア 1=バック 2=頭上
    float   runPhase;      // 走りの足の動き
    bool    sliding;       // 滑っている（低く広い構え）
    float   slideSide;     // 滑っている向き（体から見て右 +1、左 -1）
    float   crouch;        // しゃがみ（0〜1、見た目）
    float   lungeT;        // 跳んで伸びて取った後の残り時間（見た目）
    float   lungeDur;      //   その見た目の長さ（0 なら LUNGE_TIME。伸びきって取ったときは STRETCH_TIME：ゆっくり戻る）
    float   lungeSide;     // 跳んだ向き（体から見て右 +1、左 -1）
    bool    atNet;         // ネット前にいる（ボレーの構え：ラケットを前に出して小さく構える）
    bool    lefty;         // 左利き（見た目を左右反転して描く）
    bool    oneHanded;     // 片手バックハンド
    float   velX, velZ;    // 走っている速さ（体から見て：x=右、z=前）
    bool    slice;         // スライス系（スライス・スライスロブ・ドロップ）：上から下に切る振り方。バックは片手
    // 見た目（選手ごと）
    float   grace;         // 優雅さ（0〜1）：フォロースルーが高く大きい
    Color   hair, shorts, headband;   // headband.a == 0 ならなし
    Color   skin;          // 肌の色（a == 0 なら標準）
    float   scale;         // 体の大きさ（身長 / 185cm。0 なら 1）
    int     fhStyle;       // フォアの振り方：0 = 普通（反対の肩に巻きつける）、1 = ナダル（頭の上へ振り上げる「投げ縄」）
    float   celebT;        // ポイント後のしぐさの残り時間（0 ならしていない）
    int     celebKind;     // しぐさの種類（CELEB_*）
    float   celebDur;      // しぐさの長さ（秒）
    int     ritBounces;    // 儀式でボールをつく回数（0 ならつかない）
    float   walkT;         // 抗議：審判の方へ歩く時間（その間は歩くだけ、着いてから文句を言う）
    float   faceYaw;       // 抗議：審判の方を向く角度（体から見て。右がプラス）
    float   slouch;        // 背中を丸めてうつむく（0〜1。マレーのポイント間）
    bool    female;        // 女子（スカート）
    int     hairStyle;     // 髪型（HS_*）
    float   beard;         // ひげの濃さ（0 = なし、0.3 = 無精ひげ、0.7 = ひげ）
    int     hat;           // かぶりもの：0 なし、1 キャップ、2 サンバイザー
    Color   eyeCol;        // 目の色（a == 0 なら茶色）
    float   faceH, faceW, jaw, noseK;   // 顔の形：縦長さ・横幅・あごの張り・鼻の長さ（1 が標準。0 なら 1）
    float   bShoulder, bBulk, bArm, bLeg, bWaist;   // 体つき：肩幅・胴の厚み・腕の太さ・脚の太さ・腰回り（1 が標準。0 なら 1）
    Color   hatCol;
    float   smashT;        // ラケットを叩きつけている残り時間（0 ならしていない）
    bool    serveStance;   // サーブの構え（トスの前）：横向きで、左手にボール
    bool    smash;         // 頭上の振りがスマッシュ（ラリー中）。false ならサーブ
    bool    holdBall;      // 左手にボールを持っている
    float   splitT;        // スプリットステップの残り時間
    float   staggerK;      // よろめきの強さ（0〜1、見た目）
    float   staggerSide;   // よろめく向き（体から見て右 +1、左 -1）
    float   broken;        // ラケットの曲がり具合（0〜1）。次のポイントで新しいラケットに替える
    Color   shoe;          // 靴の色（a == 0 なら白）
    int     lookId;        // 見た目の選手（ApplyLook の persona。-1 = 自分＝癖なし）。パーツモデルの色の表を選手ごとに選ぶ
} SwingAnim;

// ---- 定数（ほかのファイルから移したもの） ----
#define MIN_ANGLE  (-15.0f * DEG2RAD)
#define MAX_ANGLE  ( 75.0f * DEG2RAD)
#define SWING_TIME 0.30f   // フォロースルーまでの時間（見た目）
#define SWING_LEAD 0.08f   // 振り出してから当たる点までの見た目の時間（ラケットダウンから当たるまで）
#define LOG_RING 256
#define LOG_HEADER "time_s,mode,ai_level,event,shot,charge,stroke,volley,dive,miss,quality,q_timing,q_dist,q_height," \
                   "angle_deg,dist_m,height_m,timing_offset_ms,best_quality_here,in_kmh,out_kmh,step_in," \
                   "player_x,player_z,player_speed,ball_x,ball_y,ball_z,ball_age_s,first_move_s,charge_start_s,result,assist," \
                   "launch_deg,apex_m,style,court,ball_vy,datetime"
#define AIM_SENS 0.015f   // マウス 1 ピクセルで狙いが動く距離（m）

// ---- 型（ほかのファイルから移したもの） ----
typedef enum { SERVE_FLAT, SERVE_SLICE, SERVE_KICK, SERVE_COUNT } ServeType;

typedef struct {
    const char *name;
    float minKmh, maxKmh;
    float top0, top1, side0, side1, gyro0, gyro1;   // 溜め 0 → 1
    Color color;
} ServeSpec;

typedef struct {
    const char *name;
    float speed;          // 走る速さ（m/s）
    float reaction;       // 相手が打ってから動き出すまで（秒）
    float timingSigmaMs;  // スイングのタイミングのばらつき
    float posErr;         // 立ち位置のずれ（m）
    float aggression;     // 0〜1。強打・コースの厳しさ
    float lineJudge;      // ライン際の球の見極めのあまさ（m）。これより際どいアウトは打ってしまうことがある
    float serve1Kmh;      // ファーストサーブの速さの目安
    float serve2Kmh;      // セカンドサーブの速さの目安（キック）
    float serveSkill;     // サーブの安定感（打点の質に掛ける。低いほどぶれて入りにくい）
    float serveMargin;    // サーブのコースの厳しさ：ラインからどれだけ内側を狙うか（m）。小さいほどライン際
    float serveDepth;     // サーブの深さ：ネットからの距離（m）。サービスラインは 6.4
} AiLevel;

// 選手ごとの癖（AI の強さ EASY/NORMAL/PRO に上乗せする）
typedef struct {
    const char *name;        // スコア表などに出す名前
    const char *shortName;
    bool  lefty;             // 左利き（打ち方も見た目も左右反転）
    bool  oneHanded;         // 片手バックハンド
    float speedAdd;          // 走る速さ（m/s）
    float reactionAdd;       // 反応（秒）。マイナスほど速い
    float timingMul;         // スイングのタイミングのばらつき（小さいほど安定）
    float posErrMul;         // 立ち位置のずれ
    float aggrAdd;           // 強気さ
    float serveAdd;          // サーブの速さ（km/h）
    float serveSkillAdd;     // サーブの安定感
    float serveMarginAdd;    // サーブのコース（マイナスほどライン際）
    float spinMul;           // トップスピンの回転量の倍率
    float backSlice;         // バックハンドでスライスを打つ割合
    float lobPref;           // 相手がネットに出たときにロブを上げる割合
    float dropAdd;           // ドロップショットを打つ割合の上乗せ
    float netRushMul;        // ネットに出る割合の倍率
    float serveVolley;       // ファーストサーブでサーブ＆ボレーする割合（芝では 1.5 倍）
    float toBackhand;        // 相手のバック側を狙う割合
    float returnAggro;       // リターンを深く強く返す度合い（0〜1）
    float volleySkill;       // ボレーのうまさ（0〜1）：当たりの悪さを取り戻す割合
    float risingPref;        // ライジング好み（0〜1）：ベースライン近くで構え、上がり際で打ちにいく
    float sliceEdge;         // スライスのキレ（0〜1）：速く、逆回転が強い（低く滑る）
    float errMul;            // 打球のぶれの大きさ（小さいほどミスしない）
    float clutch;            // 大事なポイントでの強くなり方（0〜1）
    float surfSpeed[3];      // コートごとの得意・不得意（走る速さの上乗せ。タイミングの安定とミスの少なさにも効く）HARD, CLAY, GRASS
    Color shirt;
    bool  female;
} Persona;
#define PERSONA_COUNT 17     // 0 は癖なし（シミュレーション用）、1〜8・15・16 が男子、9〜14 が女子
#define MEN_FIRST     1
#define MEN_LAST      8
#define WOMEN_FIRST   9
#define WOMEN_LAST    14
#define PERSONA_NADAR 3     // ナダル（感情をコントロールできる：ラケットを叩きつけない）
#define PERSONA_MURRAYE 4
int TourPersonaCount(bool women);           // ツアーの選手の数
int TourPersonaAt(bool women, int i);       // ツアーの i 番目の選手
int TourPersonaIndex(bool women, int p);    // 選手がツアーの何番目か（いなければ 0）
#define WOMEN_SHOT_K    0.92f   // 女子：ストロークの速さ
#define WOMEN_SERVE_K   0.88f   //       サーブの速さ
#define WOMEN_SPIN_K    0.88f   //       回転
#define WOMEN_RUN_K     0.95f   //       AI の走る速さ

typedef struct {
    Vector3 pos;          // 足元（ワールド座標）
    Vector3 vel;
    Vector3 standPos;     // 向かっている位置（ワールド座標）
    bool    planned;      // 打つ計画がある
    bool    leaving;      // アウトと判断して見送る
    bool    swung;        // この球にはもう振った（空振りでも振り直さない）
    float   swingAge;     // ボールの age がこの値になったら振る
    float   seeTimer;     // 相手が打ってから反応するまでの残り時間
    Hitter  watching;     // 最後に見た打者（打者が変わったら反応を始める）
    int     level;
    float   downTimer;    // 飛びついて倒れている間は動けない
    float   staggerT, staggerTotal, staggerS;   // よろめき：体勢を立て直すまでの残り時間と全体、崩れ具合
    bool    sliding;      // 滑り込んでいる
    bool    netRush;      // ネットに出ている（出ようとしている）
    float   lastTargetX;  // 最後に打ったコース（AI 座標）。ネットではその側を守る
    bool    planFore;     // フォアで打つ予定
    SwingAnim anim;
    // 最後のショット（HUD 用）
    ShotType lastType;
    float   lastQ, lastKmh;
    bool    lastAttack, lastLapse;   // 最後のショットが決めにいく球か、打ち損じか（記録用）
    bool    lastServe;     // 最後に打ったのがサーブか（表示用）
    int     persona;       // 選手（PERSONAS の番号。0 は癖なし）
    // 追い込まれてラケットを叩きつけると、しばらく強くなる（ジョコビッチ）
    float   rage;          // 0〜1。ゲームが終わるたびに弱まる
    int     smashes;       // この試合で叩きつけた回数（2 回目からはポイントペナルティ）
    int     rageSet;       // 最後に叩きつけたセット（+1。0 はまだ）
    float   planH;         // 打つ予定の打点の高さ（スマッシュの構えを見せるため）
    float   tilt;          // 気持ちが崩れている量（0〜1）。ポイントごとに弱まる
    float retFromX;          // サーブが打たれたときの横の位置（AI の座標）。リターンでどれだけ横へ動かされたかに使う
    float boost;             // 強さの上乗せ（-1〜+1）。隣の強さとの間を補間する（大会のラウンドで使う。ふつうの試合は 0）
} Opponent;
float LevelTableLerp(const float tbl[3], int level, float boost);   // 強さの表（3 つ）を、隣の強さとの間で補間
float TourBoost(int round);   // 大会のラウンドごとの相手の強さの上乗せ

typedef struct {
    int points[2];   // 0=自分, 1=AI
    int games[2];
    int sets[2];
    bool tiebreak;
    int server;      // 0=自分, 1=AI（ゲームの最初のサーバー）
    bool over;
    int nGames;              // ここまでのゲーム数
    int gameWinner[16];      // 各ゲームを取った方
    int gameServer[16];      // 各ゲームのサーバー（取った方と違えばブレーク）
    int setsToWin;           // 何セット取ったら勝ちか（1 / 2 / 3）。0 なら 1
    int nSetsDone;           // 終わったセットの数
    int setScore[5][2];      // 終わったセットのゲーム数（タイブレークだけの試合は、タイブレークの点）
    bool tbOnly;             // タイブレークだけの試合（7 点先取、2 点差）
    int setGames;            // 1 セットのゲーム数（0 は 6）。ショートセットは 4（4-4 でタイブレーク）
} Score;
int LenSets(int len);    // 試合の長さ（メニューの値 0 タイブレーク 1 1 セット 2 3 セットマッチ 3 5 セットマッチ 4 ショートセット）→ 何セット取れば勝ちか
int LenGames(int len);   //   → 1 セットのゲーム数

// 試合の統計（中継のマッチサマリーと同じ項目）。1st サーブの入り・ダブルフォールトは mst から
typedef struct {
    int aces;
    int s1Pts, s1Won;        // 1st サーブで始まったポイント / 取った数
    int s2Pts, s2Won;        // 2nd サーブ（ダブルフォールト含む）
    int bpTotal, bpWon;      // ブレークポイント（レシーバーとして）
    int netPts, netWon;      // ネットに出たポイント（サービスラインより前に入った）
    int unforced;            // アンフォーストエラー（時間も体勢もあったのにミス）
    int winners;             // ウィナー（エース含む）
    int points;              // 取ったポイント
    int shots;               // サーブ以外で打った数
    float speedSum;          // その球速の合計（km/h）
    int rallyTotal, rallyPoints;   // 1 ポイントの打数の合計とポイント数（ms[0] にだけ入れる）
} MatchStats;

typedef struct {
    bool    timingValid;  // タイミングの輪を出せる
    float   tBest;        // 今の立ち位置で一番いい瞬間まで（秒）
    float   qBest;        // そのときの質
    bool    fore, overhead;
    bool    standValid;   // 立つ場所の目印を出せる
    Vector3 stand;        // 立つ場所（地面）
    Vector3 ballAt;       // そのときのボール
} Assist;

// 相手が打った瞬間に一度だけ作る「この球の予定」。毎フレーム作り直さないので目印が跳ねない
#define ASSIST_PATH_MAX 80
typedef struct {
    bool    valid;
    bool    bounceValid;
    Vector3 bounce;                   // 自分のコートで最初に弾む点
    int     nPath;
    Vector3 path[ASSIST_PATH_MAX];    // 弾んだ後の球の通り道
    bool    good[ASSIST_PATH_MAX];    // その点で打ちやすい高さか
    bool    standValid;
    Vector3 stand;                    // 立つ場所（地面）
    Vector3 ballAt;                   // そこで打つときのボール
    bool    fore, overhead;
    float   tContact;                 // 打った瞬間から打点まで（秒）
} AssistPlan;

typedef struct {
    FILE  *f;
    int    shotSerial;
    bool   pending;          // 結果待ちの行（打球がバウンドしたら書き出す）
    int    pendingId;
    bool   pendingServe;
    char   row[1024];
    // 来た球の追跡
    bool   track, swung;
    float  prevAge;
    Hitter prevHitter;
    float  minR, angAtMin, hAtMin, ageAtMin, kmhAtMin;
    float  firstMove, chargeStart;
    ShotResult bounceResult;
    Ball   ring[LOG_RING];   // 来た球の最近の状態（タイミング分析用）
    int    ringN, ringHead;
    // このセッションの集計（Tab で表示）
    int    swings, hits, whiffs, miss[8], shotIn, shotOut, shotNet;
    int    early, late, onTime, posProblem, timingProblem;
    float  sumAbsOffset; int nOffset;
    float  sumQ, sumBestQ;
    int    noSwingIn, noSwingReachable, noSwingOut;
    float  sumFirstMove; int nFirstMove;
    int    serves, servesIn, serveWhiffs;
    int    assist;           // 手がかり表示のレベル
    float  pendingLaunch;    // 結果待ちの打球の打ち出し角（度）
    float  pendingApex;      // 結果待ちの打球の最高点（m）
    float  pendingVy;        // 打った瞬間のボールの上下の速さ（プラス＝上がり際＝ライジング）
    bool   hasVy;
    int    style;            // 難易度（0=REAL 1=CASUAL）
} PlayLog;

typedef enum { APP_TITLE, APP_PLAY, APP_PAUSE, APP_BRACKET, APP_SEASON, APP_PRESS } AppState;

// 大会（グランドスラム）：16 人の勝ち抜き。ent[r][i] はラウンド r の i 番目の出場者（slot の番号）
#define TOUR_SIZE   32       // いちばん大きい組み合わせ（シーズンのグランドスラム・マスターズ）。グランドスラムだけのモードは 16 人
#define TOUR_ROUNDS 5        // いちばん多いラウンドの数（32 人）
#define SLAM_COUNT  4        // 全豪、全仏、ウィンブルドン、全米
typedef struct {
    bool active, women, playerOut, champion;
    int  slam;               // 0 全豪 1 全仏 2 ウィンブルドン 3 全米
    int  surface, setsToWin;
    bool season;             // シーズン：4 大会を続けて回る
    int  seasonTitles;       // シーズンで取った大会の数
    bool seasonWon[SLAM_COUNT];
    int  slot[TOUR_SIZE];    // 出場者の選手番号（-1 = 自分、0 = 予選上がり）
    int  seed[TOUR_SIZE];    // シード（0 = なし）
    int  qual[TOUR_SIZE];    // 予選上がりの名前
    float qstr[TOUR_SIZE];   // 予選上がりの強さ
    int  ent[TOUR_ROUNDS + 1][TOUR_SIZE];        // ラウンドごとの出場者
    int  winner[TOUR_ROUNDS][TOUR_SIZE / 2];     // ラウンドごとの試合の勝者（出場者の番号。-1 = まだ）
    char score[TOUR_ROUNDS][TOUR_SIZE / 2][40];  // 試合のスコア（勝者から見た）
    int  round;              // 今のラウンド（0 = 1 回戦 … rounds-1 = 決勝、rounds = 終わり）
    int  outRound;           // 負けたラウンド
    int  size, rounds;       // 出場人数（8 / 16 / 32）とラウンドの数
    int  event;              // シーズンの大会の番号（-1 = グランドスラムだけのモード）
    int  pool[TOUR_SIZE];    // シーズン：出場者の選手表の番号（-1 = 自分）
    int  qualOpp;            // シーズン：予選の相手（選手表の番号。-1 = 予選なし・済み）
    bool retired;            // 自分がけがで棄権した
    unsigned char qmark[TOUR_SIZE];   // 予選上がり（Q）
    short qualList[3];       // シーズン：予選の相手（1 回戦・決勝）
    int  nQual, qualIdx;     // 予選の試合数・今の予選の試合
    // ファイナル：4 人ずつ 2 組の総当たり（3 試合）→ 各組の上位 2 人で準決勝・決勝
    bool rr;                 // 総当たりの間
    int  nEnt;               // 出場者の数（総当たりの後、本戦の表は 4 人になるので別に持つ）
    signed char grp[8];      // 出場者の組（0 / 1）
    signed char gpos[8];     // 組の中の順番（0〜3）
    int  rrRound;            // 総当たりの何試合目（0〜2。3 = 終わり）
    int  rrW[8], rrL[8];     // 総当たりの勝敗
    signed char rrBeat[8][8];   // rrBeat[a][b] = 1：a が b に勝った
    char rrScore[3][4][24];  // 総当たりのスコア（[試合目][組 0 の 2 試合・組 1 の 2 試合]）
    bool rrOut;              // 自分が総当たりで負けて準決勝に出られなかった
} Tournament;
extern bool gAllWhite;       // ウィンブルドン：みんな白い服
Color PersonaShirt(int persona);   // シャツの色（ウィンブルドンは白）
// リプレイ：1 フレーム分の記録
typedef struct { float dt; Vector3 ball; bool ballOn; Vector3 pPos, aPos; SwingAnim pA, aA; Color aShirt, pShirt; } RFrame;
void RecReset(void);
void RecPush(const RFrame *f);
long RecTotal(void);
int  RecPrepareLast(long start);
const RFrame *RecClip(int *n);
void RecSaveHighlight(long start, const char *caption, float score);
int  HighlightCount(void);
const RFrame *Highlight(int k, int *n, const char **caption);
float HighlightScoreK(int k);
// シーズンの名場面（年末のハイライト映像）
bool KeyPoint(const Score *s);                                      // 見どころ：ブレーク・セット・マッチポイント、タイブレークの終盤
int  QuickSimToKeyPoint(Score *s, float edge, int *trail, int *lead); // 見どころまで自動で進める（進めたポイントの数）
void ReelReset(void);
int  ReelCount(void);
void ReelOffer(const RFrame *f, int n, const char *caption, float score, int ev);
const RFrame *ReelClip(int k, int *n, const char **caption, int *ev);
void ReelSave(const char *path);
void ReelLoad(const char *path);
const char *PhotoDir(void);   // 画像を保存する場所（ピクチャの SweetSpot。ブラウザ版は NULL）
#define REPLAY_VIEWS 4   // リプレイのカメラ：横（中継）、自分の後ろ、ボールを追う、相手の後ろ
Camera3D ReplayCamera(int view, Vector3 ball, Camera3D prev, bool first);
void DrawReplayFrame(const RFrame *f, Camera3D cam);
void DrawReplayAfterimage(const RFrame *fr, int idx, Camera3D cam);
void DrawCourt(void);
void InitBoards(void);              // 奥の壁の看板とスピードメーターを作る（ウィンドウを開いた後に 1 回）
void UpdateSpeedBoard(int kmh);     // スピードメーターの数字（最後のサーブの速さ）

// 試合の記録（matchlog.csv）
void StoreRestore(const char *file);   // 読む前：ブラウザ版なら localStorage からファイルへ戻す（storage.c）
void StorePersist(const char *file);
const char *SaveFile(const char *name);   // セーブの実際の場所（パソコン版はユーザーのフォルダ。storage.c）   // 書いた後：ブラウザ版ならファイルを localStorage へ写す
void MLogOpen(void);
void MLogNewMatch(void);
void MLogShot(int point, int shotNo, bool ai, const char *type, float kmh, float q, bool attack, bool lapse, bool volley, bool ret,
              Vector3 hit, float contactH, Vector3 opp, float oppSpeed);
void MLogLand(const Ball *b);
void MLogPoint(int point, const Score *before, int server, int serveNo, int rally, int winner, const char *endKind, int ender,
               const char *enderType, float enderKmh, float enderQ, float youMinDist, float importance, int persona, int level, int style);
void MLogMatchEnd(const Score *s, int persona, int level, int style);

void TourStart(Tournament *t, bool women, int slam, int setsToWin);
void TourStartSeason(Tournament *t, bool women, int setsToWin);
bool TourNextSlam(Tournament *t);
int  TourOpponent(const Tournament *t);
const char *TourOpponentName(const Tournament *t);
int  TourSlamSurface(int slam);
void TourRecordPlayerMatch(Tournament *t, bool playerWon, const Score *s);
void TourDraw(const Tournament *t, int W, int H, float time);
const char *TourEndMessage(const Tournament *t);   // 大会が終わったときの案内（優勝・負け・次の大会）
void DrawTrophy3D(int slam, bool women, Vector3 base, float spin);   // 実在のトロフィーを参考にした形（base は一番下）
float TrophyHeight(int slam, bool women);
bool  TrophyIsDish(int slam, bool women);
void  DrawEventTrophy(int ev, bool women, Vector3 base, float spin);   // シーズンの大会：大会のモチーフのオブジェ（グランドスラムは上の杯）
float EventTrophyHeight(int ev, bool women);
bool  EventTrophyDish(int ev, bool women);
void TourBeginReveal(const Tournament *t, int fromRound);   // ほかの試合の結果を 1 試合ずつ見せ始める
bool TourRevealActive(void);
void TourRevealSkip(void);
const char *TourName(int slam);
const char *TourRoundName(int round);
const char *TourTitle(const Tournament *t);            // 大会の名前（シーズンの大会・グランドスラム）
const char *TourRoundNameT(const Tournament *t, int round);
float TourBoostT(const Tournament *t);                 // 今のラウンドの相手の強さの上乗せ（決勝がいちばん上）
void TourStartDraw(Tournament *t, bool women, int size, int surface, int setsToWin, const int *poolIdx, const int *persona, int n, int nSeeds, int youAt);
void TourSimRest(Tournament *t);                       // 自分がいない残りの試合をすべて決める
void TourSetupRR(Tournament *t);                       // ファイナル：総当たりの組分け（シード順に 2 組へ）
int  TourEntrantWins(const Tournament *t, int e);      // 出場者が勝った数（ポイント用。総当たりの勝ちも数える）
// ---- シーズン（season.c）：1 年・21 大会。ランキング・予選・疲れ・けが ----
#define SEASON_EVENTS 21
#define SEASON_POOL   100    // ツアーの選手の数（自分・選手たち・架空の選手）。ランキングは 100 位まで
enum { SR_NONE = -9, SR_SKIPPED = -8, SR_INJURED = -7, SR_QUAL = -6, SR_RETIRED = -5, SR_PLAYING = -4, SR_RR = -3, SR_WON = 20, SR_ROUND0 = 0 };
typedef struct { int persona; unsigned char fn, ln; float str[3]; short pts[SEASON_EVENTS]; signed char injUntil; unsigned char age; signed char grow; signed char res[SEASON_EVENTS]; short cT, cS, w1; unsigned char style, nick; } SeasonPlayer;   // style：プレースタイル（ST_*）、nick：異名がついた   // cT・cS・w1：通算の優勝・グランドスラム・1 位で迎えた週（歴代記録）   // res：今年の大会の結果（本戦で勝った数、-1 = 出ていない。ファイナルは 0 総当たり 1 準決勝 2 決勝 3 優勝）   // injUntil：けがで休む最後の週（-1 = けがなし）。age：年齢、grow：伸びしろ（年に何点伸びるかの目安 × 10）
#define SEASON_YEARS 30      // 何年分の記録を持つか
#define SEASON_LEAVERS 8     // 年の変わり目の引退・新人の記事（それぞれ何人まで）
enum { PR_REST, PR_TRAIN, PR_SURFACE, PR_COUNT };   // 大会に出ない週の過ごし方：休む・基礎練習・次のコートの練習
enum { PC_HUMBLE, PC_CONFIDENT, PC_TAUNT, PC_PRAISE, PC_COMPLAIN, PC_SHORT, PC_COUNT };   // 記者会見の答え（勝ち：0〜2、負け：3〜5）
enum { GL_RANK, GL_TITLES, GL_SLAMQF, GL_WINS, GL_CLEAN, GL_REP, GL_COUNT };           // スポンサー・目標の種類
typedef struct {
    bool active, women, finished;
    int  lengthMode;         // 試合の長さ：0 現実、1 1 セット、2 タイブレーク
    int  week;               // 次の大会（0〜20。21 = 終わり）
    int  youPersona;
    int  n;
    SeasonPlayer pl[SEASON_POOL];   // 0 番が自分
    signed char myRes[SEASON_EVENTS];   // 自分の結果（SR_*。0〜4 = そのラウンドで負け）
    short myPts[SEASON_EVENTS];
    float fatigue;           // 0〜100
    int  injuryLeft;         // けが：あと何大会休むか
    int  titles, slams;
    int  aiLevel, style;     // AI の強さ・難しさ（始めるときに決める）
    // キャリアの画面（戦績・ニュース・体調）用
    short champ[SEASON_EVENTS], runner[SEASON_EVENTS], upset[SEASON_EVENTS];   // 優勝・準優勝・早く負けた第 1 シード（選手表の番号、-1 = なし）
    short rankAfter[SEASON_EVENTS];   // その週のあとの自分のランキング
    short injNews[SEASON_EVENTS];     // その週にけがで欠場した上位の選手（ニュース用。-1 = なし）
    bool  injLive;                    // ほかの選手のけがを数えるか（去年の分を作る間は数えない）
    unsigned seed;                    // ニュースの種（同じ週はいつ見ても同じ記事）
    // コートでの態度（大会ごと）と評判（-100〜100。悪い行いで下がり、勝ちと何もない週で少し戻る）
    unsigned char cSmash[SEASON_EVENTS], cSwat[SEASON_EVENTS], cBoo[SEASON_EVENTS], cPen[SEASON_EVENTS], cWalk[SEASON_EVENTS];
    int  rep;
    short repAfter[SEASON_EVENTS];    // その週のあとの評判（ニュース用）
    short rivalOpp[SEASON_EVENTS];    // その週に当たった因縁の相手（-1 = なし）
    signed char rivalWon[SEASON_EVENTS], rivalWhy[SEASON_EVENTS];
    short rankStart;
    int  wins, losses, surfW[3], surfL[3];
    char form[11];           // 最近 10 試合（'W' / 'L'、新しいものが最後）
    int  injuries;
    struct { short w, l; signed char lastEv, lastRound; bool lastWon; char lastScore[24]; } h2h[SEASON_POOL];   // 対戦成績（自分から見た）
    short mOpp[SEASON_EVENTS][8]; signed char mRound[SEASON_EVENTS][8]; unsigned char mWon[SEASON_EVENTS][8], nM[SEASON_EVENTS]; char mScore[SEASON_EVENTS][8][24];   // 本戦の 1 試合ごと（ニュース用）
    short mMyRank[SEASON_EVENTS][8], mOppRank[SEASON_EVENTS][8]; unsigned char mFlow[SEASON_EVENTS][8], mBP[SEASON_EVENTS][8][4], mMP[SEASON_EVENTS][8][2];   // mMP：マッチポイントの数（自分の・相手の）   // mFlow：試合の流れ（1 相手のマッチポイントをしのいだ 2 自分のマッチポイントを逃した 4 大きく離された 8 大きく離した）
    unsigned char mPrevW[SEASON_EVENTS][8], mPrevL[SEASON_EVENTS][8]; signed char mPrevLast[SEASON_EVENTS][8];   // その試合の前の対戦成績（前回：1 勝ち 0 負け -1 初対戦）   // その試合のときの順位（大物食いの記事）
    short giantW[SEASON_EVENTS], giantL[SEASON_EVENTS], giantWr[SEASON_EVENTS], giantLr[SEASON_EVENTS]; signed char giantR[SEASON_EVENTS]; char giantScore[SEASON_EVENTS][24];   // ほかの選手の大物食い（いちばん大きいもの）
    char finalScore[SEASON_EVENTS][24];   // 決勝のスコア（優勝者から見た）
    short qrunP[SEASON_EVENTS]; signed char qrunR[SEASON_EVENTS];   // 予選上がりの快進撃（選手・勝った数）
    bool inEvent;            // 大会の途中でホームに戻っている（組み合わせはセーブに入れて、続きから再開）
    // ---- キャリア（何年も続ける）：年・お金・チーム・スポンサー・記者会見・年ごとの記録 ----
    int  year;               // 0 = 1 年目
    int  money;              // 所持金（ドル）
    int  prize[SEASON_EVENTS], cost[SEASON_EVENTS], income[SEASON_EVENTS];   // その週の賞金・経費・スポンサーの収入
    int  coach;              // 0 なし、1 ツアーコーチ、2 名コーチ
    bool physio;             // トレーナー
    int  practice;           // 休みの週の過ごし方（PR_*）
    signed char prac[SEASON_EVENTS];   // その週にした練習（-1 = 大会に出た）
    unsigned char teamNews[SEASON_EVENTS];   // その週のチームの出来事（1 コーチを雇った 2 名コーチ 4 お金がなくてチームを解散 8 トレーナー）
    float acclim[3];         // コートへの慣れ（0〜1）
    int  sponsor;            // 契約中のスポンサー（-1 = なし）
    signed char offer[3];    // スポンサーの申し出（-1 = なし）
    signed char dealWeek, dealEndWeek, dealEndWhy;   // 契約した週・打ち切られた週（-1 = なし）と理由（1 態度 2 評判）
    signed char dealEnded;   // 打ち切ったスポンサー
    int  goalKind, goalTarget;   // 自分の今年の目標（GL_*）
    signed char press[SEASON_EVENTS][8];   // 記者会見の答え（試合ごと。-1 = なし）
    unsigned char provoked[SEASON_POOL];   // 記者会見で挑発した相手（次に当たると因縁の対決）
    bool awardsSeen;         // 年末の表彰を見た
    int  nYears;             // 終わった年の数
    short yRank[SEASON_YEARS], yTitles[SEASON_YEARS], ySlams[SEASON_YEARS], yWins[SEASON_YEARS], yLosses[SEASON_YEARS];
    int  yPrize[SEASON_YEARS];
    int  cTitles, cSlams, cWins, cLosses, cPrize, bestRank;   // 通算
    char leftName[SEASON_LEAVERS][40]; unsigned char leftAge[SEASON_LEAVERS]; short leftTitles[SEASON_LEAVERS]; int nLeft;   // 去年の終わりに引退した選手（名前は残す）
    short rookie[SEASON_LEAVERS]; int nRookie;   // 今年の新人（選手表の番号）
    int  surfTitles[3];      // コートごとの通算の優勝（このセーブ）
    int  streak, bestStreak; // 本戦の連勝（今・いちばん長い）
    // 同期のライバル・自分の年齢・国・分析担当と作戦・プロテクトランキング・歴代記録
    int  rival;              // 宿命のライバル（同じ年にデビューした選手。選手表の番号、-1 = なし）
    short rivalRankAfter[SEASON_EVENTS];
    int  youAge;             // 自分の年齢（20 歳から。30 を越えると疲れやすくなる）
    int  nation;             // 自分の国（NATION_*）。地元の大会は観客が味方
    bool analyst;            // 分析担当（試合前に相手の特徴がわかり、作戦が効く）
    int  plan;               // 作戦（0 いつも通り 1 弱点を突く 2 守り重視 3 攻撃重視）
    int  protRank, protLeft, returnWeek;   // プロテクトランキング（長いけがの前の順位・あと何大会使えるか）・復帰した週
    unsigned careerId;       // このキャリアの番号（殿堂・偉人で自分を見分ける）
    unsigned char recNews[SEASON_EVENTS]; short recVal[SEASON_EVENTS];   // recVal：記録の値 × 16 ＋ あといくつ   // 歴代記録の記事（1 優勝の記録に迫る 2 GS に迫る 3 優勝の記録を破る 4 GS の記録を破る）
    bool retired;            // 引退した（引退の画面）
    short aiNick[SEASON_EVENTS], aiFirst[SEASON_EVENTS], finalPair[SEASON_EVENTS];   // その週に異名がついた選手・初優勝した選手・決勝で再戦したライバルの組（-1 = なし）
    struct { short a, b; unsigned char meet, aw; } fpair[32]; int nfp;                 // AI 選手どうしの決勝の対戦（何度目か・a の勝ち）
    bool quickPlay;          // 見どころだけプレイ（ブレーク・セット・マッチポイントとタイブレークの終盤だけ自分で打つ）
    short yNo1;              // 去年の年末 1 位（選手表の番号、-1 = なし）
    char  yNo1Name[40];
} Season;
extern Season gSeason;
extern float gFatigueK;      // 今の試合の疲れの効き（0〜1）
void SeasonNew(bool women, int lengthMode, int aiLevel, int style);
float TourOpponentBoost(const Tournament *t);   // シーズン：相手の実力で強さを上乗せ（ラウンドの差は小さく）
bool SeasonLoad(void);
void SeasonSave(void);
bool SeasonSaveExists(void);
void SeasonDelete(void);
const char *SeasonPlayerName(int pi);
float SeasonPlayerStr(int pi, int surface);
int  SeasonPlayerPersona(int pi);
const char *SeasonEventName(int ev);
const char *SeasonEventCourt(int ev);
const char *SeasonEventPlace(int ev);
int  SeasonEventTier(int ev);
int  SeasonEventSurface(int ev);
int  SeasonSetsToWin(int ev);
int  SeasonPointsForResult(const Tournament *t);
int  SeasonEntryStatus(int ev);
bool SeasonEnter(Tournament *t);
void SeasonSkip(void);
void SeasonFinishEvent(Tournament *t);
void SeasonAfterMatch(bool won, int pointsPlayed, int ev);
float SeasonFatigueK(void);
bool SeasonInjuryRoll(void);
void SeasonInjured(void);
enum { CD_SMASH, CD_SWAT, CD_BOO, CD_PENALTY, CD_WALKOFF };
void SeasonConduct(int what);          // シーズンの試合の中の行い（ラケット破壊・球を観客席へ・ブーイング・ペナルティ・途中で棄権）
const char *SeasonRepName(int rep);
// 因縁：前回の決勝・準決勝で負けた、何度も当たっている、あなたを批判した、など。0 = 因縁なし
enum { RV_NONE, RV_REVENGE, RV_MANY, RV_CRITIC, RV_FINAL, RV_TAUNT, RV_DESTINY };
int  SeasonRivalWhy(int opp);
float SeasonCrowdFill(const Tournament *t, int *attendance);   // 観客の入り（0〜1）と人数
const char *SeasonLatestMatchHeadline(void);   // 直前の試合の記事の見出し（なければ空）
void SeasonOpenNews(void);
const char *SeasonPreMatchLine(int opp, int round, bool rr);
int SeasonPredPct(int opp);   // 次の相手に勝つ予想（%）   // 組み合わせ表：次の試合の予想勝率と対戦成績
const char *SeasonRivalText(int opp);            // 因縁の説明（なければ空）
void SeasonRecordRival(int opp, bool won, int why);
int  SeasonScreen(int W, int H, float time);
void SeasonSetTab(int t);
#define SEASON_SLOTS 3
void SeasonSetSlot(int slot);
int  SeasonGetSlot(void);
int  SeasonSlotInfo(int slot, char *info, int n);
void SeasonLeave(void);
void SeasonStoreTour(const Tournament *t);   // 大会の途中でホームへ：組み合わせを取っておく（セーブにも入る）
bool SeasonRestoreTour(Tournament *t);       // 取っておいた大会の続き
extern bool gSeasonOwnsCustom;
bool SeasonCourtColors(int ev, Color *in, Color *out);   // 大会ごとのハードコートの色（なければ false）
const char *SeasonEventCity(int ev);                     // 街の名前（コートに描く）
extern int gCourtEvent;
Color CourtColorIn(void); Color CourtColorOut(void); void CourtPrepare(void);
void SeasonSetSub(int t, int sub);
Rectangle SeasonMenuRowRect(int i, int n);                 // すべての設定（ハブの見た目）：項目の場所
void SeasonMenuBackdrop(int W, int H, const char *title, const char *sub);
void SeasonMenuRow(int i, int n, const char *label, const char *value, bool sel, bool action);
void HubRowScreen(Rectangle r, int i, const char *label, const char *value, bool sel, bool action, float bgA, bool big);
void HubPanelScreen(Rectangle r, const char *title, const char *sub, bool center);
void HubTitleLogo(int x, int y, int sizePx, const char *tag);
int  SeasonRank(int pi);
int  SeasonYou(void);
int  SeasonTotal(int pi);
float TourPersonaStrength(int p, int surf);
int  TourOpponentPool(const Tournament *t);              // 今の相手の選手表の番号（-1 = なし）
void TourScoreText(const Score *s, int a, char *out, int n);
void SeasonRecordH2H(int opp, bool won, int ev, int round, const char *score);
const char *SeasonH2HText(int opp);                       // 「対戦成績 2 勝 1 敗」（初対戦なら空）
// キャリア（何年も続ける・お金・チーム・スポンサー・記者会見・表彰・実績）
void SeasonNextYear(void);                                // 年末：次の年へ（年齢・引退・新人・持ち越し）
float SeasonPrepBonus(int surface);                       // コーチ・コートの慣れ：相手の上乗せを減らす分
const char *SeasonStakeText(const Tournament *t, bool matchPoint);   // この試合に勝つと何が起きるか（なければ空）
bool SeasonPressDue(const Tournament *t, bool won, bool retired);    // 試合の後に記者会見をするか
void SeasonPressBegin(int opp, bool won, int nextOpp, int ev, int round);
int  SeasonPressScreen(int W, int H, float time);         // 記者会見：答えを選んだら 1（それまで 0）
void SeasonCheckAchievements(void);                       // 実績（セーブをまたいで残る）
const char *SeasonPracticeName(int pr);
const char *SeasonGoalText(int kind, int target);
const char *SeasonSponsorName(int i);
const char *SeasonAchToast(void);
bool SeasonAcceptOffer(int k);
void SeasonSetCoach(int c);
void SeasonSetPhysio(bool on);
void SeasonSetPractice(int pr);
int  SeasonProjRank(int ev, int wins);
int  SeasonProjRankPts(int ev, int pts);
void SeasonPressAnswer(int choice);
void SeasonOpenProfile(int pi);   // 選手のページを開く
// gif.c：リプレイを GIF に
bool GifBegin(const char *path, int w, int h);
void GifFrame(Image img, int delayCs);
bool GifEnd(void);
bool GifRecording(void);
void GifDownload(const char *path);
int LoadingHintCount(void);
const char *LoadingHint(int i);
const char *VersionLabel(void);   // 小さな版の表示「v0.10.0  80da68d 12/03」（版・コミット・ビルドした日）
enum { PS_NONE, PS_BIGSERVE, PS_BASELINE, PS_COUNTER, PS_ALLROUND, PS_NET, PS_COUNT };   // プレースタイル
const char *SeasonStyleName(int st);
const char *SeasonNickname(int pi);   // 異名（なければ空）
void SeasonOppIntroDraw(const Tournament *t, float left, float tm);   // 相手の紹介（試合の前）
// 偉人とのエキシビション（歴代記録のページから）
extern int gExhibGreat;               // 選んだ偉人（gCareer.greats の番号、-1 = なし）
bool SeasonExhibitionSetup(int *persona, int *lookSeed, char *name, int nameCap, float *boost, int *setsToWin, int *surface);
void SeasonExhibitionResult(bool won, const char *score);
float SeasonPointEdge(const Tournament *t);   // 見どころだけプレイ：自動で進めるポイントでの自分の上乗せ（-0.1〜0.1）
void SeasonReelSave(void);                   // 名場面をこのセーブのファイルに
void SeasonRequestCard(int kind);
extern int gSeasonNewNation;     // 新しいシーズンの自分の国（メニューで選ぶ）
#define NATION_COUNT 12
const char *SeasonNationName(int n);
bool SeasonIsHome(int ev);       // 自分の国の大会か
float SeasonMatchMods(const Tournament *t, float *errMul);   // 作戦・地元：相手の上乗せから引く分と、自分のミスの倍率
void SeasonBracketExtras(const Tournament *t, int W, int y);  // 組み合わせ表：分析担当の報告と作戦（1〜4 で選ぶ）
extern float gPlanErrMul;        // 作戦による自分のミスの倍率（シーズンの試合だけ）
void SeasonSetMatchFlow(int trail, int lead, int myMP, int oppMP);
void SeasonSetMatchBP(int my, int myWon, int opp, int oppWon);   // 次に記録する試合のブレークポイント（自分の数・取った数、相手の数・取った数）   // 次に記録する試合の流れ（離された・離した最大の差、マッチポイントの数）

typedef enum { MODE_MATCH, MODE_RALLY, MODE_RETURN, MODE_SERVE, MODE_COUNT } PracticeMode;

typedef enum { SV_READY, SV_TOSS, SV_FLIGHT, SV_WAIT } ServeState;

typedef enum { PH_SERVE, PH_PLAY, PH_BETWEEN, PH_POINT_OVER } MatchPhase;

// ---- 表とグローバル変数 ----
extern SurfaceType gSurface;
extern bool gCasual;
extern bool gCrouch;
extern bool  gLefty;     // AI の打球を評価している間だけ、左利きなら true
extern float gSpinMul;
extern float gSliceEdge;
extern float gErrMul;
extern float gRiseSkill;
extern float gRunBack;   // 打つ人がネットから離れる向きに走っている速さ（m/s）。股抜き（トゥイーナー）の判定に使う。打つ直前に入れて、打ったら 0 に戻す
// 自分が使う選手（0 = 自分＝癖なし）。選手の癖（足、回転、ミス、サーブ、身長、利き手、声、見た目）が自分にも効く
extern int   gYouPersona;
extern char  gPlayerName[16];        // 設定で入れた自分の名前（癖なしの選手のときに出す）
extern char  gOppName[24];           // 相手の名前（表示用。main が毎フレーム入れる）
const char *YouName(void);           // 自分の表示名：使っている選手の名前、癖なしなら入れた名前
extern float gYouRage;       // 自分がラケットを叩きつけて「燃えた」量（0〜1）。走る・打つ・サーブが少し強くなり、ミスも増える。ポイントごとに弱まる
#define YOU_RAGE_DECAY   0.60f   // 1 ポイントごとに燃えた量がこの割合に弱まる（3〜4 ポイントで元に戻る）
#define YOU_RAGE_POWER   0.08f   //   打つ強さの上乗せ（割合）
#define YOU_RAGE_SERVE   8.0f    //   サーブの速さの上乗せ（km/h）
#define YOU_RAGE_ERR     0.35f   //   ミス（打球のぶれ）の増え方
#define SMASH_PENALTY_FROM 3     // ラケットの叩きつけは、この回数目からポイントペナルティ（それまでは警告だけ）
extern float gServeAdd;      // サーブの速さの上乗せ（km/h）。自分のサーブだけ（AI のサーブは打つ前に 0 にする）
extern float gServeErrMul;   // サーブのぶれの倍率
extern float gServeSpeedK;   // 速いサーブのぶれの効き（自分 1。AI は安定感とコースの厳しさを別に決めているので小さく）
void  ApplyHumanTraits(void);        // 打球の補正値を、自分（の選手）の値にする（AI が打った後に戻すのにも使う）
void  RestoreHumanContact(void);     // 当たりの評価に使う値（タイミング・リーチ・身長）だけ戻す
float PlayerRunSpeed(void);          // 自分の走る速さ（m/s）
float HumanServeHeightK(void);       // 自分のサーブの打点の高さの倍率（背が高いほど高い）
extern bool  gWomen;
extern float gTimingTolMul;
extern float gReachAdd;       // 届く範囲の上乗せ（m）。背の高い選手ほど長い（AI が打つ間だけ）
float PersonaHeight(int persona);   // 選手の身長（cm）。-1 は人間（男子 185、女子 175）
float HeightDelta(int persona);     // ツアーの標準（男子 185、女子 175）との差（cm）。人間は 0
extern float gHeightDelta;          // 打っている選手の身長の差（cm）：高いほど低い球が打ちにくく、高い球が打ちやすい
#define HEIGHT_SPEED_PER_CM  0.0035f   // 身長 1cm 高いと、走る速さがこの割合だけ落ちる（低いと速い）
#define HEIGHT_REACT_PER_CM  0.0012f   //   反応がこの秒数だけ遅れる
#define HEIGHT_BALL_PER_CM   0.0045f   //   球がこの m だけ低く感じる（背が高いと低い球がつらい、高い球は楽）
#define REACH_PER_CM  0.0045f   // 身長 1cm あたりの届く範囲の違い（m）   // タイミングの許容幅の倍率（人間 HUMAN_TIMING_TOL、AI が打つ間だけ 1）      // 女子の試合（球速・回転が少し遅い）
extern bool  gHumanShot;       // 人間（自分）の打球を作っている間だけ true（横アウトの補正に使う）          // AI の打球を作っている間だけ、ぶれの倍率
extern float gPointImportance; // 今のポイントの大事さ（0：普通、0.5：30-30・デュース・タイブレーク、1：ブレーク／セット／マッチポイント） // AI の打球を作っている間だけ、スライスのキレ（0〜1）   // AI の打球を作っている間だけ、トップスピンの回転量の倍率
extern const Persona PERSONAS[PERSONA_COUNT];
// 自分の選手（選手作成）：使う選手が 0（自分の選手）のとき、PERSONAS[0] の代わりにこれを使う（data.c）
#define CP_STATS 6          // 能力：サーブ・強打・足と守備・安定・ネット・勝負強さ（能力のグラフと同じ並び）
#define CP_LV_MIN 1
#define CP_LV_MAX 10
#define CP_POINTS 30        // 配れる点数の合計（全部 5 で 30）
enum { CP_TYPE_BASE, CP_TYPE_TOP, CP_TYPE_SLICE, CP_TYPE_RISE, CP_TYPE_NET, CP_TYPE_COUNT };   // 型：ベースライン・トップスピン・スライス・ライジング・ネット
enum { CPL_SKIN, CPL_HAIR, CPL_SHIRT, CPL_SHORTS, CPL_SHOES, CPL_COUNT };   // 見た目（色）の項目
typedef struct { int lv[CP_STATS]; int heightCm; int type; bool lefty, oneHanded; int look[CPL_COUNT]; int xp, bonus; } CustomPlayer;   // xp・bonus：育成（シーズンの試合で増える能力の点数）
int  CpPointsMax(void);   // 割り振れる点数（30 ＋ 育成の分。最大 45）
void CustomAddXp(int xp);
int CustomLookCount(int item);
Color CustomLookColor(int item);
Color YouShirt(void);   // 自分のシャツの色
extern int gOppLookSeed;   // 架空の相手の見た目の種（名前から。-1 = 使わない）
Color OppShirtFor(int seed);
int  NameSeed(const char *s);   // a == 0 なら標準
const char *CustomLookName(int item);
extern CustomPlayer gCustom;
extern Persona gCustomPersona;     // gCustom から作った癖（CustomRebuild）
void CustomRebuild(void);
void CustomLoad(void);
void CustomSave(void);
int  CustomPointsUsed(void);
float YouPowerMul(void);           // 強打：自分の打球の速さの倍率
const Persona *YouPersonaP(void);  // 自分の選手の癖（使う選手が 0 なら自分の選手）
extern const float RAGE_SMASH[PERSONA_COUNT];
// ポイント後のしぐさ：取ったとき（大事なポイント・長いラリー）と、落としたとき
//   big：大事なポイント・長いラリー・ウィナー、set：セットを取った、match：試合に勝った、lose：落とした。0 はなし。毎回この中から選ぶ
typedef struct { int big[3], set[2], match[2], lose[4]; float winChance, loseChance; } CelebStyle;
float CelebDuration(int kind);
extern const CelebStyle CELEB_STYLE[PERSONA_COUNT];   // 追い込まれたときにラケットを叩きつける確率
AiLevel EffLevel(const Opponent *ai);   // 自分の打球を評価している間だけ、しゃがんでいれば true
extern const Surface SURFACES[SURF_COUNT];
extern const char *STYLE_NAMES[STYLE_COUNT];
extern const ShotSpec SHOTS[SHOT_COUNT];
extern const ServeSpec SERVES[SERVE_COUNT];
extern const AiLevel AI_LEVELS[3];

// ---- 関数 ----
float NetHeightAt(float x);
float Clamp01(float v);
float RandNormal(void);
float RandRange(float a, float b);
void JudgeFirstBounce(Ball *b);
Vector3 AirAccel(Vector3 vel, Vector3 spin);
void Bounce(Ball *b);
void StepBall(Ball *b, float dt);
Ball MakeShot(Vector3 from, Vector3 dirFlat, float speed, float angle, float rpm);
bool BodyShotHit(const Ball *a, const Ball *b, Vector3 feet, float r, float yLo, float yHi, Vector3 *at);   // 1 ステップ（a → b）の球が体に当たったか
float BodyTop(int persona, float crouch);   // 体の円柱の上端（m）：身長。しゃがむと低い
typedef struct { int frames, limbs, stretched, wristFold, twisted, legStretch; float maxStretch, maxTwist, maxLeg; int armHist[4]; } PoseStats;   // 確かめる用：体の破綻の数
extern PoseStats gPoseStats;
Vector3 LungeRootWorld(Vector3 pos, bool facingNegZ, const SwingAnim *a);   // 伸びきったときの腰の位置（ネットタッチの判定）
float PredictLandingDist(Vector3 from, Vector3 dirFlat, float speed, float angle, float rpm);
float PredictNetClearance(Vector3 from, Vector3 dirFlat, float speed, float angle, float rpm);
float SolveLaunchAngle(Vector3 from, Vector3 dirFlat, float dist, float speed, float rpm, bool high);
float SolveSpeed(Vector3 from, Vector3 dirFlat, float dist, float angle, float rpm);
Ball AimedShot(Vector3 from, Vector3 target, float kmh, float rpm, bool high, float *outAngle);
float HeightErr(const ShotSpec *sp, float y, float inKmh);
float HeightTolScale(float inKmh);
Contact EvaluateContact(Vector3 player, const Ball *ball, ShotType type, float charge, float moveToward, float reachBonus);
Ball PlayerShot(const Contact *c, Vector3 ballPos, Vector3 target, ShotType type, float charge, float *outKmh, float *outRpm, float *outAngle);
Vector3 SpinVector(Vector3 dirFlat, float top, float side, float gyro);
Ball MakeServeBall(Vector3 from, Vector3 dirFlat, float speed, float pitch, Vector3 spinRpm);
Ball FlyToFirstBounce(Ball b);
void SolveServe(Vector3 from, Vector3 target, float speed, Vector3 spinRpm, Vector3 *outDir, float *outPitch);
void ServiceBox(float serverX, int side, float *x0, float *x1);
Ball HitServe(Vector3 contact, Vector3 target, ServeType type, float charge, float q, float x0, float x1, float *outKmh);
Ball MachineFeed(bool pro);
void LineAlongX(float z, float x0, float x1);
void LineAlongZ(float x, float z0, float z1);
void DrawCourt(void);
Vector3 TwoBone(Vector3 root, Vector3 end, float l1, float l2, Vector3 hint);
Vector3 LocalToWorld(Vector3 base, bool facingNegZ, Vector3 l);
float EaseOut(float u);
Vector3 RacketLocal(const SwingAnim *a, int *strokeOut, Vector3 *tangent);
void DrawRacketHead(Vector3 center, Vector3 normal, Color frame);
void DrawStadium(Vector3 camPos, Vector3 ballPos, float excite, float time, Vector3 callPos, float callT);
extern float gCrowdFill;   // 観客の入り（0〜1）
void DrawRacket(Vector3 hand, Vector3 dir, Vector3 normal, Color frame);
float Smooth01(float x);
float StaggerAmount(const Contact *c, float lateralSpeed);   // 打った後の体勢の崩れ（0〜1）
float StaggerSpeedMul(float t, float total);                 // よろめいている間の走る速さの割合   // 0〜1 をなめらかに（3x²−2x³）
Vector3 RacketPose(const SwingAnim *a, int *strokeOut, Vector3 *normal, Vector3 *hand, Vector3 *dir, bool *hasHand);
// 選手の見た目（髪、ショーツ、ヘッドバンド、優雅さ）を anim に入れる。persona < 0 は人間
void ApplyLook(SwingAnim *a, int persona);
void DrawFigure(Vector3 pos, bool facingNegZ, Color shirt, const SwingAnim *a, float speed);
// 体のモデル（Blender で作った models/player.glb。試作）：コードが計算した関節の位置で曲げて描く（body_model.c）
extern int  gBodyModel;   // 設定：選手の体の描き方（初めは 2）。0 = 図形（今まで）、1 = パーツモデル（models/player.glb）、2 = スキニング（models/players/pNN.glb。tools/make_skinned_players.py）。モデルが読めなければ図形
extern bool gModelOutline;   // 設定：パーツモデルに輪郭線（背面法）を付ける
enum { BJ_PELVIS, BJ_WAIST, BJ_CHEST, BJ_NECK, BJ_HEAD, BJ_HEADTOP,
       BJ_SH_R, BJ_EL_R, BJ_HD_R, BJ_TIP_R, BJ_SH_L, BJ_EL_L, BJ_HD_L, BJ_TIP_L,
       BJ_HIP_R, BJ_KN_R, BJ_AN_R, BJ_TOE_R, BJ_HIP_L, BJ_KN_L, BJ_AN_L, BJ_TOE_L, BJ_HEADBASE,
       BJ_SPINE, BJ_CLAV, BJ_BALL_R, BJ_BALL_L, BJ_TOETIP_R, BJ_TOETIP_L, BJ_COUNT };
// 骨のねじれの基準の向き（スキニングのモデル）：腰の前・背骨の下と中ほどの前・胸の前・顔の前・腕（肘が曲がる側＝-pole）・上・後ろ
enum { BREF_HIPF, BREF_SP1, BREF_SP2, BREF_CHESTF, BREF_FACEF, BREF_ARM_R, BREF_ARM_L, BREF_UP, BREF_BACK, BREF_COUNT };
enum { BR_SKIN, BR_SHIRT, BR_SHORTS, BR_SOCKS, BR_SHOES, BR_SOLE, BR_HAIR, BR_ACCENT, BR_WRIST, BR_EYE, BR_COUNT };
typedef struct {
    Vector3 j[BJ_COUNT];   // 関節（体の座標：x 右・y 上・z 前、身長 1 の単位。右利きで計算したもの）
    Vector3 side[5];       // 骨の横向きの基準：0 腰の線 1 肩の線 2 顔の右 3 右足のつま先の右 4 左足の
    Vector3 fwd;           // 体の前（横の基準が使えないとき）
    Vector3 ref[BREF_COUNT];   // スキニングのモデルの骨のねじれの基準
    Color col[BR_COUNT];
    float thickArm, thickLeg, thickBody;
    Vector3 pos; bool facingNegZ; float mx, sc;   // 世界への置き方（render.c の W と同じ）
    int lookId;            // 選手（色の表のファイルを選ぶ。-1 = 自分＝癖なし）
    int hairStyle;         // 髪型（HS_*。パーツモデルの髪型の候補を選ぶ）
    bool female;
    Color eyeCol;          // 瞳の色（顔の絵の瞳をこの色にする）
    float beard;           // ひげ（0 なし、0.15〜 剃り跡、0.4〜 ひげ）
} BodyPose;
bool BodyModelReady(void);              // モデルを読む（初めの 1 回だけ）。読めたか
void DrawBodyModel(const BodyPose *bp);
void BodyFrame(Vector3 h, Vector3 t, Vector3 side, Vector3 alt, float m[3][3], float *len);   // 骨の向き（Y = 頭→しっぽ、X = 横の基準、Z = X×Y）
bool PartsModelReady(void);             // パーツモデル（models/player.glb）を読む。読めたか
void DrawPartsModel(const BodyPose *bp);
bool LitOutlinePass(void);              // 輪郭線の回か（render.c）
void LitGetParams(Vector3 *L, float *amb, float *diff, float *outlineW, Color *outlineCol);
const Color *PartsPaletteFor(const BodyPose *bp);   // 選手ごとの色の表（256 マス。parts_model.c）
Texture2D PartsFaceTex(const BodyPose *bp);          // 選手ごとの顔の絵（瞳の色・ひげ入り）
Texture2D PartsFaceTexIn(const BodyPose *bp, const char *dir);   // 同じ。顔の絵のフォルダを指定（なければ models/faces）
void PartsApplyLook(BodyPose *bp);                   // models/players.txt の色（肌・瞳・髪）を入れる
const char *ResultText(ShotResult r);
const char *MissText(MissReason m);
Color QualityColor(float q);
Vector3 Rot180(Vector3 v);
Ball RotBall(Ball b);
float TravelTime(float d, float v0, float vmax, float a, float b);
Vector3 Accelerate(Vector3 vel, Vector3 want, float a, float b, float dt);
Vector3 MoveToward(Vector3 *pos, Vector3 vel, Vector3 target, float vmax, float dt);
Ball FlipSides(Ball b);
Vector3 AiHome(void);
Vector3 AiNetPos(const Opponent *ai);
Vector3 ReturnPos(bool deuce, bool second);
Vector3 HumanReturnPos(bool deuce, bool second);
Vector3 ReturnPosVs(bool deuce, bool second, float serverX);   // サーバーの立ち位置に合わせたレシーブ位置
void AiPlan(Opponent *ai, const Ball *worldBall);
ShotType AiChooseShot(const Opponent *ai, const Contact *c, Vector3 playerAi, Vector3 meAi, float *charge, Vector3 *target);
bool AiSwing(Opponent *ai, Ball *ball, Vector3 player);
Ball AiServeUnderarm(Opponent *ai, bool deuce);   // アンダーサーブ（キルギオス）
Ball AiServe(Opponent *ai, bool deuce, bool first);
void AiUpdate(Opponent *ai, const Ball *ball, float dt);
const char *PointName(int p);
int CurrentServer(const Score *s);
bool DeuceCourt(const Score *s);
void AwardPoint(Score *s, int w);
const char *ScoreText(const Score *s);
const char *PointLabel(const Score *s, int k);
Assist ComputeAssist(Vector3 player, Vector3 playerVel, const Ball *ball, ShotType type, float charge);
AssistPlan PlanAssist(Vector3 player, Vector3 playerVel, const Ball *ball, ShotType type);
void LogOpen(PlayLog *L);
const char *LogStamp(void);   // 今の日付と時刻（記録用）
void LogFlush(PlayLog *L, const char *result);
void LogTimingAnalysis(const PlayLog *L, Vector3 player, const Ball *pre, ShotType type, float charge, float *bestQ, float *offsetMs);
const char *StrokeName(const Contact *c);
const char *MissName(MissReason m);
void LogTrackIncoming(PlayLog *L, const Ball *ball, Vector3 player, Vector3 playerVel, bool charging, const char *mode, const char *level);
void LogRecordBall(PlayLog *L, const Ball *ball);
Vector3 EffectiveAim(ShotType t, float playerZ, float aimX, float aimDepth, PlayStyle style);
bool IsSliceShot(ShotType t);
Vector3 AimFromHold(ShotType t, float playerZ, float aimX, float hold, PlayStyle style);
float ServeDepthFromTime(float t);
void DisableIme(void *hwnd);   // platform_ime.c（Windows で日本語入力を切る）
int SystemLangIsJapanese(void); // platform_ime.c：パソコン・ブラウザの言語が日本語か（初めての起動の言語）

// ---- プレイヤー（自分。将来は 2 人目も） ----
// 入力の種類（溜めを始めた入力を覚えて、その入力が離されたら振る）
typedef enum { SRC_NONE, SRC_KEY_L, SRC_KEY_J, SRC_KEY_K, SRC_MOUSE_L, SRC_MOUSE_R, SRC_COUNT } InputSource;

// 簡単モードや「ラケットが合わせにいく」ときの、待っているスイング
typedef struct {
    bool active; ShotType type; Vector3 target; float charge; float age; float releaseAge; float penalty;
} QueuedSwing;

typedef struct {
    Vector3 pos, vel;          // 足元の位置と速度
    SwingAnim anim;            // 見た目（体とラケット）
    float downT;               // 飛びついて倒れている残り時間
    float recoverT;            // 踏み込みで体勢が崩れている残り時間（動きが遅い）
    float staggerT, staggerTotal;   // よろめき
    bool  sliding;             // 滑り込んでいる
    float aimX, aimDepth;      // 狙い
    float aimSlide;            // マウスを左右に振った量（これで狙いの位置を選ぶ）
    int   chargingShot;        // 溜めている球種（-1：溜めていない）
    int   chargingServe;       // 溜めているサーブ（-1：溜めていない）
    float charge;              // 強さ（0〜1）
    float hold;                // 押している長さ（CHARGE_TIME で 1、HOLD_MAX まで）。深さを決める
    float serveT;              // トスを上げてからの時間（秒）。サーブの深さを決める
    InputSource chargeSrc;     // 何で溜め始めたか
    QueuedSwing swingQ;
    // 最後のショット（画面表示用）
    bool  hasLast;
    Contact lastContact;
    ShotType lastType;
    float lastKmh, lastRpm, lastAngle;
    Vector3 lastContactPos, lastIdealPos;
    Vector3 lastAimTarget;     // 最後に狙った場所（落ちた場所と比べて表示する）
    // サーブ
    ServeState sv;
    Vector2 tossOffset;
    ServeType lastServeType;
    float lastServeKmh, lastServeH, lastServeQ;
} Player;

Player NewPlayer(Vector3 pos);

// 1 フレーム分のプレイヤーの操作。キーボード＋マウスでも、ゲームパッドでも、この形にそろえる
typedef struct {
    Vector2 move;               // 移動。x=右、y=前（相手コートの方）。長さ 0〜1
    Vector2 aim;                // 狙いの移動（m）。x=右、y=深く
    int  shot;                  // 押された球種（-1：なし）。Shift や Ctrl などの組み合わせは決定済み
    int  serve;                 // 押されたサーブ（-1：なし）
    InputSource source;         // 押した入力（離されたら振る）
    bool released[SRC_COUNT];   // 離された入力
    bool crouch;                // しゃがむ（Q を押している間）
    int  releaseShot, releaseServe;   // スマホの払う操作：離したときに決まった球種・サーブ（-1 = 押したときのまま）
    bool autoAim;               // スマホの払う操作：押した瞬間に、相手のいない方へ狙いを置く
} PlayerInput;
extern int gTouchSwipe;
bool TouchSwipePreview(int *shot, int *serve);   // 払う操作で押している間の、今の払い方の球種         // スマホの操作：1 = 払う（右半分の 1 つの面）、0 = ボタン（前の操作）

void ReadKeyboardMouse(PlayerInput *in, bool mouseActive, bool skipMouseDelta, float aimSens, float dt);
// キーの割り当て（設定で変えられる）
typedef enum { ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT, ACT_AIM_L, ACT_AIM_R, ACT_AIM_DEEP, ACT_AIM_SHORT,
               ACT_TOP, ACT_SLICE, ACT_FLAT, ACT_LOB, ACT_DROP, ACT_CLICK_FLAT, ACT_CROUCH, ACT_SMASH, ACT_REPLAY, ACT_MUTE,
               ACT_TAUNT, ACT_SWAT, ACT_COMEON, ACT_COUNT } KeyAction;
extern int gKeys[ACT_COUNT];
void KeysReset(void);
const char *ActionId(int a);
const char *ActionName(int a);
const char *KeyName(int k);
bool KeyReserved(int k);
void KeyAssign(int a, int k);
bool ActDown(int a);
bool ActPressed(int a);

// スマホ版（make mobile）：画面を触る操作（touch.c）
enum { TB_TOP, TB_SLICE, TB_FLAT, TB_LOB, TB_DROP, TOUCH_BTN_COUNT, TB_PAUSE = TOUCH_BTN_COUNT };
void ReadTouch(PlayerInput *in, float aimSens);
bool TouchStickActive(void);
bool TouchPauseTapped(void);
bool TouchUnderSwipe(void);   // スライスのボタンを下へ払って離した（スマホのアンダーサーブ）
void DrawTouchControls(bool serving, bool pauseOnly);
void TouchButtonRect(int b, Vector2 *c, float *r);
#ifdef MOBILE_BUILD
#define MOBILE_ONLY 1
#define MOBILE_AUTORUN 0   // スマホ版：スティックを触っていないとき、球の所へ自動で走るか（0 = 走らない。左手のスティックで動く）
#elif defined(WEB_AUTO)
// ブラウザの体験版（make web-demo）：開いた端末で切り替える。指で触る画面（スマホ・タブレット）ならスマホ版、マウスなら PC 版の操作（main.c で決める）
extern int gMobileUI;
#define MOBILE_ONLY gMobileUI
#define MOBILE_AUTORUN 0
#else
#define MOBILE_ONLY 0
#define MOBILE_AUTORUN 0
#endif
// 画面の大きさの決め方：スマホ版と体験版は、高さ 720 のまま横幅をページの縦横の比に合わせ、ページの方で縮めて出す（shell_mobile.html）
#if defined(MOBILE_BUILD) || defined(WEB_AUTO)
#define WEB_FIT720 1
#else
#define WEB_FIT720 0
#endif
// 体験版（make web）：勝利の証明コード（demo.c）
void DemoMakeCode(char *out, int outSize, int aiLevel, int style, int opp, int gamesYou, int gamesOpp, int ptsYou, int ptsOpp);
#define DEMO_MATCHES 0   // 体験版で遊べる試合の数（0 = 何回でも。回数はプライベートウィンドウで戻せてしまうので、制限をやめた）
int  DemoMatchesUsed(void);
void DemoCountMatch(void);
void DemoSaveCode(const char *code);   // 取った勝利の証明コードを残す（ブラウザの保存場所）
const char *DemoLastCode(void);         // 残してあるコード（なければ ""）
#ifdef DEMO_BUILD
#define DEMO_ONLY 1
#else
#define DEMO_ONLY 0
#endif
// シーズン：製品版はいつも。体験版はパソコン（マウスとキーボード）のときだけ、1 年目まで（2 年目は製品版で）
#define SEASON_AVAILABLE (!DEMO_ONLY || !MOBILE_ONLY)

// audio.c：効果音（sounds フォルダの録音ファイル）
// ---- 時間帯と天気（render.c） ----
enum { TOD_DAY, TOD_EVENING, TOD_NIGHT, TOD_COUNT };
enum { WX_SUNNY, WX_CLOUDY, WX_COUNT };
extern int gTimeSetting, gWeatherSetting;   // 設定（0 = おまかせ、1〜 = TOD / WX の番号 + 1）
extern int gTod, gWx;                       // この試合の時間帯と天気
// ハプニング：コートに降りてくるハト（events.c）
typedef struct {
    bool on; int phase;          // 0 = 降りてくる、1 = 歩く、2 = 飛んでいく
    float t, yaw, wing, peck, hop;
    Vector3 pos, target, vel;
    Vector3 kid; float kidYaw, kidRun; int kidPhase;   // 追い払うボールキッズ：0 = まだ、1 = 走っていく、2 = 戻る、3 = 戻った
} Pigeon;
extern Pigeon gPigeon;
void PigeonStart(void);
int  PigeonUpdate(float dt);
bool PigeonKidOut(void);
void DrawPigeon(void);
void PigeonSkip(void);   // Enter：ハトをすぐ帰す

// ---- ハプニングコート：ポイントの最中に起きるハプニング。レットにはならず、そのままプレーを続ける ----
typedef enum { HAP_NONE, HAP_PIGEONS, HAP_GUST, HAP_STRAY, HAP_BEACH, HAP_MASCOT, HAP_SPRINKLER, HAP_FLASH, HAP_BLACKOUT,
               HAP_GULL, HAP_QUAKE, HAP_DOG, HAP_UMBRELLA, HAP_BALLOONS, HAP_COUNT } HapKind;
#define HAP_OBJS 10
typedef struct { bool on, solid; Vector3 pos, vel; float r, h, t, yaw, anim; int state; Color col; } HapObj;   // h > 0：円柱（足元が pos）、h = 0：球
typedef struct {
    int kind, last;            // いま起きているもの、前に起きたもの（続けて同じにしない）
    bool armed, live, over;    // armed：このポイントで起きる予定。live：起きている。over：ポイントが終わって片付けている
    float delay, t, dur;       // 起きるまで、起きてから、続く時間
    int side;                  // 起きる側のコート（+1 = 自分、-1 = 相手）
    HapObj o[HAP_OBJS];
    Vector3 wind;              // 突風（加速度、m/s^2）。ボールの空気の力に足す
    float flash, dark, shake;  // 画面：白く光る・暗くなる・揺れる（0〜1）
    float nextBlink; int state;   // 停電：いま消えているか
    Vector3 wet; float wetR;   // 水たまり（スプリンクラー）
    int hits;                  // ボールが何かに当たった数（このポイント）
    char msg[120];             // 出来事のお知らせ（main が出して消す）
    bool replan;               // 球の行き先が変わった：AI に読み直させる（main が見て消す）
} Happen;
extern Happen gHap;
extern bool gHappenCourt;      // ハプニングコートを選んでいる（設定）
extern bool gHapActive;        // いまの試合がハプニングコート（main が毎フレーム決める）
extern Vector3 gHapWind;       // AirAccel が足す風
void HapReset(void);           // すべて片付ける（次のポイント・Enter で飛ばす）
void HapPointStart(void);      // ポイントが始まった：このポイントで何か起きるか決める
void HapPointOver(void);       // ポイントが終わった：当たり判定をやめて、去っていく
void HapStartKind(int kind);   // すぐに起こす（確かめる用）
void HapUpdate(float dt, const Ball *b);
bool HapBallStep(const Ball *prev, Ball *b);   // 1 ステップごと：何かに当たって跳ね返ったら true
void DrawHappen(void);                         // render.c：3D の物
void DrawHappenOverlay(Camera3D cam, Vector3 ballPos, bool ballOn);   // render.c：フラッシュ・停電・暗いときの光る球
extern int gUmpSide;                        // 審判台とベンチのある側（-1 = 自分から見て左）。コートチェンジで入れ替わる
void AtmosNewMatch(void);
const char *AtmosName(void);
void DrawSky(Camera3D cam);                 // 空（BeginMode3D の前）
void AtmosOverlay(Camera3D cam);            // 全体の色合いとナイターの光（EndMode3D の直後）
void  SfxInit(void);
void  SfxClose(void);
void  SfxSetVolume(float v);
float SfxGetVolume(void);
void  SfxHit(float q, float kmh, bool slice, bool voice, bool defensive, float dist);
void  SfxServe(float q, float kmh, bool voice, float dist);
void  SfxWhiff(void);
void  SfxBounce(float speed, float dist);
void  SfxNet(float speed, float dist);
void  SfxSlide(float dist);
void  SfxCrowd(bool on, float level);
void  SfxPointEnd(int rallyHits, bool winner);
void  SfxMatchWin(void);   // 試合に勝ったときの大歓声
int   SfxLoadedCount(void);
bool  SfxDeviceOk(void);
void  SfxTest(void);
bool  SfxGruntPre(float dist);
void  SfxCallFault(void);
void  SfxCallOut(void);
void  SfxRacketSmash(float dist, int k);   // k：何回目の叩きつけか（0 から。音を順に変える）
bool  SfxGruntPreBy(int who, float dist);   // who：選手の番号（-1 は人間）
float SfxGruntLead(int who);
float SfxServeLead(int who);                     // サーブの声を打つ何秒前から鳴らすか（選手の録音の長さ）
bool  SfxServePreBy(int who, float dist);        // サーブの打つ前の声
float SfxGruntChance(int who);
float SfxServeChance(int who);
bool  SfxHasRoar(int who);                       // 雄叫びの録音がある選手か
void  SfxHitRoar(int who, float dist);           // 雄叫び（打球音入り）を打った瞬間から
void  SfxCelebrate(int who, float dist);
void  SfxAngry(int who, float dist);
void  SfxStopApplause(void);
void  SfxFootwork(int n, float dist);
void  SfxUpdate(void);
void  SfxRacketLand(float dist);                 // 投げたラケットが落ちる
void  SfxBoo(float level, float delay);          // 観客のブーイング
void  SfxOoh(float level);                       // 観客の「おお〜」
void  SfxSetLineJudges(bool human);             // 線審が声でアウトをコールする（クレー）
void  SfxScoreCall(const Score *sc, int server, int winner, int kind, float delay);   // 主審のスコアコール（kind 0 ポイント / 1 ゲーム / 2 セット）
const char *SfxDir(void);

// 偉人：どのセーブでも残る名選手（自分のキャリアと、引退した名選手）
typedef struct { char name[32]; short titles, slams, w1, best, years, exW, exL; bool you, women; unsigned id; } Great;   // exW・exL：エキシビションでのあなたとの対戦成績
#define GREAT_MAX 48
// 記録（career.c → sweetspot_records.txt）：通算成績と自己ベスト。自動操作・スロー・難しさの切り替えを使った試合は数えない
typedef struct {
    int   played[3][2], won[3][2];                 // [AI の強さ][難しさ 0=REAL 1=CASUAL]
    int   vsPlayed[PERSONA_COUNT], vsWon[PERSONA_COUNT];
    int   lossStreak;                              // 続けて負けた数（3 連敗で補助ありを提案）
    float bestServeKmh, bestShotKmh;               // 入った球だけ
    int   longestRally;                            // 試合の 1 ポイントの最長の打数
    int   rallyBest;                               // ラリー練習の連続ラリー
    int   targetBest;                              // 的あて 60 秒
    int   aces, winners;
    int   titles[SLAM_COUNT];
    bool  hintLower;                               // 「補助あり」の提案を出した
    // シーズン：実績と殿堂（セーブをまたいで残る）
    unsigned ach;                                  // 取った実績（ビット）
    int   hofN;                                    // 殿堂：終えたシーズンの数
    struct { short year, rank, titles, slams, wins, losses; bool women; char name[16]; } hof[24];   // 新しいものが前
    int   bestRank;                                // シーズンの最高順位（0 = まだ）
    Great greats[GREAT_MAX]; int nGreats;          // 偉人
} Career;
#define ACH_COUNT 18
const char *AchName(int i);
const char *AchDesc(int i);
bool CareerUnlock(int i);                          // 実績を取る。初めてなら true
void CareerAddHof(int year, int rank, int titles, int slams, int wins, int losses, bool women, const char *name);
// 偉人：どのセーブでも残る名選手（自分のキャリアと、引退した名選手）。歴代記録の表に出る
void CareerUpsertGreat(const Great *g);   // 同じ id・名前があれば書き換え、なければ足す（多すぎたら記録の小さい方から消す）
extern Career gCareer;
void CareerLoad(void);
void CareerSave(void);
bool CareerBestF(float *slot, float v);   // 新記録なら書き換えて true（演出は呼んだ側）
bool CareerBestI(int *slot, int v);
int  CareerPlayed(void);
int  CareerWon(void);
int  CareerTitles(void);

// 今日のコーチ（coach.c）：試合の後に、次に直すことを 1〜3 個
typedef struct { int swings, hits, whiffs, early, late, onTime, pos, timing, noSwing, in, out, net; } CoachSnap;
CoachSnap CoachTake(const PlayLog *L);   // 今の合計を写す
int CoachTips(CoachSnap start, CoachSnap now, const MatchStats ms[2], const int mst[2][6], bool won, const char *out[3]);   // 戻り値は数。out は TR 済みの文

#endif

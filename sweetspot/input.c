// SWEET SPOT — 入力（キーボード＋マウス）を、プレイヤーの操作（PlayerInput）に直す
// ゲームの本体は PlayerInput しか見ないので、ゲームパッドや通信相手の入力も同じ形にすれば差し替えられる
// キーの割り当ては gKeys[]（設定の「キー設定」で変えられる。sweetspot_settings.txt に保存）
#define PAD_NO_WRAP   // ここでは raylib の IsKeyPressed をそのまま使う
#include "game.h"

static const int DEFAULT_KEYS[ACT_COUNT] = {
    [ACT_UP] = KEY_W, [ACT_DOWN] = KEY_S, [ACT_LEFT] = KEY_A, [ACT_RIGHT] = KEY_D,
    [ACT_AIM_L] = KEY_U, [ACT_AIM_R] = KEY_O, [ACT_AIM_DEEP] = KEY_I, [ACT_AIM_SHORT] = KEY_COMMA,
    [ACT_TOP] = KEY_J, [ACT_SLICE] = KEY_K, [ACT_FLAT] = KEY_L,
    [ACT_LOB] = KEY_LEFT_SHIFT, [ACT_DROP] = KEY_LEFT_CONTROL, [ACT_CLICK_FLAT] = KEY_SPACE,
    [ACT_CROUCH] = KEY_Q, [ACT_SMASH] = KEY_X, [ACT_REPLAY] = KEY_R, [ACT_MUTE] = KEY_M,
    [ACT_TAUNT] = KEY_E, [ACT_SWAT] = KEY_Z, [ACT_COMEON] = KEY_Y,
};
int gKeys[ACT_COUNT];

void KeysReset(void) { for (int a = 0; a < ACT_COUNT; a++) gKeys[a] = DEFAULT_KEYS[a]; }

// 設定のファイルに書く名前（変えない）
const char *ActionId(int a)
{
    static const char *ID[ACT_COUNT] = { "up", "down", "left", "right", "aim_left", "aim_right", "aim_deep", "aim_short",
                                         "topspin", "slice", "flat", "lob", "drop", "click_flat", "crouch", "smash", "replay", "mute", "taunt", "swat", "comeon" };
    return (a >= 0 && a < ACT_COUNT) ? ID[a] : "";
}

const char *ActionName(int a)
{
    static const char *EN[ACT_COUNT] = { "Move forward", "Move back", "Move left", "Move right",
        "Aim left", "Aim right", "Aim deeper", "Aim shorter",
        "Topspin (serve: kick)", "Slice (serve: slice)", "Flat (serve: flat)",
        "Lob (hold + shot)", "Drop shot (hold + shot)", "Flat (hold + click)",
        "Crouch", "Smash racket", "Replay", "Mute", "Pump up the crowd", "Swat ball into the crowd", "C'mon! (fist pump)" };
    static const char *JA[ACT_COUNT] = { "前へ", "後ろへ", "左へ", "右へ",
        "狙い：左", "狙い：右", "狙い：深く", "狙い：浅く",
        "トップスピン（サーブ：キック）", "スライス（サーブ：スライス）", "フラット（サーブ：フラット）",
        "ロブ（押しながら打つ）", "ドロップ（押しながら打つ）", "フラット（押しながらクリック）",
        "かがむ", "ラケットを叩きつける", "リプレイ", "消音", "観客をあおる", "球を観客席へかっ飛ばす", "カモン！（拳を握って喜ぶ）" };
    if (a < 0 || a >= ACT_COUNT) return "";
    return gLang == LANG_JA ? JA[a] : EN[a];
}

const char *KeyName(int k)
{
    static char ring[8][16]; static int ri = 0;   // 1 つの表示で何度も呼べるように、自分の置き場を回して使う（TextFormat の置き場は 4 つしかない）
    char *o = ring[ri = (ri + 1) % 8];
    if (k >= KEY_A && k <= KEY_Z) { snprintf(o, 16, "%c", 'A' + (k - KEY_A)); return o; }
    if (k >= KEY_ZERO && k <= KEY_NINE) { snprintf(o, 16, "%c", '0' + (k - KEY_ZERO)); return o; }
    if (k >= KEY_F1 && k <= KEY_F12) { snprintf(o, 16, "F%d", 1 + (k - KEY_F1)); return o; }
    if (k >= KEY_KP_0 && k <= KEY_KP_9) { snprintf(o, 16, "Num %d", k - KEY_KP_0); return o; }
    switch (k) {
        case KEY_SPACE: return "Space";        case KEY_COMMA: return ",";          case KEY_PERIOD: return ".";
        case KEY_SLASH: return "/";            case KEY_SEMICOLON: return ";";      case KEY_APOSTROPHE: return "'";
        case KEY_LEFT_BRACKET: return "[";     case KEY_RIGHT_BRACKET: return "]";  case KEY_BACKSLASH: return "\\";
        case KEY_MINUS: return "-";            case KEY_EQUAL: return "=";          case KEY_GRAVE: return "`";
        case KEY_UP: return "Up";              case KEY_DOWN: return "Down";        case KEY_LEFT: return "Left";   case KEY_RIGHT: return "Right";
        case KEY_LEFT_SHIFT: return "Shift";   case KEY_RIGHT_SHIFT: return "R-Shift";
        case KEY_LEFT_CONTROL: return "Ctrl";  case KEY_RIGHT_CONTROL: return "R-Ctrl";
        case KEY_LEFT_ALT: return "Alt";       case KEY_RIGHT_ALT: return "R-Alt";
        case KEY_BACKSPACE: return "Backspace"; case KEY_INSERT: return "Insert";   case KEY_DELETE: return "Delete";
        case KEY_HOME: return "Home";          case KEY_END: return "End";          case KEY_PAGE_UP: return "PgUp";  case KEY_PAGE_DOWN: return "PgDn";
        case KEY_CAPS_LOCK: return "Caps";     case KEY_KP_ENTER: return "Num Enter";
        case KEY_KP_ADD: return "Num +";       case KEY_KP_SUBTRACT: return "Num -"; case KEY_KP_MULTIPLY: return "Num *";
        case KEY_KP_DIVIDE: return "Num /";    case KEY_KP_DECIMAL: return "Num .";
        default: snprintf(o, 16, "#%d", k); return o;
    }
}

// 割り当てられないキー：メニュー・決定に使うキーと、練習や表示の切り替えに使っている固定のキー
bool KeyReserved(int k)
{
    static const int R[] = { KEY_ESCAPE, KEY_ENTER, KEY_TAB, KEY_F1, KEY_F2, KEY_F3, KEY_F12, KEY_ONE, KEY_TWO, KEY_THREE,
                             KEY_G, KEY_B, KEY_H, KEY_N, KEY_V, KEY_F, KEY_T, KEY_C };
    for (size_t i = 0; i < sizeof(R) / sizeof(R[0]); i++) if (R[i] == k) return true;
    return k <= 0;
}

// a に k を割り当てる。ほかの操作が k を使っていたら、そちらには a の前のキーを渡す（入れ替え）
void KeyAssign(int a, int k)
{
    if (a < 0 || a >= ACT_COUNT) return;
    for (int b = 0; b < ACT_COUNT; b++) if (b != a && gKeys[b] == k) gKeys[b] = gKeys[a];
    gKeys[a] = k;
}

// Shift・Ctrl・Alt は左右どちらでも
static bool KeyDownEither(int k)
{
    if (IsKeyDown(k)) return true;
    if (k == KEY_LEFT_SHIFT)   return IsKeyDown(KEY_RIGHT_SHIFT);
    if (k == KEY_LEFT_CONTROL) return IsKeyDown(KEY_RIGHT_CONTROL);
    if (k == KEY_LEFT_ALT)     return IsKeyDown(KEY_RIGHT_ALT);
    return false;
}
bool ActDown(int a)    { return a >= 0 && a < ACT_COUNT && KeyDownEither(gKeys[a]); }
bool ActPressed(int a) { return a >= 0 && a < ACT_COUNT && IsKeyPressed(gKeys[a]); }

static int KeyOfSource(int src)
{
    return src == SRC_KEY_L ? gKeys[ACT_FLAT] : src == SRC_KEY_J ? gKeys[ACT_TOP] : src == SRC_KEY_K ? gKeys[ACT_SLICE] : 0;
}

void ReadKeyboardMouse(PlayerInput *in, bool mouseActive, bool skipMouseDelta, float aimSens, float dt)
{
    *in = (PlayerInput){ .shot = -1, .serve = -1, .source = SRC_NONE, .releaseShot = -1, .releaseServe = -1 };   // releaseShot・releaseServe は -1（0 だとフラットになり、どのボタンでもフラットしか打てなかった）

    // 移動（はじめは WASD）
    if (ActDown(ACT_LEFT))  in->move.x -= 1.0f;
    if (ActDown(ACT_RIGHT)) in->move.x += 1.0f;
    if (ActDown(ACT_UP))    in->move.y += 1.0f;
    if (ActDown(ACT_DOWN))  in->move.y -= 1.0f;

    // 狙い：マウス（奥に動かすと深く）。キーボードの U/O（左右）・I/、（深さ）でも
    if (mouseActive && !skipMouseDelta) {
        Vector2 md = GetMouseDelta();
        in->aim.x += md.x * AIM_SENS * aimSens;
        in->aim.y -= md.y * AIM_SENS * aimSens;
    }
    if (ActDown(ACT_AIM_L))     in->aim.x -= 6.0f * dt;
    if (ActDown(ACT_AIM_R))     in->aim.x += 6.0f * dt;
    if (ActDown(ACT_AIM_DEEP))  in->aim.y += 6.0f * dt;
    if (ActDown(ACT_AIM_SHORT)) in->aim.y -= 6.0f * dt;

    bool shift = ActDown(ACT_LOB);
    bool ctrl  = ActDown(ACT_DROP);
    bool space = ActDown(ACT_CLICK_FLAT);
    in->crouch = ActDown(ACT_CROUCH);

    // キーボードの打つキー（はじめは J/K/L。ショットは L=フラット J=トップ K=スライス、サーブは L=フラット K=スライス J=キック）
    const InputSource keySrc[SHOT_NORMAL_COUNT] = { SRC_KEY_L, SRC_KEY_J, SRC_KEY_K };   // フラット / トップ / スライス
    const ServeType keyServe[SHOT_NORMAL_COUNT] = { SERVE_FLAT, SERVE_KICK, SERVE_SLICE };
    for (int s = 0; s < SHOT_NORMAL_COUNT; s++) {
        if (!IsKeyPressed(KeyOfSource(keySrc[s]))) continue;
        in->shot = ctrl ? SHOT_DROP : (shift ? s + SHOT_NORMAL_COUNT : s);
        in->serve = keyServe[s];
        in->source = keySrc[s];
    }

    // マウス：左＝トップスピン、右＝スライス、スペース＋クリック＝フラット、
    //         Shift＋クリック＝ロブ（左＝トップスピンロブ、右＝スライスロブ）、Ctrl＋クリック＝ドロップ
    //         サーブは 左＝キック、右＝スライス、スペース＋クリック＝フラット
    bool lmb = mouseActive && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool rmb = mouseActive && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (lmb || rmb) {
        if (ctrl)       in->shot = SHOT_DROP;
        else if (shift) in->shot = lmb ? SHOT_TOP_LOB : SHOT_SLICE_LOB;
        else if (space) in->shot = SHOT_FLAT;
        else            in->shot = lmb ? SHOT_TOP : SHOT_SLICE;
        in->serve = space ? SERVE_FLAT : (lmb ? SERVE_KICK : SERVE_SLICE);
        in->source = lmb ? SRC_MOUSE_L : SRC_MOUSE_R;
    }

    // ゲームパッド（Xbox の並び）：左スティック・十字キー＝移動、右スティック＝狙い、
    //   A＝トップスピン（サーブはキック）、B＝スライス、Y＝フラット、LB を押しながら＝ロブ、RB を押しながら＝ドロップ、LT＝しゃがむ
    //   打つボタンは、キーボードの J/K/L と同じ扱い（押して溜め、離して振る）
    const int PAD = 0;
    bool pad = IsGamepadAvailable(PAD);
    if (pad) {
        float lx = GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_LEFT_X), ly = GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_LEFT_Y);
        Vector2 st = { fabsf(lx) > 0.18f ? lx : 0.0f, fabsf(ly) > 0.18f ? -ly : 0.0f };
        if (IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  st.x -= 1.0f;
        if (IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) st.x += 1.0f;
        if (IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_LEFT_FACE_UP))    st.y += 1.0f;
        if (IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_LEFT_FACE_DOWN))  st.y -= 1.0f;
        if (Vector2Length(st) > 0.0f) {
            in->move = Vector2Add(in->move, st);
            if (Vector2Length(in->move) > 1.0f) in->move = Vector2Normalize(in->move);
        }
        float rx = GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_RIGHT_X), ry = GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_RIGHT_Y);
        if (fabsf(rx) > 0.15f) in->aim.x += rx * 6.0f * dt;
        if (fabsf(ry) > 0.15f) in->aim.y -= ry * 6.0f * dt;
        bool pLob = IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_LEFT_TRIGGER_1), pDrop = IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
        if (IsGamepadButtonDown(PAD, GAMEPAD_BUTTON_LEFT_TRIGGER_2) || GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_LEFT_TRIGGER) > 0.5f) in->crouch = true;
        const int btn[SHOT_NORMAL_COUNT] = { GAMEPAD_BUTTON_RIGHT_FACE_UP, GAMEPAD_BUTTON_RIGHT_FACE_DOWN, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT };   // フラット Y / トップ A / スライス B
        for (int s = 0; s < SHOT_NORMAL_COUNT; s++) {
            if (!IsGamepadButtonPressed(PAD, btn[s])) continue;
            in->shot = pDrop ? SHOT_DROP : (pLob ? s + SHOT_NORMAL_COUNT : s);
            in->serve = keyServe[s];
            in->source = keySrc[s];
        }
    }

    // 離された入力
    for (int s = SRC_KEY_L; s <= SRC_KEY_K; s++) in->released[s] = IsKeyReleased(KeyOfSource(s));
    if (pad) {
        in->released[SRC_KEY_L] |= IsGamepadButtonReleased(PAD, GAMEPAD_BUTTON_RIGHT_FACE_UP);
        in->released[SRC_KEY_J] |= IsGamepadButtonReleased(PAD, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        in->released[SRC_KEY_K] |= IsGamepadButtonReleased(PAD, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    }
    in->released[SRC_MOUSE_L] = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    in->released[SRC_MOUSE_R] = IsMouseButtonReleased(MOUSE_BUTTON_RIGHT);
}

// ---- ゲームパッドをキーとして（メニュー・ハブ・組み合わせ表など） ----
#define PAD_VK 8
static int  sVk[PAD_VK];      // このフレームに押されたとみなすキー
static int  sVkN = 0;
static bool sPadActive = false;
static int  sStickDir = 0;    // メニューで倒している向き（1 上 2 下 3 左 4 右）
static float sStickRep = 0.0f;
static void Vk(int k) { if (sVkN < PAD_VK) sVk[sVkN++] = k; }
void PadUpdate(bool inPlay)
{
    sVkN = 0;
    const int PAD = 0;
    if (!IsGamepadAvailable(PAD)) { sPadActive = false; return; }
    if (GetGamepadButtonPressed() != GAMEPAD_BUTTON_UNKNOWN) sPadActive = true;
    if (Vector2Length(GetMouseDelta()) > 2.0f) sPadActive = false;   // GetKeyPressed は使わない（キーの順番待ちから取り出してしまう）
    if (inPlay) {   // 試合中：START＝一時停止（Esc）、BACK＝Enter（次へ・飛ばす）
        if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_MIDDLE_RIGHT)) Vk(KEY_ESCAPE);
        if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_MIDDLE_LEFT))  Vk(KEY_ENTER);
        sStickDir = 0;
        return;
    }
    // メニュー：十字キーと左スティック（倒し続けると 0.35 秒あとから 0.12 秒ごとに繰り返す）
    float lx = GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_LEFT_X), ly = GetGamepadAxisMovement(PAD, GAMEPAD_AXIS_LEFT_Y);
    int dir = ly < -0.6f ? 1 : ly > 0.6f ? 2 : lx < -0.6f ? 3 : lx > 0.6f ? 4 : 0;
    int fire = 0;
    if (dir != sStickDir) { sStickDir = dir; sStickRep = 0.35f; fire = dir; }
    else if (dir) { sStickRep -= GetFrameTime(); if (sStickRep <= 0.0f) { sStickRep = 0.12f; fire = dir; } }
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_LEFT_FACE_UP))    fire = 1;
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_LEFT_FACE_DOWN))  fire = 2;
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_LEFT_FACE_LEFT))  fire = 3;
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) fire = 4;
    if (fire == 1) { Vk(KEY_UP); Vk(KEY_W); }
    if (fire == 2) { Vk(KEY_DOWN); Vk(KEY_S); }
    if (fire == 3) { Vk(KEY_LEFT); Vk(KEY_A); }
    if (fire == 4) { Vk(KEY_RIGHT); Vk(KEY_D); }
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_MIDDLE_RIGHT)) Vk(KEY_ENTER);
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)) { Vk(KEY_ESCAPE); Vk(KEY_BACKSPACE); }
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_LEFT_TRIGGER_1))  Vk(KEY_Q);           // ハブの小さなタブ（前・次）
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_RIGHT_TRIGGER_1)) Vk(KEY_E);
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_LEFT_TRIGGER_2))  Vk(KEY_PAGE_UP);     // 一覧のページ
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_RIGHT_TRIGGER_2)) Vk(KEY_PAGE_DOWN);
    if (IsGamepadButtonPressed(PAD, GAMEPAD_BUTTON_MIDDLE_LEFT))     Vk(KEY_TAB);         // BACK：組み合わせ表と表彰の切り替えなど
}
bool PadKeyPressed(int key)
{
    for (int i = 0; i < sVkN; i++) if (sVk[i] == key) return true;
    return false;
}
bool GamepadPressedAny(void)
{
    if (!IsGamepadAvailable(0)) return false;
    for (int b = GAMEPAD_BUTTON_RIGHT_FACE_UP; b <= GAMEPAD_BUTTON_MIDDLE_RIGHT; b++) if (IsGamepadButtonPressed(0, b)) return true;
    return false;
}
bool PadActive(void) { return sPadActive; }

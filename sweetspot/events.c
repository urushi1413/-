// SWEET SPOT — テニスの外のハプニング：コートに降りてくるハト（ボールキッズが追い払う）
//   ポイントの間にたまに起きる。ハトが降りてきて歩き回り、ボールキッズが走って追い払うと飛んでいく。観客は笑って拍手
#include "game.h"
#include <stdlib.h>

Pigeon gPigeon = { 0 };
bool gBattle = false;
bool gRallyPartner = false;

static Vector3 KidHome(void) { return (Vector3){ gUmpSide * (NET_POST_X + 0.3f), 0.0f, 0.9f }; }   // 審判台の側のボールキッズ

void PigeonStart(void)
{
    Pigeon *p = &gPigeon;
    *p = (Pigeon){ 0 };
    p->on = true;
    // 自分の側のコート（カメラから見える所）、ネットとサービスラインの間あたりに降りる
    p->target = (Vector3){ RandRange(-3.2f, 3.2f), 0.0f, RandRange(4.5f, 8.0f) };   // 自分とネットの間（カメラから見やすい）
    p->pos = Vector3Add(p->target, (Vector3){ -gUmpSide * 6.0f, 7.0f, -3.0f });   // 審判台と反対の上の方から
    p->yaw = RandRange(0.0f, 2.0f * PI);
    p->kid = KidHome();
}

// 1 フレーム進める。戻り値：1 = 降りた、2 = 飛んでいった（観客の反応に使う）、0 = なし
int PigeonUpdate(float dt)
{
    Pigeon *p = &gPigeon;
    if (!p->on) return 0;
    int ev = 0;
    p->t += dt; p->wing += dt * (p->phase == 1 ? 0.0f : 18.0f);
    if (p->phase == 0) {          // 降りてくる：弧を描いて着地
        float u = Clamp01(p->t / 1.4f);
        Vector3 from = Vector3Add(p->target, (Vector3){ -gUmpSide * 6.0f, 7.0f, -3.0f });
        p->pos = Vector3Lerp(from, p->target, 1.0f - (1.0f - u) * (1.0f - u));
        p->yaw = atan2f(p->target.x - from.x, p->target.z - from.z);
        if (u >= 1.0f) { p->phase = 1; p->t = 0.0f; p->pos = p->target; ev = 1; }
    } else if (p->phase == 1) {   // 歩き回ってつつく。少しするとボールキッズが走ってくる
        p->peck = fmaxf(0.0f, sinf(p->t * 5.0f)) * (fmodf(p->t, 2.2f) < 1.1f ? 1.0f : 0.0f);
        if (fmodf(p->t, 2.2f) >= 1.1f) {   // ちょこちょこ歩く
            p->pos.x += sinf(p->yaw) * 0.35f * dt; p->pos.z += cosf(p->yaw) * 0.35f * dt;
            p->hop = fabsf(sinf(p->t * 14.0f)) * 0.012f;
        } else p->hop = 0.0f;
        if (fmodf(p->t, 2.2f) < dt) p->yaw += RandRange(-1.4f, 1.4f);
        if (p->t > 1.8f && p->kidPhase == 0) p->kidPhase = 1;
        if (p->kidPhase == 1) {
            Vector3 d = Vector3Subtract(p->pos, p->kid); d.y = 0.0f;
            float l = Vector3Length(d);
            if (l > 0.05f) { p->kid = Vector3Add(p->kid, Vector3Scale(d, fminf(3.4f * dt, l) / l)); p->kidYaw = atan2f(d.x, d.z); }
            p->kidRun += dt * 9.0f;
            if (l < 1.7f || p->t > 9.0f) {   // 近づかれたら飛んでいく（ボールキッズから離れる向きへ）
                p->phase = 2; p->t = 0.0f; p->kidPhase = 2;
                Vector3 away = l > 0.05f ? Vector3Scale(d, 1.0f / l) : (Vector3){ 0, 0, -1 };
                p->vel = (Vector3){ away.x * 4.0f, 4.5f, away.z * 4.0f - 2.0f };
                p->yaw = atan2f(p->vel.x, p->vel.z);
                ev = 2;
            }
        }
    } else {                      // 飛んでいく。ボールキッズは元の場所へ戻る
        p->vel.y += 1.5f * dt;
        p->pos = Vector3Add(p->pos, Vector3Scale(p->vel, dt));
    }
    if (p->kidPhase == 2) {
        Vector3 d = Vector3Subtract(KidHome(), p->kid); d.y = 0.0f;
        float l = Vector3Length(d);
        if (l > 0.05f) { p->kid = Vector3Add(p->kid, Vector3Scale(d, fminf(2.6f * dt, l) / l)); p->kidYaw = atan2f(d.x, d.z); p->kidRun += dt * 7.0f; }
        else p->kidPhase = 3;
    }
    if (p->phase == 2 && p->kidPhase == 3 && p->t > 1.0f) p->on = false;   // ボールキッズが戻ったら終わり
    return ev;
}

// ボールキッズが走って出ている間は、いつもの場所にしゃがむボールキッズを描かない
bool PigeonKidOut(void) { return gPigeon.on && gPigeon.kidPhase >= 1 && gPigeon.kidPhase <= 2; }

// Enter：ハトをすぐ帰す（ボールキッズも元の場所に）
void PigeonSkip(void) { gPigeon.on = false; }

// ================= ハプニングコート =================
//   ポイントの最中に、ふつうならレット（やり直し）になるようなことが起きる。ここでは止めずにそのまま続ける。
//   物（ハト・ビーチボール・マスコット・犬・傘・風船…）に球が当たれば跳ね返り、突風は球を流し、
//   水たまりや地震は弾み方を変え、フラッシュや停電は見えにくくする
Happen gHap = { 0 };
bool gHappenCourt = false;
bool gHapActive = false;
Vector3 gHapWind = { 0 };

static float Smooth01h(float u) { u = Clamp01(u); return u * u * (3.0f - 2.0f * u); }

void HapReset(void)
{
    int last = gHap.last;
    gHap = (Happen){ 0 };
    gHap.last = last;
    gHapWind = (Vector3){ 0 };
}

void HapPointStart(void)
{
    HapReset();
    if (!gHapActive) return;
    const char *force = getenv("SWEETSPOT_HAPPEN");   // 確かめる用：毎ポイント起こす（数字ならその種類、0 なら順番に）
    if (!force && RandRange(0.0f, 1.0f) > 0.62f) return;   // 6 割くらいのポイントで何か起きる
    int k;
    if (force && atoi(force) > 0) k = atoi(force) % HAP_COUNT;
    else if (force) k = gHap.last % (HAP_COUNT - 1) + 1;
    else do k = GetRandomValue(1, HAP_COUNT - 1); while (k == gHap.last);
    gHap.kind = k; gHap.armed = true;
    gHap.delay = RandRange(0.6f, 2.4f);   // サーブを打ってから
}

void HapPointOver(void)
{
    gHap.armed = false;
    if (gHap.live) gHap.over = true;
}

static HapObj *NewObj(Vector3 pos, Vector3 vel, float r, float h, bool solid, Color col)
{
    for (int i = 0; i < HAP_OBJS; i++) if (!gHap.o[i].on) {
        gHap.o[i] = (HapObj){ .on = true, .solid = solid, .pos = pos, .vel = vel, .r = r, .h = h, .col = col, .yaw = atan2f(vel.x, vel.z) };
        return &gHap.o[i];
    }
    return NULL;
}

static const char *HapAnnounce(int k)
{
    switch (k) {
        case HAP_PIGEONS:   return "HAPPENING: a flock of pigeons lands - play on!";
        case HAP_GUST:      return "HAPPENING: a sudden gust of wind - play on!";
        case HAP_STRAY:     return "HAPPENING: a ball rolls in from the next court - play on!";
        case HAP_BEACH:     return "HAPPENING: a beach ball from the stands - play on!";
        case HAP_MASCOT:    return "HAPPENING: the mascot runs onto court - play on!";
        case HAP_SPRINKLER: return "HAPPENING: the sprinklers come on - play on!";
        case HAP_FLASH:     return "HAPPENING: camera flashes - play on!";
        case HAP_BLACKOUT:  return "HAPPENING: the lights are failing - play on!";
        case HAP_GULL:      return "HAPPENING: a seagull is swooping - play on!";
        case HAP_QUAKE:     return "HAPPENING: the ground is shaking - play on!";
        case HAP_DOG:       return "HAPPENING: a dog is chasing the ball - play on!";
        case HAP_UMBRELLA:  return "HAPPENING: an umbrella blows across - play on!";
        case HAP_BALLOONS:  return "HAPPENING: balloons drift over the court - play on!";
    }
    return "HAPPENING - play on!";
}
static const char *HapHitMsg(int k)
{
    switch (k) {
        case HAP_PIGEONS:  return "It clipped a pigeon! Still live!";
        case HAP_STRAY:    return "It hit the other ball! Still live!";
        case HAP_BEACH:    return "Off the beach ball! Still live!";
        case HAP_MASCOT:   return "Off the mascot! Still live!";
        case HAP_GULL:     return "The seagull knocked it! Still live!";
        case HAP_DOG:      return "Off the dog! Still live!";
        case HAP_UMBRELLA: return "Off the umbrella! Still live!";
        case HAP_BALLOONS: return "POP! Still live!";
        case HAP_SPRINKLER:return "Splash - it skids! Still live!";
        case HAP_QUAKE:    return "A crazy bounce! Still live!";
    }
    return "Still live!";
}

// 横から入ってくる物の、出発点（コートの外）と向き
static float EdgeX(void) { return RandRange(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f; }

static void HapBegin(void)
{
    Happen *h = &gHap;
    h->live = true; h->armed = false; h->t = 0.0f; h->last = h->kind; h->dur = 3.0f;
    h->side = RandRange(0.0f, 1.0f) < 0.55f ? 1 : -1;   // 自分の側（見やすい）を少し多く
    float zc = h->side * RandRange(3.5f, 9.0f), ex = EdgeX();
    snprintf(h->msg, sizeof(h->msg), "%s", HapAnnounce(h->kind));
    switch (h->kind) {
        case HAP_PIGEONS: {
            int n = GetRandomValue(3, 5);
            for (int i = 0; i < n; i++) {
                Vector3 tgt = { RandRange(-3.2f, 3.2f), 0.0f, zc + RandRange(-1.6f, 1.6f) };
                HapObj *o = NewObj(Vector3Add(tgt, (Vector3){ -ex * 7.0f, 6.0f + i, 0.0f }), (Vector3){ 0 }, 0.22f, 0.36f, true, (Color){ 120, 125, 140, 255 });
                if (o) { o->state = 0; o->anim = RandRange(0.0f, 6.0f); o->t = -0.15f * i; o->vel = tgt; }   // vel：降りる先（降りるまで）
            }
            h->dur = 99.0f;
        } break;
        case HAP_GUST: {
            float dir = ex;
            h->wind = (Vector3){ 0 }; h->dur = RandRange(2.6f, 3.6f);
            h->o[HAP_OBJS - 1].anim = dir * RandRange(5.5f, 8.0f);   // 風の強さ（向き付き）をここに覚えておく
            for (int i = 0; i < 8; i++) {
                static const Color LEAF[4] = { { 200, 120, 40, 255 }, { 170, 70, 30, 255 }, { 240, 240, 230, 255 }, { 220, 180, 60, 255 } };
                HapObj *o = NewObj((Vector3){ -dir * RandRange(7.0f, 12.0f), RandRange(0.3f, 3.0f), RandRange(-11.0f, 11.0f) },
                                   (Vector3){ dir * RandRange(7.0f, 11.0f), RandRange(-0.5f, 1.0f), RandRange(-1.0f, 1.0f) }, 0.07f, 0.0f, false, LEAF[i % 4]);
                if (o) o->t = -RandRange(0.0f, 1.2f);
            }
        } break;
        case HAP_STRAY:
            NewObj((Vector3){ ex * 7.0f, BALL_R, zc }, (Vector3){ -ex * RandRange(2.0f, 3.0f), 0.0f, RandRange(-0.4f, 0.4f) }, BALL_R, 0.0f, true, (Color){ 215, 235, 60, 255 });
            h->dur = 99.0f; break;
        case HAP_BEACH:
            NewObj((Vector3){ ex * 8.0f, 3.2f, zc }, (Vector3){ -ex * RandRange(2.6f, 3.6f), 2.5f, RandRange(-0.8f, 0.8f) }, 0.32f, 0.0f, true, (Color){ 230, 60, 60, 255 });
            h->dur = 99.0f; break;
        case HAP_MASCOT:
            NewObj((Vector3){ ex * 7.5f, 0.0f, zc }, (Vector3){ -ex * 4.2f, 0.0f, RandRange(-0.5f, 0.5f) }, 0.48f, 2.1f, true, (Color){ 250, 215, 50, 255 });
            h->dur = 99.0f; break;
        case HAP_SPRINKLER: {
            h->wet = (Vector3){ RandRange(-2.6f, 2.6f), 0.0f, zc };
            NewObj(h->wet, (Vector3){ 0 }, 0.08f, 0.15f, false, (Color){ 60, 60, 70, 255 });
            h->dur = 99.0f;
        } break;
        case HAP_FLASH: h->dur = 3.2f; h->nextBlink = 0.05f; break;
        case HAP_BLACKOUT: h->dur = 3.6f; h->nextBlink = 0.0f; break;
        case HAP_GULL:
            NewObj((Vector3){ ex * 14.0f, 9.0f, -h->side * 4.0f }, (Vector3){ -ex * 8.0f, -2.0f, 0.0f }, 0.3f, 0.0f, false, (Color){ 240, 240, 245, 255 });
            h->dur = 99.0f; break;
        case HAP_QUAKE: h->dur = 3.2f; break;
        case HAP_DOG:
            NewObj((Vector3){ ex * 7.0f, 0.0f, zc }, (Vector3){ -ex * 5.0f, 0.0f, 0.0f }, 0.32f, 0.55f, true, (Color){ 150, 100, 55, 255 });
            h->dur = 99.0f; break;
        case HAP_UMBRELLA:
            NewObj((Vector3){ ex * 8.5f, 1.4f, zc }, (Vector3){ -ex * RandRange(3.0f, 4.2f), 0.0f, RandRange(-0.6f, 0.6f) }, 0.8f, 0.0f, true, (Color){ 230, 50, 90, 255 });
            h->dur = 99.0f; break;
        case HAP_BALLOONS: {
            static const Color BC[5] = { { 235, 50, 70, 255 }, { 60, 140, 235, 255 }, { 250, 210, 40, 255 }, { 80, 200, 90, 255 }, { 230, 110, 220, 255 } };
            int n = GetRandomValue(5, 7);
            for (int i = 0; i < n; i++)
                NewObj((Vector3){ ex * RandRange(6.5f, 8.0f), RandRange(0.6f, 1.6f), zc + RandRange(-2.5f, 2.5f) },
                       (Vector3){ -ex * RandRange(1.4f, 2.2f), RandRange(0.35f, 0.7f), RandRange(-0.4f, 0.4f) }, 0.24f, 0.0f, true, BC[i % 5]);
            h->dur = 99.0f;
        } break;
    }
    h->replan = h->kind == HAP_GUST;
}

void HapStartKind(int kind)
{
    HapReset();
    gHap.kind = kind % HAP_COUNT ? kind % HAP_COUNT : HAP_MASCOT;
    HapBegin();
}

static bool Gone(const HapObj *o) { return fabsf(o->pos.x) > 16.0f || fabsf(o->pos.z) > 26.0f || o->pos.y > 30.0f || o->pos.y < -2.0f; }

void HapUpdate(float dt, const Ball *b)
{
    Happen *h = &gHap;
    if (h->armed) {
        h->delay -= dt;
        if (h->delay <= 0.0f) HapBegin();
    }
    if (!h->live) { gHapWind = (Vector3){ 0 }; return; }
    h->t += dt;
    bool on = !h->over && h->t < h->dur;   // まだ続いている（ポイントが終われば、物は去っていく）
    // 画面の効果は終わると消えていく
    h->flash = fmaxf(0.0f, h->flash - dt * 5.0f);
    if (h->kind == HAP_FLASH && on) {
        h->nextBlink -= dt;
        bool coming = b->active && b->lastHitter == HITTER_OPP && b->vel.z > 0.0f && b->pos.z > 2.0f && b->pos.z < 9.0f;   // 自分に向かってくる球を打つ直前は、特に光る
        if (h->nextBlink <= 0.0f || (coming && h->flash < 0.05f && RandRange(0.0f, 1.0f) < dt * 6.0f)) {
            h->flash = RandRange(0.7f, 1.0f); h->nextBlink = RandRange(0.25f, 0.6f);
            NewObj((Vector3){ EdgeX() * RandRange(8.5f, 12.0f), RandRange(1.5f, 6.0f), RandRange(-12.0f, 12.0f) }, (Vector3){ 0 }, 0.12f, 0.0f, false, WHITE);
        }
    }
    if (h->kind == HAP_BLACKOUT) {
        if (on) {
            h->nextBlink -= dt;
            if (h->nextBlink <= 0.0f) {   // 消える・つくをくり返す
                h->state = !h->state; 
                h->nextBlink = h->state ? RandRange(0.3f, 0.6f) : RandRange(0.25f, 0.6f);
            }
        } else h->state = 0;
        float want = h->state ? 0.93f : 0.0f;
        h->dark += (want - h->dark) * fminf(1.0f, dt * (h->state ? 30.0f : 12.0f));
    }
    if (h->kind == HAP_QUAKE) h->shake = on ? Smooth01h(h->t / 0.3f) * Smooth01h((h->dur - h->t) / 0.5f) : fmaxf(0.0f, h->shake - dt * 3.0f);
    if (h->kind == HAP_GUST) {
        float mag = h->o[HAP_OBJS - 1].anim;
        float env = on ? Smooth01h(h->t / 0.4f) * Smooth01h((h->dur - h->t) / 0.6f) : 0.0f;
        float prevEnv = fabsf(h->wind.x) / fmaxf(fabsf(mag), 0.01f);
        h->wind = (Vector3){ mag * env, 0.0f, 0.15f * mag * env * sinf(h->t * 3.0f) };
        if (prevEnv > 0.5f && env <= 0.5f) h->replan = true;   // 風がやんだ：読み直し
    }
    gHapWind = h->wind;
    if (h->kind == HAP_SPRINKLER) h->wetR = fminf(2.4f, h->wetR + dt * (on ? 1.6f : 0.0f));

    bool any = false;
    for (int i = 0; i < HAP_OBJS; i++) {
        HapObj *o = &h->o[i];
        if (!o->on) continue;
        o->t += dt; o->anim += dt;
        switch (h->kind) {
            case HAP_PIGEONS:
                if (o->state == 0) {   // 降りてくる（vel に降りる先）
                    if (o->t < 0.0f) break;
                    float u = Clamp01(o->t / 1.1f);
                    Vector3 d = Vector3Subtract(o->vel, o->pos);
                    o->yaw = atan2f(d.x, d.z);
                    o->pos = Vector3Add(o->pos, Vector3Scale(d, fminf(1.0f, dt * (2.0f + 6.0f * u))));
                    if (Vector3Length(d) < 0.05f || u >= 1.0f) { o->pos = o->vel; o->state = 1; o->t = 0.0f; o->vel = (Vector3){ 0 }; }
                } else if (o->state == 1) {   // 歩いてつつく
                    if (!on) { o->state = 2; o->vel = (Vector3){ RandRange(-3, 3), 4.5f, RandRange(-3, 3) }; break; }
                    if (fmodf(o->anim, 2.0f) >= 1.0f) { o->pos.x += sinf(o->yaw) * 0.4f * dt; o->pos.z += cosf(o->yaw) * 0.4f * dt; }
                    if (fmodf(o->anim, 2.0f) < dt) o->yaw += RandRange(-1.4f, 1.4f);
                } else {
                    o->vel.y += 1.5f * dt;
                    o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                    o->yaw = atan2f(o->vel.x, o->vel.z);
                }
                break;
            case HAP_GUST:
                if (o->t < 0.0f) break;
                o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                o->pos.y += sinf(o->anim * 4.0f + i) * 0.6f * dt;
                break;
            case HAP_STRAY:
                o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                o->anim += Vector3Length(o->vel) * dt / BALL_R;
                o->vel = Vector3Scale(o->vel, 1.0f - 0.08f * dt);
                if (!on && h->t > 1.0f) o->vel = Vector3Scale(Vector3Normalize(o->vel), fmaxf(Vector3Length(o->vel), 2.5f));
                break;
            case HAP_BEACH: case HAP_UMBRELLA: case HAP_BALLOONS: {
                float g = h->kind == HAP_BEACH ? 6.0f : h->kind == HAP_UMBRELLA ? 0.0f : -0.25f;   // 風船は少し浮く
                o->vel.y -= g * dt;
                o->vel = Vector3Scale(o->vel, 1.0f - (h->kind == HAP_BEACH ? 0.15f : 0.3f) * dt);
                if (h->kind == HAP_UMBRELLA) { o->vel.x += (o->vel.x > 0 ? 1.0f : -1.0f) * 1.2f * dt; o->pos.y = 1.1f + 0.5f * sinf(o->anim * 2.3f) + 0.25f * sinf(o->anim * 5.1f); }   // 風に転がされる
                if (h->kind == HAP_BALLOONS) { o->vel.x += (o->vel.x > 0 ? 1.0f : -1.0f) * 0.15f * dt; if (o->state == 1) { o->r += dt * 3.0f; if (o->t > 0.12f) o->on = false; break; } }
                o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                if (o->pos.y < o->r && h->kind == HAP_BEACH) { o->pos.y = o->r; if (o->vel.y < 0) o->vel.y = -o->vel.y * 0.72f; if (o->vel.y < 1.5f) o->vel.y = 3.0f; }   // ぽよんぽよん跳ねていく
                if (!on && h->kind == HAP_BEACH) o->vel.x += (o->vel.x > 0 ? 1.0f : -1.0f) * 2.0f * dt;
            } break;
            case HAP_MASCOT:
                if (o->state == 1) { o->vel = Vector3Scale(o->vel, 1.0f - 3.0f * dt); if (o->t > 0.7f) { o->state = 0; o->vel.x = (o->vel.x >= 0 ? 1.0f : -1.0f) * 4.6f; } }   // 当たってよろける
                else if (fabsf(o->pos.x) < 2.0f && o->anim > 0.6f && on && o->state == 0 && fmodf(o->anim, 3.0f) < dt) o->vel.z = RandRange(-1.5f, 1.5f);
                o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                o->yaw = atan2f(o->vel.x, o->vel.z);
                break;
            case HAP_SPRINKLER:
                if (!on && h->t > 1.0f) o->h = fmaxf(0.0f, o->h - dt * 0.3f);
                break;
            case HAP_FLASH:
                if (o->t > 0.15f) o->on = false;
                break;
            case HAP_GULL: {
                if (o->state == 0) {   // 球をねらって急降下
                    Vector3 tgt = b->active && on && b->lastHitter != HITTER_NONE ? Vector3Add(b->pos, Vector3Scale(b->vel, 0.12f)) : (Vector3){ 0.0f, 3.0f, (float)h->side * 3.0f };
                    Vector3 d = Vector3Subtract(tgt, o->pos);
                    float l = Vector3Length(d);
                    Vector3 want = Vector3Scale(d, 15.0f / fmaxf(l, 0.01f));
                    o->vel = Vector3Add(o->vel, Vector3Scale(Vector3Subtract(want, o->vel), fminf(1.0f, dt * 4.0f)));
                    if (o->t > 4.0f || !on) { o->state = 2; o->vel = (Vector3){ o->vel.x, 6.0f, o->vel.z }; }
                } else o->vel.y += 2.0f * dt;
                o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                o->yaw = atan2f(o->vel.x, o->vel.z);
            } break;
            case HAP_DOG: {
                if (on && o->t < 5.5f && b->active) {   // 球の真下へ走る
                    Vector3 d = { b->pos.x - o->pos.x, 0.0f, b->pos.z - o->pos.z };
                    float l = Vector3Length(d);
                    Vector3 want = l > 0.3f ? Vector3Scale(d, 7.0f / l) : (Vector3){ 0 };
                    o->vel = Vector3Add(o->vel, Vector3Scale(Vector3Subtract(want, o->vel), fminf(1.0f, dt * 3.0f)));
                } else {   // 帰っていく
                    float sx = o->pos.x >= 0.0f ? 1.0f : -1.0f;
                    o->vel = Vector3Add(o->vel, Vector3Scale(Vector3Subtract((Vector3){ sx * 7.0f, 0, 0 }, o->vel), fminf(1.0f, dt * 3.0f)));
                }
                o->pos = Vector3Add(o->pos, Vector3Scale(o->vel, dt));
                if (Vector3Length(o->vel) > 0.2f) o->yaw = atan2f(o->vel.x, o->vel.z);
            } break;
        }
        if (Gone(o)) o->on = false;
        if (o->on) any = true;
    }
    bool fx = h->flash > 0.01f || h->dark > 0.01f || h->shake > 0.01f || fabsf(h->wind.x) > 0.01f;
    if (!any && !fx && h->t >= h->dur) h->live = false;
    if (!any && !fx && h->over && h->kind != HAP_SPRINKLER) h->live = false;
    if (!h->live) gHapWind = (Vector3){ 0 };
}

// 球が当たって跳ね返る。n：物の外向き、ov：物の速さ、e：はね返りの強さ
static bool Deflect(Ball *b, Vector3 n, Vector3 ov, float e)
{
    Vector3 rel = Vector3Subtract(b->vel, ov);
    float vn = Vector3DotProduct(rel, n);
    if (vn >= 0.0f) return false;
    rel = Vector3Subtract(rel, Vector3Scale(n, (1.0f + e) * vn));
    rel = Vector3Scale(rel, 0.85f);
    rel.x += RandRange(-0.6f, 0.6f); rel.z += RandRange(-0.6f, 0.6f);
    b->vel = Vector3Add(rel, ov);
    b->spin = Vector3Scale(b->spin, 0.35f);
    return true;
}

bool HapBallStep(const Ball *prev, Ball *b)
{
    Happen *h = &gHap;
    if (!h->live || h->over || !b->active || b->lastHitter == HITTER_NONE) return false;
    bool hit = false;
    // 弾んだ瞬間：水たまり・地震・転がってきた球
    if (b->bounces > prev->bounces) {
        if (h->kind == HAP_SPRINKLER && h->wetR > 0.2f && Vector2Length((Vector2){ b->pos.x - h->wet.x, b->pos.z - h->wet.z }) < h->wetR) {
            b->vel.y *= 0.5f; b->vel.x *= 1.08f; b->vel.z *= 1.08f;   // 濡れたところは低く滑る
            b->spin = Vector3Scale(b->spin, 0.3f); hit = true;
        }
        if (h->kind == HAP_QUAKE && h->shake > 0.25f) {
            float a = RandRange(-0.45f, 0.45f), c = cosf(a), s = sinf(a);
            float vx = b->vel.x * c - b->vel.z * s, vz = b->vel.x * s + b->vel.z * c;
            b->vel.x = vx; b->vel.z = vz; b->vel.y *= RandRange(0.55f, 1.6f); hit = true;
        }
        if (h->kind == HAP_STRAY && h->o[0].on && Vector2Length((Vector2){ b->pos.x - h->o[0].pos.x, b->pos.z - h->o[0].pos.z }) < 0.35f) {
            b->vel.y = fmaxf(b->vel.y, RandRange(2.5f, 5.0f)); b->vel.x += RandRange(-3.0f, 3.0f); b->vel.z *= 0.6f;   // ボールの上に落ちて、変な方へ跳ねる
            h->o[0].vel = (Vector3){ RandRange(-4.0f, 4.0f), 0.0f, RandRange(-3.0f, 3.0f) };
            hit = true;
        }
    }
    for (int i = 0; i < HAP_OBJS && !hit; i++) {
        HapObj *o = &h->o[i];
        if (!o->on) continue;
        if (h->kind == HAP_GULL && o->state == 0) {   // カモメ：球をつつく
            if (Vector3Distance(o->pos, b->pos) < 0.5f && b->pos.y > 0.8f) {
                b->vel.y = fmaxf(b->vel.y, 0.0f) + RandRange(2.5f, 4.5f);
                b->vel.x += RandRange(-3.0f, 3.0f); b->vel.z *= RandRange(0.6f, 0.85f);
                b->spin = Vector3Scale(b->spin, 0.3f);
                o->state = 2; o->vel = (Vector3){ o->vel.x * 0.5f, 7.0f, o->vel.z * 0.5f };
                hit = true;
            }
            continue;
        }
        if (!o->solid) continue;
        if (h->kind == HAP_PIGEONS && o->state != 1) continue;
        if (h->kind == HAP_BALLOONS && o->state != 0) continue;
        if (o->h > 0.0f) {   // 円柱（マスコット・犬・ハト）
            Vector3 d = { b->pos.x - o->pos.x, 0.0f, b->pos.z - o->pos.z };
            float l = Vector3Length(d);
            if (l < o->r + BALL_R && b->pos.y < o->pos.y + o->h + BALL_R && b->pos.y > o->pos.y - BALL_R) {
                Vector3 n = l > 0.001f ? Vector3Scale(d, 1.0f / l) : (Vector3){ 0, 0, 1 };
                if (b->pos.y > o->pos.y + o->h - 0.08f && b->vel.y < 0.0f) n = (Vector3){ 0, 1, 0 };   // 頭の上で跳ねた
                float e = h->kind == HAP_MASCOT ? 0.35f : 0.45f;
                if (Deflect(b, n, o->vel, e)) {
                    if (n.y < 0.5f) { b->pos.x = o->pos.x + n.x * (o->r + BALL_R + 0.01f); b->pos.z = o->pos.z + n.z * (o->r + BALL_R + 0.01f); }
                    hit = true;
                    if (h->kind == HAP_MASCOT) { o->state = 1; o->t = 0.0f; }
                    if (h->kind == HAP_DOG) { o->t = 9.0f; }   // 驚いて逃げる
                    if (h->kind == HAP_PIGEONS) for (int k = 0; k < HAP_OBJS; k++) if (h->o[k].on && h->o[k].state == 1) {   // みんな飛んでいく
                        h->o[k].state = 2; h->o[k].vel = (Vector3){ RandRange(-3, 3), 5.0f, RandRange(-3, 3) };
                    }
                }
            }
        } else {             // 球（ビーチボール・傘・風船・転がってきた球）
            Vector3 d = Vector3Subtract(b->pos, o->pos);
            float l = Vector3Length(d), rr = o->r + BALL_R;
            if (h->kind == HAP_STRAY) rr = BALL_R * 2.5f;
            if (l < rr) {
                Vector3 n = l > 0.001f ? Vector3Scale(d, 1.0f / l) : (Vector3){ 0, 1, 0 };
                float e = h->kind == HAP_BEACH ? 0.6f : h->kind == HAP_BALLOONS ? 0.2f : 0.45f;
                if (Deflect(b, n, o->vel, e)) {
                    b->pos = Vector3Add(o->pos, Vector3Scale(n, rr + 0.01f));
                    if (b->pos.y < BALL_R) b->pos.y = BALL_R;
                    o->vel = Vector3Add(o->vel, Vector3Scale(n, -2.5f));   // 物も押される
                    if (h->kind == HAP_BALLOONS) { o->state = 1; o->t = 0.0f; }
                    hit = true;
                }
            }
        }
    }
    if (hit) {
        h->hits++; h->replan = true;
        snprintf(h->msg, sizeof(h->msg), "%s", HapHitMsg(h->kind));
    }
    return hit;
}

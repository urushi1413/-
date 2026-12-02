// SWEET SPOT — 保存するファイルを、ブラウザ版ではブラウザの保存場所（localStorage）にも写す
//   ブラウザ版のファイルはメモリの中（MEMFS）なので、ページを閉じると消える。読む前に localStorage から戻し、書いた後に写す
#include "game.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

// 読む前に呼ぶ：ブラウザ版なら localStorage の中身をファイルに書き戻す（パソコン版は何もしない）
void StoreRestore(const char *file)
{
#ifdef __EMSCRIPTEN__
    EM_ASM({ try { var k = 'sweetspot_' + UTF8ToString($0); var v = localStorage.getItem(k);
                   if (v !== null) FS.writeFile(UTF8ToString($0), v); } catch (e) {} }, file);
#else
    (void)file;
#endif
}

// 書いて閉じた後に呼ぶ：ブラウザ版ならファイルの中身を localStorage に写す
void StorePersist(const char *file)
{
#ifdef __EMSCRIPTEN__
    EM_ASM({ try { var f = UTF8ToString($0);
                   localStorage.setItem('sweetspot_' + f, FS.readFile(f, { encoding: 'utf8' })); } catch (e) {} }, file);
#else
    (void)file;
#endif
}

// ---- セーブの置き場所（パソコン版）：ユーザーのフォルダ。ゲームのフォルダ（dist）を作り直してもセーブが消えないように ----
//   Windows：%APPDATA%\SweetSpot　Mac：~/Library/Application Support/SweetSpot　Linux：~/.local/share/sweetspot
//   前のバージョンのセーブ（ゲームのフォルダにあるもの）は、初めて使うときに写してくる。ブラウザ版は今まで通り（名前そのまま）
#ifndef __EMSCRIPTEN__
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#define SEP "\\"
#else
#define MKDIR(p) mkdir(p, 0755)
#define SEP "/"
#endif
static const char *SaveDir(void)
{
    static char dir[512]; static int state = 0;   // 0 まだ 1 あり 2 使えない（ゲームのフォルダに置く）
    if (state) return state == 1 ? dir : NULL;
    state = 2;
#ifdef _WIN32
    const char *base = getenv("APPDATA");
    if (base && *base) { snprintf(dir, sizeof(dir), "%s\\SweetSpot", base); MKDIR(dir); }
    else return NULL;
#elif defined(__APPLE__)
    const char *home = getenv("HOME");
    if (home && *home) { snprintf(dir, sizeof(dir), "%s/Library/Application Support/SweetSpot", home); MKDIR(dir); }
    else return NULL;
#else
    const char *xdg = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    if (xdg && *xdg) snprintf(dir, sizeof(dir), "%s/sweetspot", xdg);
    else if (home && *home) { char mid[480]; snprintf(mid, sizeof(mid), "%s/.local", home); MKDIR(mid); snprintf(mid, sizeof(mid), "%s/.local/share", home); MKDIR(mid); snprintf(dir, sizeof(dir), "%s/.local/share/sweetspot", home); }
    else return NULL;
    MKDIR(dir);
#endif
    struct stat st;
    if (stat(dir, &st) != 0) return NULL;
    state = 1;
    return dir;
}
static void CopyIfMissing(const char *from, const char *to)
{
    FILE *t = fopen(to, "rb"); if (t) { fclose(t); return; }
    FILE *f = fopen(from, "rb"); if (!f) return;
    FILE *o = fopen(to, "wb"); if (!o) { fclose(f); return; }
    char buf[8192]; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) fwrite(buf, 1, n, o);
    fclose(f); fclose(o);
    char moved[600]; snprintf(moved, sizeof(moved), "%s.moved", from); rename(from, moved);   // 写したら古い方は名前を変える（消したセーブがよみがえらないように）
}
#endif
const char *SaveFile(const char *name)
{
#ifdef __EMSCRIPTEN__
    return name;
#else
    const char *dir = SaveDir();
    if (!dir) return name;
    static char ring[8][600]; static int k = 0;
    char *out = ring[k]; k = (k + 1) % 8;
    snprintf(out, 600, "%s" SEP "%s", dir, name);
    CopyIfMissing(name, out);   // 前のバージョン：ゲームのフォルダにあったセーブを引き継ぐ
    return out;
#endif
}

// 画像（新聞の一面・キャリアカード）を保存する場所：ピクチャの中の SweetSpot。作れなければセーブの場所
const char *PhotoDir(void)
{
#ifdef __EMSCRIPTEN__
    return NULL;
#else
    static char dir[600]; static int state = 0;
    if (state) return state == 1 ? dir : NULL;
    state = 2;
#ifdef _WIN32
    const char *home = getenv("USERPROFILE");
    if (home && *home) { char p[560]; snprintf(p, sizeof(p), "%s\\Pictures", home); MKDIR(p); snprintf(dir, sizeof(dir), "%s\\SweetSpot", p); MKDIR(dir); }
#else
    const char *home = getenv("HOME");
    if (home && *home) { char p[560]; snprintf(p, sizeof(p), "%s/Pictures", home); MKDIR(p); snprintf(dir, sizeof(dir), "%s/SweetSpot", p); MKDIR(dir); }
#endif
    struct stat st;
    if (dir[0] && stat(dir, &st) == 0) { state = 1; return dir; }
    const char *sd = SaveDir(); if (sd) { snprintf(dir, sizeof(dir), "%s", sd); state = 1; return dir; }
    return NULL;
#endif
}

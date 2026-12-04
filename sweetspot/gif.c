// SWEET SPOT — リプレイを GIF に書く（SNS 用）。外のライブラリは使わない
//   色は決まった 252 色（赤 6・緑 7・青 6 段）に、4×4 の網目のディザで寄せる。1 コマずつ LZW で圧縮して、すぐファイルに書く（メモリにためない）
//   LZW の書き方は、広く使われている gif.h（Charlie Tangora、パブリックドメイン）と同じ手順
#include "game.h"
#include <string.h>

static FILE *gf = NULL;
static int gW, gH, gFrames;
static unsigned char gBlk[256];
static int gBlkN;
static unsigned int gBits;
static int gBitN;

static void PutByte(unsigned char b)
{
    gBlk[gBlkN++] = b;
    if (gBlkN == 255) { fputc(255, gf); fwrite(gBlk, 1, 255, gf); gBlkN = 0; }
}
static void PutCode(int code, int size)
{
    gBits |= (unsigned int)code << gBitN; gBitN += size;
    while (gBitN >= 8) { PutByte((unsigned char)(gBits & 255)); gBits >>= 8; gBitN -= 8; }
}
static void FlushBlocks(void)
{
    if (gBitN > 0) PutByte((unsigned char)(gBits & 255));
    gBits = 0; gBitN = 0;
    if (gBlkN) { fputc(gBlkN, gf); fwrite(gBlk, 1, gBlkN, gf); gBlkN = 0; }
    fputc(0, gf);
}

#define HSIZE 5003
static int   hKey[HSIZE];
static short hCode[HSIZE];
static void Lzw(const unsigned char *px, int n)
{
    const int minSize = 8, clearCode = 256;
    fputc(minSize, gf);
    int codeSize = minSize + 1, maxCode = clearCode + 1, cur = -1;
    memset(hKey, 0xff, sizeof(hKey));
    PutCode(clearCode, codeSize);
    for (int i = 0; i < n; i++) {
        int c = px[i];
        if (cur < 0) { cur = c; continue; }
        int key = (cur << 8) | c, h = (int)(((unsigned int)key * 2654435761u) % HSIZE);
        while (hKey[h] != -1 && hKey[h] != key) h = (h + 1) % HSIZE;
        if (hKey[h] == key) { cur = hCode[h]; continue; }
        PutCode(cur, codeSize);
        hKey[h] = key; hCode[h] = (short)++maxCode;
        if (maxCode >= (1 << codeSize)) codeSize++;
        if (maxCode == 4095) {
            PutCode(clearCode, codeSize);
            memset(hKey, 0xff, sizeof(hKey));
            codeSize = minSize + 1; maxCode = clearCode + 1;
        }
        cur = c;
    }
    PutCode(cur, codeSize);
    PutCode(clearCode, codeSize);
    PutCode(clearCode + 1, minSize + 1);
    FlushBlocks();
}

static void Put16(int v) { fputc(v & 255, gf); fputc((v >> 8) & 255, gf); }

bool GifBegin(const char *path, int w, int h)
{
    if (gf) fclose(gf);
    gf = fopen(path, "wb");
    if (!gf) return false;
    gW = w; gH = h; gFrames = 0; gBlkN = 0; gBits = 0; gBitN = 0;
    fwrite("GIF89a", 1, 6, gf);
    Put16(w); Put16(h);
    fputc(0xF7, gf); fputc(0, gf); fputc(0, gf);   // 256 色の色表、背景 0
    for (int i = 0; i < 256; i++) {   // 色表：赤 6・緑 7・青 6 段（252 色）＋黒
        unsigned char r = 0, g = 0, b = 0;
        if (i < 252) { r = (unsigned char)(i / 42 * 51); g = (unsigned char)((i / 6) % 7 * 255 / 6); b = (unsigned char)(i % 6 * 51); }
        fputc(r, gf); fputc(g, gf); fputc(b, gf);
    }
    // くり返して再生（NETSCAPE2.0）
    fputc(0x21, gf); fputc(0xFF, gf); fputc(11, gf); fwrite("NETSCAPE2.0", 1, 11, gf); fputc(3, gf); fputc(1, gf); Put16(0); fputc(0, gf);
    return true;
}

// img：どの大きさでもよい（gW×gH に縮める）。delayCs：このコマを出す時間（1/100 秒）
void GifFrame(Image img, int delayCs)
{
    if (!gf) return;
    Image c = ImageCopy(img);
    ImageFormat(&c, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (c.width != gW || c.height != gH) ImageResize(&c, gW, gH);
    static const int BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    unsigned char *idx = (unsigned char *)MemAlloc(gW * gH);
    const unsigned char *p = (const unsigned char *)c.data;
    for (int y = 0; y < gH; y++) for (int x = 0; x < gW; x++) {
        const unsigned char *q = p + 4 * (y * gW + x);
        float d = (BAYER[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.0f - 0.5f;   // -0.5〜0.5
        int r = (int)(q[0] / 51.0f + d * 0.9f + 0.5f), g = (int)(q[1] / 42.5f + d * 0.9f + 0.5f), b = (int)(q[2] / 51.0f + d * 0.9f + 0.5f);
        r = r < 0 ? 0 : r > 5 ? 5 : r; g = g < 0 ? 0 : g > 6 ? 6 : g; b = b < 0 ? 0 : b > 5 ? 5 : b;
        idx[y * gW + x] = (unsigned char)(r * 42 + g * 6 + b);
    }
    UnloadImage(c);
    fputc(0x21, gf); fputc(0xF9, gf); fputc(4, gf); fputc(0, gf); Put16(delayCs); fputc(0, gf); fputc(0, gf);   // コマの時間
    fputc(0x2C, gf); Put16(0); Put16(0); Put16(gW); Put16(gH); fputc(0, gf);
    Lzw(idx, gW * gH);
    MemFree(idx);
    gFrames++;
}

bool GifEnd(void)
{
    if (!gf) return false;
    fputc(0x3B, gf);
    bool ok = fclose(gf) == 0 && gFrames > 0;
    gf = NULL;
    return ok;
}
bool GifRecording(void) { return gf != NULL; }

// ブラウザ版：作った GIF をダウンロードさせる（パソコン版は何もしない。ピクチャの SweetSpot に書いてある）
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
void GifDownload(const char *path)
{
    EM_ASM({ try { var n = UTF8ToString($0); var d = FS.readFile(n); var a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([d], { type: 'image/gif' })); a.download = n; a.click(); FS.unlink(n); } catch (e) {} }, path);
}
#else
void GifDownload(const char *path) { (void)path; }
#endif

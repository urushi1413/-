// season.c の WrapText（ニュースの折り返し）を、いろいろな文・字の大きさ・幅で大量に試す（落ちない・止まらないか）
//   gcc で main.c と season.c を取り込んで作る（Makefile の wrap-test）
#define main sweetspot_main
#include "../main.c"
#undef main
#include "../season.c"
int main(void)
{
    SetTraceLogLevel(LOG_WARNING); SetConfigFlags(FLAG_WINDOW_HIDDEN); InitWindow(400, 300, "wrap test"); UiFontsReady();
    const char *T[] = { "SYDNEY OPEN heads into the FIRST ROUND: Cristian Arroyo still the favourite",
                        "Cinderella story: #100 DRAGOVIC wins GOLD COAST INTERNATIONAL and more words here to wrap around",
                        "シドニーオープンが開幕。優勝候補は Cristian Arroyo と Julian Seiler だ。\n「先に慣れた方が勝つ」",
                        "a b c d e f g h i j k l m n o p", "     spaces   everywhere    ", "Supercalifragilisticexpialidocious word" };
    long n = 0;
    for (int t = 0; t < 6; t++) for (int f = 0; f < UF_COUNT; f++) for (float px = 10; px <= 60; px += 1.0f) for (float w = 5; w <= 1500; w += 3.0f) { WrapText((UiFontId)f, T[t], 0, 0, px, w, px * 1.2f, WHITE, false); n++; }
    printf("WrapText ok: %ld calls\n", n);
    CloseWindow(); return 0;
}

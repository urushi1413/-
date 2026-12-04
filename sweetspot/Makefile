# raylib がインストール済みの前提（pkg-config / Homebrew / w64devkit など）
CC     ?= gcc
CFLAGS ?= -std=c99 -Wall -O2
TARGET  = sweetspot

ifeq ($(OS),Windows_NT)
    # raylib の Windows インストーラーを入れた場合の場所（違う場所なら make RAYLIB_PATH=... で指定）
    RAYLIB_PATH ?= C:/raylib/raylib/src
    CFLAGS += -I$(RAYLIB_PATH)
    LIBS = -L$(RAYLIB_PATH) -lraylib -lopengl32 -lgdi32 -lwinmm -limm32
    TARGET := $(TARGET).exe
else
    UNAME := $(shell uname -s)
    ifeq ($(UNAME),Darwin)
        LIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
    else
        LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    endif
endif

# 売る版：make SALE=1（実在の選手・大会に似せた名前・身長の表示・ルーティン・決まったしぐさ・大会名を架空のものに）
ifeq ($(SALE),1)
    CFLAGS += -DSALE_BUILD
    TARGET := sweetspot_sale$(suffix $(TARGET))
    ifeq ($(OS),Windows_NT)
        # 配る exe：必要な部品を exe に全部入れる（ほかのパソコンで DLL が見つからないと言われないように）、コンソールの窓を出さない
        LIBS += -static -mwindows
    endif
endif

# 版の印（表紙に出す）：コミットの短い番号・コミットの日時・ブランチ（claude/ は省く）。手元に変更があれば + を付ける。git がなければ unknown
GIT_ID     := $(shell git log -1 "--format=%h %cd" "--date=format-local:%m/%d %H:%M" 2>/dev/null)
GIT_BRANCH := $(patsubst claude/%,%,$(shell git rev-parse --abbrev-ref HEAD 2>/dev/null))
GIT_DIRTY  := $(if $(shell git status --porcelain --untracked-files=no 2>/dev/null),+,)
BUILD_ID   := $(if $(GIT_ID),$(GIT_ID)$(GIT_DIRTY)  $(GIT_BRANCH),unknown)
VERFLAGS    = -DBUILD_ID='"$(BUILD_ID)"'

SRC = main.c body_model.c parts_model.c player.c input.c audio.c data.c physics.c shots.c serve.c render.c ai.c score.c assist.c playlog.c platform_ime.c tour.c replay.c matchlog.c lang.c demo.c events.c touch.c storage.c career.c coach.c ui_kit.c season.c gif.c

$(TARGET): $(SRC) game.h ja_glyphs.h news_text.h news_comments.h news_career.h
	$(CC) $(CFLAGS) $(VERFLAGS) $(SRC) -o $(TARGET) $(LIBS)

clean:
	rm -f sweetspot sweetspot.exe sweetspot_sale sweetspot_sale.exe ai_vs_ai season_test wrap_test
	rm -rf web/out web/mobile web/mobile_demo web/demo build

# AI 同士の試合でバランスを確認する（画面なし。raylib のヘッダだけ使う）
RAYLIB_INC ?= /usr/local/include
sim: tools/ai_vs_ai.c $(SRC) game.h
	$(CC) -std=c99 -O2 -DRAYMATH_STATIC_INLINE -I$(RAYLIB_INC) tools/ai_vs_ai.c -o ai_vs_ai -lm -Wl,--unresolved-symbols=ignore-all
	./ai_vs_ai


# シーズンのキャリアを画面なしで何年も回して確かめる（セーブ・お金・年の変わり目）。画面も撮る（shot_*.png）
season-test: tools/season_test.c $(SRC) game.h news_career.h
	$(CC) $(CFLAGS) -Wno-unused-function $(VERFLAGS) tools/season_test.c $(filter-out main.c,$(SRC)) -o season_test $(LIBS)
	mkdir -p build/season_save
	HOME=$(CURDIR)/build/season_save XDG_DATA_HOME=$(CURDIR)/build/season_save APPDATA=$(CURDIR)/build/season_save ./season_test   # セーブは build/ の中に（本物の記録を書き換えない）

# ニュースの折り返し（WrapText）を大量の文・大きさ・幅で試す（落ちない・止まらないか。AddressSanitizer つき）
wrap-test: tools/wrap_test.c $(SRC) game.h
	$(CC) -std=c99 -O1 -g -fsanitize=address -Wno-unused-function tools/wrap_test.c $(filter-out main.c season.c,$(SRC)) -o wrap_test $(LIBS)
	./wrap_test

# 配る形を作る：売る版を作って、dist/SweetSpot に exe・音・フォント・クレジット・遊び方をまとめ、zip にする
#   Windows：dist/SweetSpot_Windows.zip（PowerShell を使う）。Mac / Linux：dist/SweetSpot_<OS>.zip（zip があれば）
dist:
	$(MAKE) SALE=1
ifeq ($(OS),Windows_NT)
	powershell -NoProfile -ExecutionPolicy Bypass -File tools/make_dist.ps1
else
	sh tools/make_dist.sh
endif

# ブラウザ版（体験版）：make web（emsdk を入れて emsdk_env を読み込んでから。raylib をブラウザ向けに作った libraylib.a が要る）
#   WEB_RAYLIB に raylib の src（PLATFORM_WEB で make したもの）を指定する。web/ に index.html・.js・.wasm・.data ができる
#   勝利の証明コードの秘密の鍵は web/demo_secret.txt（なければ作る。リポジトリには入れない。なくすとコードを確かめられないので保管する）
WEB_RAYLIB ?= ../raylib/src
web/demo_secret.txt:
	python3 -c "import secrets; print(secrets.token_hex(16))" > web/demo_secret.txt
web: $(SRC) game.h ja_glyphs.h web/shell.html web/demo_secret.txt
	mkdir -p web/out
	sh tools/stage_web_sounds.sh
	emcc -std=gnu99 -O2 -Wall $(VERFLAGS) -DSALE_BUILD -DDEMO_BUILD -DDEMO_SECRET=\"$(shell cat web/demo_secret.txt 2>/dev/null)\" -DPLATFORM_WEB -I$(WEB_RAYLIB) $(SRC) $(WEB_RAYLIB)/libraylib.a -o web/out/index.html \
	    -sUSE_GLFW=3 -sASYNCIFY -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 -sSTACK_SIZE=1048576 -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=HEAPF32,FS \
	    --shell-file web/shell.html --preload-file build/web_sounds@sounds --preload-file fonts --preload-file models --exclude-file models/players --exclude-file fonts/ui

# スマホ版（ブラウザ）：make mobile。タイブレークの試合だけ、画面を触る操作、売る版の名前。web/mobile/ にできる
#   メモリは始めから 160MB（128MB だと読み込みの途中で 154MB に増やしていた。途中で増やさない。前は効果音を 3 回ずつ丸ごと読んで 265MB まで増え、iPhone の Safari で落ちていたらしい）
mobile: $(SRC) game.h ja_glyphs.h web/shell_mobile.html
	mkdir -p web/mobile
	sh tools/stage_web_sounds.sh
	emcc -std=gnu99 -O2 -Wall $(VERFLAGS) -DSALE_BUILD -DMOBILE_BUILD -DPLATFORM_WEB -I$(WEB_RAYLIB) $(SRC) $(WEB_RAYLIB)/libraylib.a -o web/mobile/index.html \
	    -sUSE_GLFW=3 -sASYNCIFY -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=167772160 -sSTACK_SIZE=1048576 -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=HEAPF32,FS \
	    --shell-file web/shell_mobile.html --preload-file build/web_sounds@sounds --preload-file fonts --preload-file models --exclude-file models/players

# ブラウザの体験版（itch.io などに置く）：make web-demo。開いた端末で操作を切り替える（指で触る画面ならスマホ版、マウスなら PC 版の操作）。
#   体験版の制限と勝利の証明コードは make web と同じ（鍵は web/demo_secret.txt）。画面はスマホ版と同じ shell_mobile.html。web/demo/ にできる
#   シーズン（1 年目まで）があるので fonts/ui も入れる（コマンドの行にコメントを書くと、Windows で化けて表示される）
web-demo: $(SRC) game.h ja_glyphs.h web/shell_mobile.html web/demo_secret.txt
	mkdir -p web/demo
	sh tools/stage_web_sounds.sh
	emcc -std=gnu99 -O2 -Wall $(VERFLAGS) -DSALE_BUILD -DWEB_AUTO -DDEMO_BUILD -DDEMO_SECRET=\"$(shell cat web/demo_secret.txt 2>/dev/null)\" -DPLATFORM_WEB -I$(WEB_RAYLIB) $(SRC) $(WEB_RAYLIB)/libraylib.a -o web/demo/index.html \
	    -sUSE_GLFW=3 -sASYNCIFY -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=167772160 -sSTACK_SIZE=1048576 -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=HEAPF32,FS \
	    --shell-file web/shell_mobile.html --preload-file build/web_sounds@sounds --preload-file fonts --preload-file models --exclude-file models/player.blend

# スマホ版の体験版（ブラウザ）：make mobile-demo。スマホ版に体験版の制限（タイブレークの試合 DEMO_MATCHES 回）と勝利の証明コードを入れる。web/mobile_demo/ にできる
#   勝利の証明コードの鍵は make web と同じ web/demo_secret.txt（なくすとコードを確かめられないので保管する）
mobile-demo: $(SRC) game.h ja_glyphs.h web/shell_mobile.html web/demo_secret.txt
	mkdir -p web/mobile_demo
	sh tools/stage_web_sounds.sh
	emcc -std=gnu99 -O2 -Wall $(VERFLAGS) -DSALE_BUILD -DMOBILE_BUILD -DDEMO_BUILD -DDEMO_SECRET=\"$(shell cat web/demo_secret.txt 2>/dev/null)\" -DPLATFORM_WEB -I$(WEB_RAYLIB) $(SRC) $(WEB_RAYLIB)/libraylib.a -o web/mobile_demo/index.html \
	    -sUSE_GLFW=3 -sASYNCIFY -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=167772160 -sSTACK_SIZE=1048576 -sFORCE_FILESYSTEM=1 -sEXPORTED_RUNTIME_METHODS=HEAPF32,FS \
	    --shell-file web/shell_mobile.html --preload-file build/web_sounds@sounds --preload-file fonts --preload-file models --exclude-file models/players --exclude-file fonts/ui

.PHONY: dist clean sim web mobile mobile-demo web-demo

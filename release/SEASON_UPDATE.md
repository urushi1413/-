# シーズンモード公開のまとめ（お知らせの下書き）

実在の選手名・大会名は、どの文にも書かない（売る版は架空の名前）。

## 公開の手順

1. Windows で `git pull` → `make dist`（版の表示なし・`dist\SweetSpot_Windows.zip`）
2. 別のパソコンで zip を展開して確かめる：起動 → タイトルの「シーズン」→ 1 大会出る → 記者会見 → ニュース → 次の週 → 保存して終了 → 続きから
3. itch.io の製品版のページ：Uploads の zip を差し替え、説明文を `sweetspot/dist_files/STORE_PAGE.md` の新しい文に
4. devlog（下の文）を出す。スクリーンショット：ホーム・ニュース（写真つき）・記者会見・年末の表彰・新聞の一面の画像（ニュースで F）
5. X に動画つきで投稿（英語は日本時間の深夜 0〜4 時、日本語は夜 20〜23 時）

## 体験版（ブラウザ）

シーズンの 1 年目まで遊べる（21 大会・年末の表彰まで）。表彰の画面の「2 年目からは製品版で」とタイトルの「製品版を見る」から itch.io の製品版へ。
パソコンのブラウザだけ（スマホ・タブレットではタイトルにシーズンが出ない）。体験版のセーブはブラウザの中なので、製品版には引き継げない。

作り直し：`make web-demo`（いつもの `web/demo_secret.txt` がある所で。ない所で作ると新しい鍵になり、勝利の証明コードが合わなくなる）→ `web/demo` の 4 つを zip にして体験版のページに上げる。
シーズンの画面のフォント（fonts/ui、約 4MB）が入るので、前より少し重い（index.data 約 28MB）。

## 中身（短く）

世界ランキング 100 位から始まるキャリアモード。何年でも続けられる。

- **1 年 21 大会**：グランドスラム・マスターズ・500・年末のファイナル。出る大会と休む週は自分で決める
- **100 人のランキング**：予選とシード。ほかの選手も全部の大会で戦う。去年のポイントを守る
- **ニュース**：試合ごとに記事と写真、読者のコメント。逆転・完敗・ベーグル・マッチポイントを何本もしのいだ…で記事が変わる
- **記者会見**：大事な試合のあとに答えを選ぶ。挑発すれば次は因縁の対決
- **評判**：ラケット破壊や観客席へのボールで下がる。スポンサーも観客も見ている
- **お金とチーム**：賞金・遠征費・スポンサー。コーチ・トレーナー・分析担当（相手の弱点がわかり、作戦が効く）
- **同期のライバル**：同じ年にデビューした選手が毎年強くなって、何度も立ちはだかる
- **地元の大会**：自分の国の大会は大声援
- **年をとる**：選手は引退し、新人が現れる。あなたも 30 歳を越えると衰え、好きな時に引退できる
- **年末の表彰と 1 年のハイライト映像**、実績 18 個、歴代記録
- **偉人**：引退した名選手と過去のあなたは、セーブを消しても残る。次のキャリアでエキシビション対戦
- **見どころだけプレイ**：ブレーク・セット・マッチポイントだけ自分で打ち、ほかは自動。長いキャリアも気軽に
- **画像で保存**：記事を新聞の一面に、キャリアをカードにして SNS へ

## devlog（日本語）

タイトル：**シーズンモード公開：世界 100 位から始まるキャリア**

SWEET SPOT にシーズンモード（キャリアモード）を追加しました。

世界ランキング 100 位から、1 年 21 大会のツアーを回ります。予選から這い上がり、ポイントを守り、年末のファイナルを目指す。疲れがたまったら休み、賞金でコーチを雇い、スポンサーと契約する。

試合のたびにニュースが出ます。マッチポイントを何本もしのいだ逆転勝ちも、0-6 の完敗も、ちゃんと記事になります。記者会見で相手を挑発すれば、次に当たったときは因縁の対決。ラケットを叩き壊せば評判が落ち、スポンサーが離れていきます。

同じ年にデビューした「同期のライバル」は、毎年強くなってあなたの前に現れます。選手たちは年をとって引退し、新人が現れ、あなたもいつか引退する。引退した名選手と過去のあなたは「偉人」として残り、次のキャリアで対戦できます。

長いキャリアでも疲れないように、ブレーク・セット・マッチポイントだけ自分で打つ「見どころだけプレイ」も入れました。

製品版（Windows）でタイトルの「シーズン」から遊べます。

## devlog (English)

Title: **Season mode is here: a career that starts at world #100**

SWEET SPOT now has a Season (career) mode.

Start at world #100 and play a 21-event tour. Fight through qualifying, defend your points and chase a place in the year-end Finals. Rest when you're tired, hire a coach with your prize money and sign with sponsors.

Every match makes the news. A comeback after saving five match points and a 0-6 thrashing get very different headlines. Taunt your opponent in the press room and your next meeting becomes a grudge match. Smash a racket and your reputation drops - and sponsors notice.

A rival who started in the same year as you gets better every season. Players age and retire, rookies arrive, and one day you retire too. Retired greats - including your past careers - live on as legends you can challenge in exhibitions.

For long careers there is a "key points only" option: play the break, set and match points yourself and let the rest be simulated.

Available now in the full Windows version: choose SEASON on the title screen.

## X の投稿（日本語）

1. 【アップデート】SWEET SPOT にシーズンモードを追加しました。世界 100 位から、1 年 21 大会。試合のたびにニュースが出て、記者会見で答えを選び、同期のライバルが毎年強くなる。何年でも続けられるテニスのキャリアです。 #インディーゲーム #テニス
2. マッチポイントを 4 本しのいで逆転勝ちすると、翌朝の新聞の一面になります（ニュースの記事はボタン 1 つで画像に）。SWEET SPOT のシーズンモード、公開しました。 #インディーゲーム #テニス

## X posts (English)

1. Season mode is live in SWEET SPOT: start at world #100, play 21 events a year, read the news after every match, face the press and watch your rookie-year rival grow. A tennis career that never has to end. #indiegame #tennis
2. Save 4 match points and win - and you're on the front page the next morning (one key turns any article into an image). SWEET SPOT's season mode is out now. #indiegame #tennis

## 動画の案（15〜30 秒・頭の 3 秒に一番いい場面）

- マッチポイントをしのぐ一球 → 新聞の一面「マッチポイント○本をしのいで大逆転」 → 記者会見の 3 択
- 年末の表彰（順位のグラフ）→ 1 年のハイライト映像
- 組み合わせ表で作戦を選ぶ → 地元の大声援 → 優勝

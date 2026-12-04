// SWEET SPOT — キャリアのニュースの型（記者会見・スポンサー・チーム・引退・新人・新しい年）。season.c が読み込む
//   置き換え：{SP} スポンサー {COACH} コーチ {LEFT} 引退した選手 {AGE} 年齢 {LT} 去年の優勝の数 {NO1} 去年の年末 1 位 {YEAR} 今年 {PREV} 去年 {GOALS} スポンサーの目標
static const NewsTpl NT_PRESS_HUMBLE[] = {
    { "{YOU}: \"{B} pushed me all the way\"", "{YOU}「{B}は最後まで手ごわかった」",
      "After beating {B} {SCORE} in the {MR} of {EV}, {YOU} had only kind words in the press room.\n\"{B} is a great player. Today a few points went my way, that's all,\" {YOU} said.\nThe modest answer went down well with fans in {CITY}.",
      "{EV}の{MR}で{B}に{SCORE}で勝った{YOU}は、記者会見で相手をたたえた。\n「{B}は素晴らしい選手。今日はいくつかのポイントがこちらに転んだだけ」と{YOU}。\n控えめな受け答えは{CITY}のファンにも好評だった。" },
    { "Respect first: {YOU} praises beaten {B}", "勝っても謙虚、{YOU}が{B}をたたえる",
      "\"I have a lot of respect for {B},\" said {YOU} after the {SCORE} win at {EV}. \"I had to play my best to get through.\"\nReporters noted the calm tone. {YOU} would not talk about the title: \"One match at a time.\"",
      "「{B}には敬意しかない。最高のプレーをしないと勝てなかった」。{EV}で{SCORE}の勝利を挙げた{YOU}はそう語った。\n落ち着いた口ぶりが印象的で、優勝については「1 試合ずつ」と話すにとどめた。" },
};
static const NewsTpl NT_PRESS_CONFIDENT[] = {
    { "{YOU}: \"Right now, nobody can beat me\"", "{YOU}「今の自分には誰も勝てない」",
      "Fresh from a {SCORE} win over {B} at {EV}, {YOU} did not hold back.\n\"I feel unbeatable right now. Whoever is next, I'll be ready,\" {YOU} told reporters.\nSome called it confidence, others called it arrogance. Either way, the quote travelled fast.",
      "{EV}で{B}を{SCORE}で破った{YOU}は、記者会見で強気な発言を連発した。\n「今の自分は負ける気がしない。次が誰でも準備はできている」\n自信と見るか、おごりと見るか。発言はすぐにネットで広まった。" },
    { "Bold words from {YOU} in {CITY}", "{CITY}で{YOU}が強気の発言",
      "\"I came here to win the title, not to make friends,\" said {YOU} after beating {B} in the {MR}.\nThe press room went quiet for a second. Then the questions started.",
      "「友だちを作りに来たんじゃない。優勝しに来た」。{MR}で{B}を下した{YOU}の言葉に、会見場は一瞬静まり返った。\nその後は質問が止まらなかった。" },
};
static const NewsTpl NT_PRESS_TAUNT[] = {
    { "{YOU} fires a warning shot", "{YOU}が挑発、因縁の火種に",
      "After the {SCORE} win over {B}, {YOU} turned to the next opponent with a smile: \"I'm not worried. It will be quick.\"\nThe comment was shown to the other camp within minutes. The next meeting now has an edge.",
      "{B}に{SCORE}で勝った{YOU}は、次の相手について笑みを浮かべて言った。「心配していない。すぐに終わらせる」\n発言は数分で相手陣営に伝わった。次の対戦は、ただの試合では済まなさそうだ。" },
    { "Trash talk at {EV}: {YOU} stirs it up", "{EV}で舌戦、{YOU}が火をつける",
      "\"Some players talk a lot. I prefer to win,\" said {YOU} in the press room at {COURT}.\nThe target of the remark was clear to everyone in the room. Expect a hostile atmosphere next time.",
      "「口が達者な選手もいる。自分は勝つ方が好きだ」。{COURT}の会見場で{YOU}はそう言い放った。\n誰に向けた言葉か、会場の全員がわかっていた。次の対戦は荒れた空気になりそうだ。" },
};
static const NewsTpl NT_PRESS_PRAISE[] = {
    { "{YOU} after defeat: \"{B} was better today\"", "敗れた{YOU}「今日は{B}が上だった」",
      "{YOU} lost {SCORE} to {B} in the {MR} of {EV}, but stayed gracious.\n\"No excuses. {B} played better on the big points. I'll learn from it,\" {YOU} said.\nThe dignified answer earned applause online.",
      "{EV}の{MR}で{B}に{SCORE}で敗れた{YOU}は、潔く負けを認めた。\n「言い訳はない。大事なポイントで{B}の方が上だった。ここから学ぶ」\n堂々とした受け答えに、ネットでは称賛の声が上がった。" },
    { "Gracious in defeat: {YOU} salutes {B}", "負けても潔く、{YOU}が{B}をたたえる",
      "\"Congratulations to {B}. I hope to meet again soon,\" said {YOU} after the loss in {CITY}.\nThe two shook hands warmly at the net, and the crowd stood up for both.",
      "「{B}におめでとうと言いたい。また近いうちに戦いたい」。{CITY}で敗れた{YOU}はそう話した。\nネット越しの握手は温かく、観客は二人に拍手を送った。" },
};
static const NewsTpl NT_PRESS_COMPLAIN[] = {
    { "{YOU} blasts the officials after loss", "敗れた{YOU}、判定に不満爆発",
      "\"That call changed the match. Everyone saw it,\" said {YOU} after the {SCORE} loss to {B} at {EV}.\n{YOU} also complained about the court and the balls. The {B} camp called it \"a poor loser's speech\".",
      "「あの判定で試合が変わった。みんな見ていたはずだ」。{EV}で{B}に{SCORE}で敗れた{YOU}は不満をぶちまけた。\nコートやボールにも文句を並べ、{B}の陣営は「負け惜しみ」と切り捨てた。" },
    { "Sour words from {YOU} in {CITY}", "{CITY}で{YOU}が不満、{B}陣営は反発",
      "{YOU} did not give {B} any credit after the {MR}: \"I lost that match myself. The conditions were a joke.\"\nThe comments did not go down well. A rematch would not be friendly.",
      "{MR}のあと、{YOU}は{B}の勝利を認めなかった。「自分で負けただけ。コンディションはひどかった」\n発言は反発を呼んだ。再戦が友好的なものになることはなさそうだ。" },
};
static const NewsTpl NT_PRESS_SHORT[] = {
    { "{YOU} keeps it short after loss", "敗れた{YOU}、会見はわずか 1 分",
      "After losing {SCORE} to {B}, {YOU} answered three questions with a few words each and left the room.\n\"I need to reset. That's it,\" were the only full sentences. Reporters were left with little to write.",
      "{B}に{SCORE}で敗れた{YOU}は、3 つの質問に短く答えただけで席を立った。\n「切り替える。以上」。記者たちに残されたのはその一言だけだった。" },
    { "Silent exit for {YOU} at {EV}", "{EV}、{YOU}が無言に近い退席",
      "{YOU} looked frustrated in the press room after the {MR} loss. \"Next question,\" {YOU} said twice, before leaving early.\nThe team later said {YOU} was \"just disappointed\".",
      "{MR}で敗れた{YOU}は、会見場でいらだちを隠さなかった。「次の質問を」と 2 度繰り返し、早々に退席した。\nチームはのちに「悔しかっただけ」と説明した。" },
};
static const NewsTpl NT_YOU_DEAL[] = {
    { "{YOU} signs with {SP}", "{YOU}、{SP}と契約",
      "{YOU} has signed a sponsorship deal with {SP} for the rest of the {YEAR} season.\n\"They believe in my tennis, and that means a lot,\" {YOU} said. The deal includes a bonus for one goal: {GOALS}.",
      "{YOU}が{SP}とスポンサー契約を結んだ。期間は{YEAR}年のシーズンの終わりまで。\n「自分のテニスを信じてくれた。それがうれしい」と{YOU}。契約には目標のボーナスがある。目標は「{GOALS}」。" },
    { "New partner: {SP} backs {YOU}", "{SP}が{YOU}を支援",
      "{SP} is the new sponsor of {YOU}. The logo will appear on the sleeve from {NEXT}.\nA spokesperson said: \"{YOU} is exactly the kind of player we want to grow with.\"",
      "{SP}が{YOU}の新しいスポンサーになった。{NEXT}から袖にロゴが入る。\n担当者は「{YOU}はまさに一緒に成長したい選手」と話した。" },
};
static const NewsTpl NT_YOU_DEALEND[] = {
    { "{SP} drops {YOU}", "{SP}、{YOU}との契約を打ち切り",
      "{SP} has ended its contract with {YOU} with immediate effect.\n\"Our values matter to us,\" the company said, pointing to {YOU}'s recent behaviour on court.\nIt is a costly lesson: the weekly payments stop today.",
      "{SP}が{YOU}とのスポンサー契約を即日打ち切った。\n「私たちは企業の価値観を大事にしている」と同社。最近のコートでの態度が理由とみられる。\n毎週の契約金は今日で止まる。高くついた教訓だ。" },
};
static const NewsTpl NT_YOU_TEAM[] = {
    { "{YOU} adds {COACH} to the team", "{YOU}、{COACH}をチームに迎える",
      "{YOU} has hired a new {COACH} ahead of {NEXT}.\n\"I want to get better every week, and I can't do it alone,\" {YOU} explained. The first sessions focused on the serve and on the return.",
      "{YOU}が{NEXT}を前に{COACH}を雇った。\n「毎週うまくなりたい。一人ではできない」と{YOU}。最初の練習ではサーブとリターンを重点的に見直した。" },
    { "{YOU} builds a team", "{YOU}、チームを強化",
      "There are new faces in {YOU}'s box. The team now includes a new {COACH}, and the plan is clear: more practice, smarter scheduling.\n\"It's an investment,\" {YOU} said. \"I hope it pays off.\"",
      "{YOU}の席に新しい顔ぶれが加わった。{COACH}を迎え、練習を増やし、大会の選び方も見直すという。\n「これは投資。実を結んでほしい」と{YOU}は話した。" },
};
static const NewsTpl NT_YOU_BROKE[] = {
    { "Money troubles: {YOU} lets the team go", "資金難、{YOU}がチームを解散",
      "Travel, hotels and coaching add up. With the bank account in the red, {YOU} has parted ways with the team.\n\"It's hard, but I have to be realistic,\" {YOU} said. Many players outside the top 50 know the feeling.",
      "遠征、ホテル、コーチ代。出費がかさみ、口座が赤字になった{YOU}がチームを解散した。\n「つらいが、現実を見ないといけない」と{YOU}。トップ50の外の多くの選手が知っている苦しさだ。" },
};
static const NewsTpl NT_RETIRE[] = {
    { "{LEFT} retires at {AGE}", "{LEFT}が引退、{AGE}歳",
      "{LEFT} has announced the end of a long career at the age of {AGE}.\n\"My body told me it was time. I'm proud of everything,\" {LEFT} wrote in a message to fans.\nTributes poured in from players across the tour.",
      "{LEFT}が{AGE}歳で現役を引退すると発表した。\n「体がもう時間だと言っている。すべてを誇りに思う」とファンに向けたメッセージに記した。\nツアーの多くの選手から感謝の言葉が寄せられた。" },
    { "End of an era: {LEFT} says goodbye", "ひとつの時代の終わり、{LEFT}が別れ",
      "After {LT} title{S} last season, {LEFT} ({AGE}) has decided to stop.\n\"I wanted to leave while I could still play well,\" {LEFT} said. A farewell ceremony is planned for {NEXT}.",
      "{LEFT}（{AGE}歳）がラケットを置く。昨季の優勝は {LT} 回。\n「まだいいプレーができるうちに去りたかった」と{LEFT}。{NEXT}でお別れのセレモニーが予定されている。" },
};
static const NewsTpl NT_ROOKIE[] = {
    { "One to watch: {A} ({AGE})", "注目の新人、{AGE}歳の{A}",
      "Coaches have been talking about {A} for months. At {AGE}, the newcomer joins the tour this season with big shots and no fear.\n\"I want to play the best players, that's why I'm here,\" {A} said.",
      "コーチたちが何か月も前から話題にしていた{A}が、{AGE}歳で今季からツアーに加わる。強打と怖いもの知らずが持ち味だ。\n「強い選手と戦いたい。そのためにここにいる」と{A}は話した。" },
    { "New faces on tour, led by {A}", "新しい顔ぶれ、筆頭は{A}",
      "A new generation is arriving. {A}, only {AGE}, is the highest-rated of this year's newcomers.\nVeterans are curious: \"Every year they hit harder,\" said one top-20 player.",
      "新しい世代がやってくる。今年の新人の中で最も評価が高いのが、まだ{AGE}歳の{A}だ。\nベテランも気にしている。「毎年、新人の球が強くなる」とトップ20のある選手は話した。" },
};
static const NewsTpl NT_NEWYEAR[] = {
    { "The {YEAR} season begins", "{YEAR}年のシーズンが開幕",
      "A new season starts in {CITY}. Last year ended with {NO1} as world No.1.\n{YOU} begins {YEAR} at #{N}. The goal for the year: {GOALS}.",
      "{CITY}から新しいシーズンが始まる。昨季は{NO1}が世界 1 位で年を終えた。\n{YOU}は{N}位から{YEAR}年をスタートする。今年の目標は「{GOALS}」。" },
    { "{YEAR}: a fresh start for everyone", "{YEAR}年、全員が新しいスタート",
      "Points from last season still count until each event is played again. {NO1} is the player to beat.\nFor {YOU}, ranked #{N}, the plan is simple: {GOALS}.",
      "昨季のポイントは、同じ大会が来るまで残る。倒すべきは{NO1}だ。\n{N}位の{YOU}の今年のテーマははっきりしている。「{GOALS}」。" },
};
// 試合の流れで変わる記事：マッチポイントをしのいで勝つ・逃して負ける・逆転負け・完敗・劣勢からの逆転
static const NewsTpl NT_YOU_MPSAVED[] = {
    { "{YOU} saves match point and stuns {B}", "{YOU}、マッチポイントをしのいで逆転勝ち",
      "{B} was one point away in the {MR} of {EV}. {YOU} did not blink, saved it and went on to win {SCORE}.\n\"At match point I told myself: just one more ball,\" {YOU} said. The {COURT} crowd was on its feet.",
      "{EV}の{MR}、{B}はあと 1 ポイントまで迫っていた。だが{YOU}はマッチポイントをしのぎ、{SCORE}で逆転勝ちした。\n「マッチポイントでは『あと 1 球だけ』と自分に言い聞かせた」と{YOU}。{COURT}は総立ちになった。" },
    { "Back from the brink: {YOU} survives {B}", "崖っぷちから生還、{YOU}が{B}を下す",
      "It should have been over. {B} had match point, but {YOU} found a way: {SCORE}.\n\"I don't remember the last points. I just played,\" {YOU} admitted afterwards.",
      "終わっていてもおかしくなかった。{B}がマッチポイントを握ったが、{YOU}は粘って{SCORE}で勝ち切った。\n「最後の数ポイントは覚えていない。ただ打っていた」と{YOU}は試合後に明かした。" },
};
static const NewsTpl NT_YOU_MPMISSED[] = {
    { "Heartbreak for {YOU}: match point slips away", "痛恨、{YOU}がマッチポイントを逃して逆転負け",
      "{YOU} was one point from victory against {B} in the {MR} of {EV}, but could not close it out and lost {SCORE}.\n\"I had it on my racket. That one will hurt for a while,\" {YOU} said quietly.",
      "{EV}の{MR}、{YOU}は{B}にあと 1 ポイントまで迫りながら勝ち切れなかった。{B}に逆転され、{SCORE}で敗れた。\n「ラケットの上に勝利があった。しばらく引きずりそうだ」と{YOU}は小さな声で語った。" },
    { "{B} escapes after {YOU} misses match point", "マッチポイントを生かせず、{YOU}が{B}に敗れる",
      "So close. {YOU} held match point but {B} saved it and turned the match around: {SCORE}.\nThe coach: \"We'll learn how to finish. The level was there.\"",
      "あと少しだった。{YOU}はマッチポイントを握ったが、{B}にしのがれ、試合をひっくり返された。スコアは{SCORE}。\nコーチは「勝ち切り方を学べばいい。レベルは足りていた」と話した。" },
};
static const NewsTpl NT_YOU_BLOWN[] = {
    { "{YOU} lets a lead slip against {B}", "{YOU}、リードを守れず逆転負け",
      "{YOU} was in control early in the {MR} of {EV}, but {B} fought back and {YOU} lost {SCORE}.\n\"I started to think about the finish line too early,\" {YOU} admitted.",
      "{EV}の{MR}、序盤は{YOU}のペースだったが、{B}に盛り返され、{SCORE}で逆転負けを喫した。\n「早くゴールのことを考えてしまった」と{YOU}は認めた。" },
    { "Comeback for {B}, frustration for {YOU}", "{B}が逆転、{YOU}は悔しい敗戦",
      "Ahead and looking good, {YOU} could not hold on. {B} took over, and {YOU} went down {SCORE}.\nOne reporter asked what changed. \"Everything,\" {YOU} replied.",
      "リードして優位に立っていた{YOU}だったが、守り切れなかった。流れをつかんだ{B}に押し切られ、{SCORE}で敗れた。\n何が変わったのかと聞かれ、{YOU}は「全部」とだけ答えた。" },
};
static const NewsTpl NT_YOU_ROUTED[] = {
    { "{B} overwhelms {YOU} {SCORE}", "{YOU}、{B}に完敗",
      "A day to forget for {YOU}. {B} was better in every part of the game in the {MR} of {EV}. {YOU} lost {SCORE}.\n\"Nothing worked. I need to look at the video and start again,\" {YOU} said.",
      "{YOU}にとっては忘れたい一日になった。{EV}の{MR}、{B}にすべての面で上回られ、{SCORE}で完敗した。\n「何も通用しなかった。映像を見て一からやり直す」と{YOU}は肩を落とした。" },
    { "No answers for {YOU} against {B}", "{YOU}、{B}に手も足も出ず",
      "It was over quickly. {YOU} won only {MYG} {MYGW} against {B}: {SCORE}.\nThe coach tried to stay positive: \"Days like this happen. Tomorrow we work.\"",
      "あっという間だった。{YOU}が{B}から取ったのはわずか {MYG} {MYGW}。スコアは{SCORE}。\nコーチは前を向いた。「こういう日もある。明日からまた練習だ」" },
};
static const NewsTpl NT_YOU_RALLY[] = {
    { "{YOU} fights back to beat {B}", "{YOU}、劣勢から逆転で{B}を下す",
      "{B} had {YOU} on the ropes in the {MR} of {EV}, but {YOU} kept fighting and turned it around: {SCORE}.\n\"When I was behind, I stopped thinking about the score,\" {YOU} said.",
      "{EV}の{MR}、{B}に大きくリードを許した{YOU}だったが、粘り強く追い上げて{SCORE}でひっくり返した。\n「離されてからはスコアを考えるのをやめた」と{YOU}は話した。" },
    { "Turnaround in {CITY}: {YOU} recovers to win", "{CITY}で逆転劇、{YOU}が巻き返して勝利",
      "Down early against {B}, {YOU} found another gear. The final score: {SCORE}.\nThe crowd at {COURT} gave both players a long ovation.",
      "序盤に{B}にリードされた{YOU}がギアを上げた。最終スコアは{SCORE}。\n{COURT}の観客は二人に長い拍手を送った。" },
};
// ブレークポイント・ベーグル（6-0 のセット）
static const NewsTpl NT_YOU_BPWASTED[] = {
    { "{YOU} wastes {BPN} break points against {B}", "ブレークポイント{BPN}本で{BPW}本、{YOU}が{B}に屈す",
      "The chances were there for {YOU} in the {MR} of {EV}: {BPN} break points, but only {BPW} converted. {B} held firm and {YOU} lost {SCORE}.\n\"I created so many chances. I need to be braver on those points,\" {YOU} said.",
      "{EV}の{MR}、{YOU}にチャンスはあった。ブレークポイントは{BPN}本。だが取れたのは{BPW}本だけで、{B}にしのがれ続けて{SCORE}で敗れた。\n「チャンスはたくさん作った。ああいうポイントでもっと思い切らないと」と{YOU}。" },
    { "{B} saves break point after break point", "{B}が粘りのサービス、{YOU}は好機を生かせず",
      "Again and again {YOU} had {B} in trouble on serve, and again and again {B} escaped. {BPN} break points, {BPW} converted, and a {SCORE} defeat.\nThe coach: \"The returns were good. The finishing was not.\"",
      "何度も{B}のサービスゲームを追い詰めながら、そのたびにしのがれた。ブレークポイント{BPN}本のうち取れたのは{BPW}本で、{SCORE}の敗戦。\nコーチは「リターンは良かった。決め切れなかった」と話した。" },
};
static const NewsTpl NT_YOU_BPSAVED[] = {
    { "{YOU} saves {OBPS} break points to beat {B}", "{YOU}、ブレークポイント{OBPS}本をしのいで勝利",
      "{B} kept pressing, but {YOU} kept saving: {OBPS} of {OBPN} break points saved on the way to a {SCORE} win in the {MR} of {EV}.\n\"My serve got me out of trouble today,\" {YOU} said.",
      "{B}は攻め続けたが、{YOU}はしのぎ続けた。{EV}の{MR}、ブレークポイント{OBPN}本のうち{OBPS}本をしのいで、{SCORE}で勝利した。\n「今日はサーブに助けられた」と{YOU}。" },
    { "Escape artist: {YOU} holds firm against {B}", "粘りのサービス、{YOU}が{B}を振り切る",
      "{YOU} was under pressure on serve all match, facing {OBPN} break points, yet {B} converted only {OBPW}. Final score: {SCORE}.\nThe {COURT} crowd cheered every save.",
      "{YOU}は試合を通してサービスゲームで追い込まれ、ブレークポイントを{OBPN}本握られた。だが{B}が取れたのは{OBPW}本だけ。スコアは{SCORE}。\n{COURT}の観客はしのぐたびに大きな声援を送った。" },
};
static const NewsTpl NT_YOU_BAGEL[] = {
    { "{YOU} serves up a bagel to {B}", "{YOU}、{B}にベーグル（6-0）",
      "{YOU} did not drop a single game in {BAGELN} set{BAGELS} against {B} in the {MR} of {EV}. Final score: {SCORE}.\n\"Once I found my rhythm, everything went in,\" {YOU} said.",
      "{EV}の{MR}、{YOU}は{B}に 1 ゲームも与えないセットを{BAGELN}つ奪った。スコアは{SCORE}。\n「リズムをつかんでからは、何を打っても入った」と{YOU}は振り返った。" },
    { "6-0: {YOU} shows no mercy", "6-0、{YOU}が容赦なし",
      "A {SCORE} win for {YOU}, including a 6-0 set. {B} had no answer.\nFans in {CITY} will remember this one.",
      "{YOU}が{SCORE}で勝利。6-0 のセットを含む一方的な試合で、{B}はなすすべがなかった。\n{CITY}のファンの記憶に残る一戦になりそうだ。" },
};
static const NewsTpl NT_YOU_BAGELED[] = {
    { "{YOU} handed a bagel by {B}", "{YOU}、{B}にベーグル（0-6）を食らう",
      "A painful day for {YOU}: {BAGELN} set{BAGELS} without winning a single game against {B} in the {MR} of {EV}. Final score: {SCORE}.\n\"0-6 hurts. I'll watch it once and then forget it,\" {YOU} said.",
      "{YOU}にとってつらい一日になった。{EV}の{MR}、{B}から 1 ゲームも取れないセットが{BAGELN}つ。スコアは{SCORE}。\n「0-6 はこたえる。1 回だけ映像を見て、あとは忘れる」と{YOU}は話した。" },
    { "No games, no answers: {YOU} falls to {B}", "1 ゲームも取れず、{YOU}が{B}に敗れる",
      "{YOU} lost {SCORE} to {B}, including a set without a single game.\nThe coach was blunt: \"We were not ready today. That is on all of us.\"",
      "{YOU}は{B}に{SCORE}で敗れた。1 ゲームも取れないセットを含む完敗だった。\nコーチは「今日は準備ができていなかった。チーム全員の責任だ」と率直に語った。" },
};
// マッチポイントを何度も（3 本以上）しのいで逆転勝ち・しのがれて逆転負け
static const NewsTpl NT_YOU_MPSAVEDMANY[] = {
    { "{YOU} saves {MPS} match points in epic escape", "{YOU}、マッチポイント{MPS}本をしのいで大逆転",
      "{B} had {MPS} match points in the {MR} of {EV}. {YOU} saved every single one and went on to win {SCORE}.\n\"After the second one I stopped counting,\" {YOU} said, still smiling. The {COURT} crowd will talk about this one for years.",
      "{EV}の{MR}、{B}は{MPS}本ものマッチポイントを握った。だが{YOU}はそのすべてをしのぎ、{SCORE}で逆転勝ちした。\n「2 本目からは数えるのをやめた」と{YOU}は笑顔を見せた。{COURT}で長く語り継がれそうな一戦だ。" },
    { "Unbelievable: {YOU} survives {MPS} match points", "信じられない粘り、{YOU}がマッチポイント{MPS}本から生還",
      "Time after time {B} was one point from victory. Time after time {YOU} found an answer. {MPS} match points saved, and a {SCORE} win.\n{B} left the court shaking their head.",
      "何度も{B}は勝利まであと 1 ポイントに迫り、そのたびに{YOU}がしのいだ。しのいだマッチポイントは{MPS}本、スコアは{SCORE}。\n{B}は首を振りながらコートを後にした。" },
};
static const NewsTpl NT_YOU_MPMISSEDMANY[] = {
    { "{YOU} misses {MPM} match points and loses to {B}", "{YOU}、マッチポイント{MPM}本を逃して逆転負け",
      "{YOU} had {MPM} match points against {B} in the {MR} of {EV}, and could not convert any of them. {B} turned it around and {YOU} lost {SCORE}.\n\"I will see those points in my sleep tonight,\" {YOU} admitted.",
      "{EV}の{MR}、{YOU}は{B}を相手に{MPM}本ものマッチポイントを握りながら、1 本も決められず、{SCORE}で逆転負けを喫した。\n「今夜はあのポイントが夢に出てきそうだ」と{YOU}は認めた。" },
    { "{MPM} match points, no win: {B} escapes {YOU}", "マッチポイント{MPM}本も届かず、{B}が{YOU}から逃げ切る",
      "It looked done many times. {YOU} stood at match point {MPM} times, but {B} saved them all and {YOU} lost {SCORE}.\nThe coach: \"It hurts. But a player who creates that many chances will win a lot of matches.\"",
      "何度も決着がついたように見えた。{YOU}は{MPM}回マッチポイントを迎えたが、{B}にすべてしのがれ、{SCORE}で敗れた。\nコーチは「痛い負けだ。でもこれだけチャンスを作れる選手は、これからたくさん勝つ」と話した。" },
};
// 同期のライバル・地元・復帰・歴代記録
static const NewsTpl NT_DESTINY_INTRO[] = {
    { "Same year, same dream: {YOU} and {RIV}", "同じ年にデビュー、{YOU}と{RIV}",
      "Two newcomers start their careers this season: {YOU} and {RIV}, both {YAGE}. They grew up on the junior circuit together and know each other's game well.\n\"We will meet many times. I hope in big finals,\" {RIV} said with a smile.",
      "今季、2 人の新人がツアーに加わった。{YOU}と{RIV}、ともに{YAGE}歳。ジュニア時代から何度も戦ってきた間柄だ。\n「これから何度も当たると思う。大きな決勝で会いたいね」と{RIV}は笑った。" },
};
static const NewsTpl NT_DESTINY_TITLE[] = {
    { "{RIV} wins {EV} - {YOU}'s rival keeps rising", "同期の{RIV}が{EV}で優勝",
      "{RIV}, who started on tour in the same year as {YOU}, lifted the trophy in {CITY}.\nAsked about {YOU}, {RIV} said: \"I know we push each other. Now it's your turn.\" The head to head stands at {RH2H}.",
      "{YOU}と同じ年にツアーに入った{RIV}が、{CITY}で優勝を飾った。\n{YOU}について聞かれると「お互いに刺激し合っている。次はそっちの番だ」と話した。2 人の通算対戦成績は{RH2H}。" },
    { "Another title for {RIV}", "{RIV}、またもタイトル",
      "{RIV} is on a roll: champion at {EV}. Fans already talk about a rivalry with {YOU} for the next decade.",
      "{RIV}の勢いが止まらない。{EV}を制し、ファンの間では{YOU}との 10 年のライバル関係が早くも話題になっている。" },
};
static const NewsTpl NT_DESTINY_RANK[] = {
    { "{RIV} breaks into the top {N}", "同期の{RIV}、トップ{N}入り",
      "{YOU}'s old rival {RIV} has entered the top {N} for the first time, now #{RA}.\n\"I watch {YOU}'s results every week,\" {RIV} admitted. \"It keeps me hungry.\"",
      "{YOU}の同期のライバル、{RIV}が初めてトップ{N}に入った。現在{RA}位。\n「毎週{YOU}の結果をチェックしている。それが自分を奮い立たせる」と{RIV}は明かした。" },
};
static const NewsTpl NT_DESTINY_PASS[] = {
    { "{YOU} moves ahead of {RIV} in the ranking", "{YOU}、ランキングで同期の{RIV}を抜く",
      "For the first time in a while, {YOU} is ranked above {RIV}: #{N} against #{M}.\n\"It's a long race,\" {YOU} said. \"But today I'm in front.\"",
      "{YOU}がランキングで同期の{RIV}を上回った。{N}位と{M}位。\n「長い競争だけど、今は自分が前にいる」と{YOU}は話した。" },
    { "{RIV} overtakes {YOU} in the ranking", "同期の{RIV}がランキングで{YOU}を抜く",
      "{RIV} is now ranked above {YOU}: #{M} against #{N}.\n\"I don't look at the ranking. I look at the next match,\" {YOU} said, sounding a little annoyed.",
      "同期の{RIV}がランキングで{YOU}を抜いた。{M}位と{N}位。\n「ランキングは見ていない。次の試合だけを見ている」と{YOU}は少し不満げに話した。" },
};
static const NewsTpl NT_HOME_PREVIEW[] = {
    { "Home crowd waits for {YOU} in {CITY}", "地元の期待、{YOU}が{CITY}へ",
      "{EV} is a home event for {YOU}, and tickets are flying. \"Playing in front of my own people is special,\" {YOU} said.\nThe pressure will be high, but so will the support.",
      "{EV}は{YOU}にとって地元の大会。チケットは飛ぶように売れている。「自分の国の人の前で戦うのは特別」と{YOU}。\n重圧は大きいが、声援も大きいはずだ。" },
};
static const NewsTpl NT_HOME_GOOD[] = {
    { "{NAT} celebrates: {YOU} delivers at home", "地元が沸いた、{YOU}が期待に応える",
      "In front of a packed home crowd in {CITY}, {YOU} reached the {ROUND}. The cheers could be heard streets away.\n\"I felt every voice. Thank you,\" {YOU} told the fans.",
      "{CITY}の満員の観客の前で、{YOU}は{ROUND}まで勝ち進んだ。声援は会場の外まで響いた。\n「一人ひとりの声を感じた。ありがとう」と{YOU}はファンに語りかけた。" },
};
static const NewsTpl NT_HOME_BAD[] = {
    { "Home disappointment for {YOU}", "地元で早期敗退、{YOU}「期待に応えられなかった」",
      "The home crowd in {CITY} hoped for a long run, but {YOU} went out in the {ROUND}.\n\"I wanted it too much,\" {YOU} admitted. \"I will come back stronger next year.\"",
      "{CITY}の地元のファンは長い快進撃を期待したが、{YOU}は{ROUND}で姿を消した。\n「勝ちたい気持ちが強すぎた。来年はもっと強くなって戻る」と{YOU}は唇をかんだ。" },
};
static const NewsTpl NT_YOU_RETURN[] = {
    { "{YOU} is back after injury", "{YOU}、けがから復帰",
      "After weeks out with injury, {YOU} returned at {EV} using a protected ranking.\n\"The hardest part was watching on TV. I'm just happy to compete again,\" {YOU} said.",
      "けがで長く離れていた{YOU}が、プロテクトランキングを使って{EV}で復帰した。\n「テレビで見ているのがいちばんつらかった。また戦えるのがうれしい」と{YOU}は話した。" },
};
static const NewsTpl NT_YOU_COMEBACKTITLE[] = {
    { "From injury to the trophy: {YOU} wins {EV}", "けがからの復活優勝、{YOU}が{EV}を制す",
      "Only weeks after returning from injury, {YOU} is a champion again in {CITY}.\n\"During the rehab I dreamed of this moment,\" {YOU} said, holding back tears.",
      "けがからの復帰からわずか数週間。{YOU}が{CITY}で再び頂点に立った。\n「リハビリ中、この瞬間を夢見ていた」と{YOU}は涙をこらえながら語った。" },
};
static const NewsTpl NT_RECORD_CHASE[] = {
    { "{YOU} closing in on the all-time record", "{YOU}、歴代記録まであと{N}",
      "With this title, {YOU} is only {N} away from the all-time record of {M} {RECW}.\nHistorians are already comparing eras.",
      "この優勝で、{YOU}は歴代最多の{M}（{RECW}）まであと{N}に迫った。\n時代を超えた比較がもう始まっている。" },
};
static const NewsTpl NT_RECORD_BROKEN[] = {
    { "History! {YOU} sets a new all-time record", "歴史が動いた、{YOU}が歴代最多記録を更新",
      "{YOU} now holds the all-time record: {M} {RECW}. No player in the history of the tour has done more.\n\"I grew up watching the legends. To be next to them is unreal,\" {YOU} said.",
      "{YOU}が歴代最多記録を塗り替えた。{RECW}は{M}。ツアーの歴史上、誰も成し遂げたことのない数字だ。\n「伝説の選手たちを見て育った。その隣に並ぶなんて信じられない」と{YOU}は語った。" },
};
// AI 選手どうしの物語
static const NewsTpl NT_AI_FIRSTTITLE[] = {
    { "{A} wins a first career title at {EV}", "{A}、{EV}でツアー初優勝",
      "It has been a long road for {A}, now ranked #{RA}. In {CITY} it finally happened: a first title on tour.\n\"I have dreamed of this since I was a kid,\" {A} said, holding the trophy with both hands.",
      "長い道のりだった。世界{RA}位の{A}が、{CITY}でついにツアー初優勝を果たした。\n「子どものころからずっと夢見ていた」と、{A}は両手でトロフィーを抱えた。" },
    { "Breakthrough week for {A}", "{A}、殻を破る初タイトル",
      "{A} ({STYLE}) beat {B} in the final to win {EV}, a first trophy on tour.\nThe locker room was full of handshakes: \"Everybody likes {A},\" said one player.",
      "{STYLE}の{A}が決勝で{B}を破り、{EV}を制した。ツアー初のトロフィーだ。\nロッカールームでは祝福の握手が続いた。「みんな{A}のことが好きなんだ」とある選手は話した。" },
};
static const NewsTpl NT_AI_NICKNAME[] = {
    { "\"{NICK}\": {A} earns a name", "「{NICK}」{A}に異名",
      "With title number {N}, {A} has become one of the faces of the tour. Fans have started calling the {STYLE} \"{NICK}\".\n\"I like it,\" {A} laughed. \"Just don't ask me to live up to it every week.\"",
      "{N}度目の優勝で、{A}はツアーの顔の一人になった。ファンはこの{STYLE}を「{NICK}」と呼び始めている。\n「気に入っている。でも毎週それにふさわしいプレーを求めないでほしい」と{A}は笑った。" },
};
static const NewsTpl NT_AI_RIVALRY[] = {
    { "{A} and {B} meet in another final", "またもこの 2 人、{A}と{B}が決勝で{FPM}度目の対決",
      "It is becoming the rivalry of the tour: {A} and {B} met in a final again - final number {FPM} between them - and {A} won {SCORE}.\nTheir record in finals: {FPH}. Fans are already looking forward to the next one.",
      "ツアーを代表するライバル関係になりつつある。{A}と{B}が決勝で{FPM}度目の対戦を迎え、{A}が{SCORE}で勝った。\n決勝での対戦成績は{FPH}。ファンはもう次の対決を待ちわびている。" },
    { "{A} vs {B}: the final everyone expected", "{A}対{B}、誰もが予想した決勝",
      "Once again the two best players of the week met for the title. {A} beat {B} {SCORE}.\nTheir record in finals: {FPH}.",
      "今週もまた、2 人がタイトルをかけて向き合った。{A}が{B}を{SCORE}で下した。\n2 人の決勝での対戦成績は{FPH}。" },
};

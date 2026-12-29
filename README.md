<div align="center">

<img src="assets/omakana.svg" alt="Omakana" width="120">

<h1>Omakana</h1>

**ローマ字を打てば、あとはおまかせで漢字になる。手元の小さな LLM で動く、Omarchy のための日本語 IME**

**日本語** · [English](README.en.md)

[![Release](https://img.shields.io/github/v/release/eiei114/omakana)](https://github.com/eiei114/omakana/releases) [![License](https://img.shields.io/badge/code-MIT-blue)](LICENSE) ![Arch Linux x86_64](https://img.shields.io/badge/Arch_Linux-x86__64-blue) ![fcitx5](https://img.shields.io/badge/fcitx5-input_method-blue)

[入れる](#入れる) · [使い方](#使い方) · [設定](#設定) · [困ったとき](#困ったとき) · [開発](#開発)

<img src="assets/demo.gif" alt="端末で konoIMEhabennri、githubnokusa、kisyade と打ち、「このIMEは便利」「githubの草」「汽車で」に変換する様子" width="800">

**使うほど育つ** — 直した入力を Omarchy の既定のエージェントが見て、足りない語を辞書に加えます。
初めは止まっています（[最適化](#最適化)）。動画は 42 秒、音あり。待ち時間は縮めています。

https://github.com/user-attachments/assets/d23a4905-9b8a-4d3e-8bfb-3a87f4cfc675

</div>

```bash
curl -fsSL https://raw.githubusercontent.com/eiei114/omakana/main/install.sh | bash
```

> [!NOTE]
> 個人が作った**非公式**のツールで、Omarchy の開発元とは関係ありません。まだ若い版です。
> 確かめているのは、x86_64 の Omarchy (Arch Linux) と英語配列のキーボードだけです。

## 特徴

- **文のまま変換** — `kyoutodehataraku` のような短い文をまとめて変換します。
- **英語混じり** — `konoIMEhabennri` のように日本語と英語が混ざっても変換します。英単語は `Space` を押すと、そのまま半角スペースを付けて確定します。
- **ファイル名** — `main.rsno` のようなファイル名も見分けます。
- **打ち間違い** — `susumetekudsai` のような打ち間違いを直します。
- **同じ読みの候補と学習** — 同じ読みの漢字を候補に並べ、選んだものを次から先に出します。
- **速さ** — 短い文なら約 5 ミリ秒で変換します（2020 年のノート PC、i7-1068NG7 で計測）。GPU は使いません。
- **外部と通信しない** — 変換は手元のモデルだけで行います。例外は、初めは止まっている[最適化](#最適化)だけです。
- **自分の辞書** — 語を登録できます。直した入力をエージェントに見せて、足りない語を加えさせることもできます。
- **Mozc と共存** — Mozc などと一緒に入れて、切り替えながら使えます。
- **履歴は初めはオフ** — 入力履歴は初めは残しません。

| 打つ | 出る | |
|---|---|---|
| `kyoutodehataraku` | 京都で働く | 文のまま変換 |
| `konoIMEhabennri` | このIMEは便利 | 英語と日本語が混ざってもよい |
| `githubnokusa` | githubの草 | 小文字の英単語も見分ける |
| `asa7jiniokiru` | 朝7時に起きる | 数字も続けて打てる |
| `todokei` | todo系 | 英単語に付く「系」「用」「版」なども |
| `main.rsno` | main.rsの | ファイル名も見分ける |
| `susumetekudsai` | 進めてください | 打ち間違いを直す |
| `KYOUTO` | 京都 | Caps Lock がオンのままでも読む |

## 入れる

### 必要なもの

- x86_64 の Arch Linux 系
- fcitx5（Omarchy には入っています）

パッケージは [Releases](https://github.com/eiei114/omakana/releases) に置いています（x86_64、約 45 MB）。

### 1行で入れる

```bash
curl -fsSL https://raw.githubusercontent.com/eiei114/omakana/main/install.sh | bash
```

スクリプトは、最新版の番号を取得し、パッケージと `SHA256SUMS` をダウンロードしてチェックサムを確認し、`pacman` で入れ、有効にします。中身は [install.sh](install.sh) で読めます。

Omarchy では、初めて入れるときに[上部バーのパネル](#上部バーのパネル)も一緒に入れて、バーに出します。パネルが要らなければ、こうします。

```bash
curl -fsSL https://raw.githubusercontent.com/eiei114/omakana/main/install.sh | bash -s -- --no-panel
```

### 手動で入れる

[Releases](https://github.com/eiei114/omakana/releases) ページから `omakana-*-x86_64.pkg.tar.zst` と `SHA256SUMS` を同じフォルダに落とし、そのフォルダで実行します。

```bash
sha256sum -c SHA256SUMS
sudo pacman -U ./omakana-*-x86_64.pkg.tar.zst
omakana enable
```

Omarchy では `Super + I` で切り替えます。上部バーに「かな」と出ればオンです。

### ソースから

```bash
git clone https://github.com/eiei114/omakana
cd omakana/packaging/arch && makepkg -si
```

### 更新

同じ1行をもう一度実行します。自動では更新されません。パネルが入っていれば、パネルも更新します。新しい版を入れると、Omarchy では fcitx5 も再起動します。ほかの環境では、自分で fcitx5 を再起動してください。

### 外す

```bash
omakana disable
sudo pacman -Rns omakana
omarchy plugin remove eiei114.omakana   # パネルも入れたとき
```

## 最初の変換

1. `Super + I` で Omakana をオンにします。上部バーに「かな」と出ます。
2. `kyoutodehataraku` と打ちます。
3. `Space` を押します。
4. `Enter` で確定します。

## 使い方

| キー | |
|---|---|
| `Space` / `↓` | 変換する。候補が出ているときは次の候補。英単語はそのまま確定 |
| `Enter` | 確定する |
| `Tab` | 英単語でも候補を出す |
| `Shift + Tab` / `↑` | 前の候補 |
| `1` 〜 `0` | 番号で候補を選ぶ |
| `Backspace` / `Esc` | 変換を取り消す |

- 「ん」は `nn` です。後に何が続いても「ん」になります（`junni` → 順位、`junnni` → 順に）。
- 日本語の続きで `.` `,` `?` `!` を打つと「。」「、」「？」「！」になります。英数字や空白の後では半角のままです。
- `Shift` で打った大文字は略語として扱います。

## 上部バーのパネル

Omakana を上部バーから操作するパネルです。Omarchy では、[上の1行](#1行で入れる)で一緒に入ります。別のリポジトリにあります: [eiei114/omakana-panel](https://github.com/eiei114/omakana-panel)。

<img src="https://raw.githubusercontent.com/eiei114/omakana-panel/main/preview.ja.png" alt="Omakana のパネル。日本語入力と入力履歴の切り替え、見返したい入力の一覧、新しい版の確認が並ぶ" width="360">

パネルだけを入れるとき（手動で入れた、外したあとで入れ直すなど）は、こうします。

```bash
omarchy plugin add https://github.com/eiei114/omakana-panel --enable
```

Omarchy 4.5 以降で使えます。

- Omakana がオンかどうかを見て、切り替えられます。
- 入力履歴のオンとオフ、件数の表示、直近7日で直した入力の見返し、新しい版の確認ができます。
- [最適化](#最適化)を今すぐ行ったり、入力が何件たまるごとに自動で行うかを選んだりできます。

## 設定

### コマンド

| コマンド | |
|---|---|
| `omakana enable` | fcitx5 の入力方式に加える |
| `omakana disable` | 入力方式から外す |
| `omakana status` | 今の状態を出す |
| `omakana status --json` | 今の状態を JSON で出す |
| `omakana history on` | 入力履歴を残す |
| `omakana history off` | 入力履歴を残さない |
| `omakana history report` | うまく変換できなかったらしい入力を出す。`--days 7` で直近7日、`--limit` で区分ごとの最大行数、`--json` で JSON |
| `omakana history clear` | 履歴と、覚えた候補を消す |
| `omakana words` | 自分の辞書の一覧を出す |
| `omakana words add 読み 表記` | 自分の辞書に加える。`omakana words remove 読み` で外す |
| `omakana optimize` | 直した入力をエージェントに見せて、足りない語を辞書に加える |
| `omakana --version` | 版の番号を出す |

### 入力履歴

**初めは何も残しません。** オンにすると、選んだ候補を再起動の後も覚え、うまく変換できなかった入力を後から見返せます。

```bash
omakana history on              # 残す
omakana history report --days 7 # うまくいかなかったらしい入力
omakana history off             # 止める
omakana history clear           # 消す
```

- 残すのは、日時、打ったキー、確定した文字列、候補、アプリ名です。`~/.local/state/omakana/` に、本人だけが読める形で置きます。
- アプリがパスワード欄と知らせた入力は残しません。端末の `sudo` などは区別できないので、
  パスワードを打つときは Omakana をオフにしてください。

### 自分の辞書

```bash
omakana words add おまーきー Omarchy   # oma-ki- で Omarchy が先頭に出る
omakana words                          # 一覧
omakana words remove おまーきー
```

- 読みはかなで書きます。加えた語は、fcitx5 を再起動しなくても次の変換から使います。
- 3文字以上の読みは、`oma-ki-nosettei`（Omarchyの設定）のように文の中でも使います。
- `~/.local/share/omakana/words.tsv` に置きます。

### 最適化

Omarchy の既定のエージェントに、うまく変換できず直した入力を見せて、足りない語を自分の辞書に加えます。
**初めは止まっています。** 使うには、入力履歴をオンにします。

```bash
omakana optimize --show      # エージェントに渡す内容を見る（何も送らない）
omakana optimize             # 今すぐ行う
omakana optimize --undo      # 最後に加えた語を外す
omakana optimize --auto 300  # 入力が300件たまるごとに自動で行う（パネルが要る）
omakana optimize --auto off
```

- **エージェントのモデルが外部にあれば、渡した内容は外部に送られます。**
- 渡すのは、前回より後に直した入力（打ったキー、候補、選んだ文字列、打ち直した文字列）を最大150件と、自分の辞書です。
  直さずに確定した入力、変換せずに取り消した入力、日時、アプリ名は渡しません。
- エージェントは空のフォルダで、道具を外すか許可なしでは使えない設定で動かし、答えだけを受け取ります。辞書に書くのは `omakana` で、形の合わないものは捨て、
  もう辞書にある読みは変えません。1回に加えるのは30語までです。
- 使えるエージェントは fx、Claude Code、Codex、Pi です。ほかは `OMAKANA_AGENT` で指定できます。
- 自動で失敗したときは、6時間あけて試し直します。
- 自動で語が加わると、パネルが通知を出します。加わった語はパネルで見られ、1つずつでも外せます。

### 環境変数

空でない値を入れると、そのファイルや設定を使います。

| 変数 | |
|---|---|
| `OMAKANA_MODEL` | モデルのパス。指定がなければ `$XDG_DATA_HOME/omakana/model.gguf`（なければ `~/.local/share/omakana/model.gguf`）、次に `/usr/share/omakana/model.gguf` を探す |
| `OMAKANA_LOANWORDS` | カタカナ語のファイルのパス。指定がなければ `loanwords.tsv` を同じ順に探す |
| `OMAKANA_HOMOPHONES` | 同じ読みの候補のファイルのパス。指定がなければ `homophones.tsv` を同じ順に探す |
| `OMAKANA_HISTORY` | `1` なら入力履歴を残し、それ以外なら残さない。指定がなければ `~/.local/state/omakana/enabled` の有無で決まる |
| `OMAKANA_AGENT` | 最適化に使うコマンド。標準入力で質問を受け取り、標準出力に答えを書く。指定がなければ Omarchy の既定のエージェント |

## しくみ

1. ローマ字を読み（ひらがな）に解釈し、英単語やファイル名の区切りを決めます。
2. zenz の小さなモデルで、読みを漢字混じりの文に変換します。
3. 変換結果を読みと突き合わせます。読みと合わないところがあれば、単語の切れ目で分けて変換し直します。
4. 同じ読みの語を候補に加え、選ばれたものを学習して次から先に出します。

| 場所 | |
|---|---|
| `core/` | ローマ字の読み、英単語の区切り、打ち間違いの案 (Rust) |
| `engine/` | zenz の推論 (Rust)。llama.cpp と同じ結果になる |
| `src/` | fcitx5 のアドオン、同音語、学習、履歴、自分の辞書 (C++) |
| `data/` | JMdict から作った辞書。`scripts/` で作り直せる |

## 困ったとき

<details>
<summary><code>omakana enable</code> で見つからないと言われる</summary>

ログインし直してから、もう一度実行してください。

</details>

<details>
<summary>ひらがなとカタカナしか出ない</summary>

モデルを読み込めていません。次で理由がわかります。

```bash
journalctl --user -b | grep omakana
```

</details>

<details>
<summary>英単語が日本語になる、日本語が英語になる</summary>

`Space` の後に出る候補に、もう一方も入っています。選べば次から先に出ます。よく使う単語なら、[Issue](https://github.com/eiei114/omakana/issues) で教えてください。

</details>

<details>
<summary>新しい版を入れたのに変わらない</summary>

fcitx5 を再起動してください。Omarchy では次のとおりです。

```bash
systemctl --user restart omarchy-fcitx5
```

</details>

## まだできないこと

- 文節の区切りを変えること、文の一部だけを変換し直すこと
- かな入力、AZIK などのローマ字以外の入力
- ARM (aarch64) のマシンで動かすこと
- `koruiu`（こういう）のように、間違えても単語の並びとして読める打ち間違いを直すこと。
  単語にならないもの（`hyoujisitehoii`）は、直した案を2番目の候補に出します
- `future` のように、ローマ字としても読める英単語の一部は日本語になります。元の綴りは候補から選べます

## 開発

fcitx5、Rust、C++20 のコンパイラが必要です。

```bash
make                                    # build/libomakana.so
make check                              # 単体テスト
make check-model MODEL=model.gguf       # 推論とキー入力を通しで確かめる
sudo make install
sudo install -Dm644 model.gguf /usr/share/omakana/model.gguf
```

`model.gguf` は [zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall-gguf) の `ggml-model-Q8_0.gguf` です。

先頭の動く画像は `scripts/demo.sh omakana-*-x86_64.pkg.tar.zst assets/demo.gif` で撮り直せます。要るものはスクリプトの先頭に書いてあります。

## 参加する

- うまく変換できない入力があれば、打ったキーと出てほしい文字を添えて [Issue](https://github.com/eiei114/omakana/issues) で教えてください。
- 区切られない英単語は `core/src/words.rs` の `KNOWN` に足せます。
- 送る前に `make check` を実行してください。

## 謝辞

- 変換モデル: [zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall)（Miwa Keita さん）
- 辞書: [JMdict](https://www.edrdg.org/wiki/index.php/JMdict-EDICT_Dictionary_Project)（EDRDG）
- きっかけ: [V の記事「自作 IME に切り替えた」](https://voluntas.ghost.io/jisaku-ime/)

## ライセンス

コードは [MIT License](LICENSE) です。辞書とモデルは CC BY-SA 4.0 です。詳しくは [THIRD_PARTY.md](THIRD_PARTY.md) を見てください。

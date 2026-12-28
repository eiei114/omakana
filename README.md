<img src="assets/omakana.svg" alt="" width="96">

# Omakana

[![Release](https://img.shields.io/github/v/release/eiei114/omakana)](https://github.com/eiei114/omakana/releases) [![License](https://img.shields.io/badge/code-MIT-blue)](LICENSE) · **日本語** · [English](README.en.md)

ローマ字を打てば、あとはおまかせで漢字になる、fcitx5 用の日本語 IME です。
手元の小さな LLM で変換し、外部とは通信しません。[Omarchy](https://omarchy.org) で使うために作りました。

> [!NOTE]
> 個人が作った**非公式**のツールで、Omarchy の開発元とは関係ありません。まだ若い版です。
> 確かめているのは、x86_64 の Omarchy (Arch Linux) と英語配列のキーボードだけです。

## できること

| 打つ | 出る | |
|---|---|---|
| `kyoutodehataraku` | 京都で働く | 文のまま変換 |
| `konoIMEhabennri` | このIMEは便利 | 英語と日本語が混ざってもよい |
| `githubnokusa` | githubの草 | 小文字の英単語も見分ける |
| `asa7jiniokiru` | 朝7時に起きる | 数字も続けて打てる |
| `todokei` | todo系 | 英単語に付く「系」「用」「版」なども |
| `susumetekudsai` | 進めてください | 打ち間違いを直す |
| `KYOUTO` | 京都 | Caps Lock がオンのままでも読む |

- 同じ読みの漢字を候補に並べ、選んだものを次から先に出します。
- 英単語は `Space` を押すと、そのまま半角スペースを付けて確定します。
- 短い文なら約 5 ミリ秒で変換します（2020 年のノート PC、i7-1068NG7 で計測）。GPU は使いません。
- Mozc などと一緒に入れて、切り替えながら使えます。

## 入れる

Arch Linux 用のパッケージを [Releases](https://github.com/eiei114/omakana/releases) に置いています（x86_64、約 45 MB）。

```bash
cd "$(mktemp -d)"
base=https://github.com/eiei114/omakana/releases/download/v0.1.0
curl -fLO "$base/omakana-0.1.0-1-x86_64.pkg.tar.zst" -O "$base/SHA256SUMS"
sha256sum -c SHA256SUMS && sudo pacman -U omakana-0.1.0-1-x86_64.pkg.tar.zst
omakana enable
```

Omarchy では `Super + I` で切り替えます。上部バーに「かな」と出ればオンです。
新しい版も同じ手順で入れます。自動では更新されません。

ソースから自分でパッケージを作ることもできます。

```bash
git clone https://github.com/eiei114/omakana
cd omakana/packaging/arch && makepkg -si
```

外すときは次のとおりです。

```bash
omakana disable
sudo pacman -Rns omakana
```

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

## 入力履歴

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

## 困ったとき

**`omakana enable` で見つからないと言われる** — ログインし直してから、もう一度実行してください。

**ひらがなとカタカナしか出ない** — モデルを読み込めていません。次で理由がわかります。

```bash
journalctl --user -b | grep omakana
```

**英単語が日本語になる、日本語が英語になる** — `Space` の後に出る候補に、もう一方も入っています。
選べば次から先に出ます。よく使う単語なら、下の Issue で教えてください。

**新しい版を入れたのに変わらない** — fcitx5 を再起動してください。Omarchy では次のとおりです。

```bash
systemctl --user restart omarchy-fcitx5
```

## まだできないこと

- 文節の区切りを変えること、文の一部だけを変換し直すこと
- 辞書への単語登録
- かな入力、AZIK などのローマ字以外の入力
- ARM (aarch64) のマシンで動かすこと
- `koruiu`（こういう）のように、間違えてもかなとして読める打ち間違いを直すこと
- `future` のように、ローマ字としても読める英単語の一部は日本語になります。元の綴りは候補から選べます

うまく変換できない入力があれば、打ったキーと出てほしい文字を添えて
[Issue](https://github.com/eiei114/omakana/issues) で教えてください。

## 自分でビルドする

fcitx5、Rust、C++20 のコンパイラが必要です。

```bash
make                                    # build/libomakana.so
make check                              # 単体テスト
make check-model MODEL=model.gguf       # 推論とキー入力を通しで確かめる
sudo make install
sudo install -Dm644 model.gguf /usr/share/omakana/model.gguf
```

`model.gguf` は [zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall-gguf) の `ggml-model-Q8_0.gguf` です。

| 場所 | |
|---|---|
| `core/` | ローマ字の読み、英単語の区切り、打ち間違いの案 (Rust) |
| `engine/` | zenz の推論 (Rust)。llama.cpp と同じ結果になる |
| `src/` | fcitx5 のアドオン、同音語、学習、履歴 (C++) |
| `data/` | JMdict から作った辞書。`scripts/` で作り直せる |

区切られない英単語は `core/src/words.rs` の `KNOWN` に足せます。

## ライセンスと謝辞

コードは [MIT License](LICENSE) です。辞書とモデルは CC BY-SA 4.0 です。詳しくは [THIRD_PARTY.md](THIRD_PARTY.md) を見てください。

- 変換モデル: [zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall)（Miwa Keita さん）
- 辞書: [JMdict](https://www.edrdg.org/wiki/index.php/JMdict-EDICT_Dictionary_Project)（EDRDG）
- きっかけ: [V の記事「自作 IME に切り替えた」](https://voluntas.ghost.io/jisaku-ime/)

<div align="center">

<img src="assets/omakana.svg" alt="Omakana" width="120">

<h1>Omakana</h1>

**Type romaji, leave the rest to it. A Japanese input method for Omarchy, powered by a small LLM on your own machine.**

[日本語](README.md) · **English**

[![Release](https://img.shields.io/github/v/release/eiei114/omakana)](https://github.com/eiei114/omakana/releases) [![License](https://img.shields.io/badge/code-MIT-blue)](LICENSE) ![Arch Linux x86_64](https://img.shields.io/badge/Arch_Linux-x86__64-blue) ![fcitx5](https://img.shields.io/badge/fcitx5-input_method-blue)

[Install](#install) · [Usage](#usage) · [Configuration](#configuration) · [Troubleshooting](#troubleshooting) · [Development](#development)

<img src="assets/demo.gif" alt="Typing konoIMEhabennri, githubnokusa and kisyade in a terminal, converted to このIMEは便利, githubの草 and 汽車で" width="800">

**It grows as you use it** — Omarchy's default agent looks at the input you corrected and adds the missing words to your dictionary.
Off by default ([Optimizing](#optimizing)). 42 s video with sound and Japanese captions; the waiting time is shortened.

https://github.com/user-attachments/assets/d23a4905-9b8a-4d3e-8bfb-3a87f4cfc675

</div>

```bash
curl -fsSL https://raw.githubusercontent.com/eiei114/omakana/main/install.sh | bash
```

> [!NOTE]
> This is an **unofficial** community project, not affiliated with Omarchy's developers. It is young, and tested only on
> x86_64 Omarchy (Arch Linux) with a US keyboard.

## Features

- **Whole phrases** — converts a short phrase like `kyoutodehataraku` at once.
- **Mixed English and Japanese** — converts input like `konoIMEhabennri` with both alphabets. Pressing `Space` on an English word commits it with a half-width space.
- **File names** — recognizes file names like `main.rsno`.
- **Typos** — fixes typos like `susumetekudsai`.
- **Homophones and learning** — offers homophones as candidates, and puts the ones you pick first next time.
- **Speed** — converts a short phrase in about 5 ms (measured on a 2020 laptop with an i7-1068NG7). No GPU.
- **No network** — conversion runs only with the model on your machine. The one exception is [optimizing](#optimizing), which is off by default.
- **Your own dictionary** — add words yourself, or show an agent the input you corrected and let it add the missing ones.
- **Works alongside Mozc** — can be installed alongside Mozc and other input methods and switched between them.
- **History is off by default** — input history is not stored unless you turn it on.

| Type | Get | |
|---|---|---|
| `kyoutodehataraku` | 京都で働く | converts whole phrases |
| `konoIMEhabennri` | このIMEは便利 | English and Japanese can be mixed |
| `githubnokusa` | githubの草 | recognizes lowercase English words too |
| `asa7jiniokiru` | 朝7時に起きる | keeps numbers in the flow |
| `todokei` | todo系 | also handles 系, 用, 版 and the like after English words |
| `main.rsno` | main.rsの | recognizes file names |
| `susumetekudsai` | 進めてください | fixes a typo |
| `KYOUTO` | 京都 | reads input typed with Caps Lock on |

## Install

### Requirements

- x86_64 Arch Linux systems
- fcitx5 (Omarchy has it)

Packages are on the [releases page](https://github.com/eiei114/omakana/releases) (x86_64, about 45 MB).

### Install with one line

```bash
curl -fsSL https://raw.githubusercontent.com/eiei114/omakana/main/install.sh | bash
```

The script gets the latest version number, downloads the package and `SHA256SUMS`, checks the checksum, installs with `pacman` and enables Omakana. You can read what it does in [install.sh](install.sh).

On Omarchy, a first install also adds the [bar panel](#bar-panel) and puts it on the bar. If you do not want the panel, run this instead.

```bash
curl -fsSL https://raw.githubusercontent.com/eiei114/omakana/main/install.sh | bash -s -- --no-panel
```

### Install manually

Download `omakana-*-x86_64.pkg.tar.zst` and `SHA256SUMS` from the [releases page](https://github.com/eiei114/omakana/releases) into the same folder, then run this there:

```bash
sha256sum -c SHA256SUMS
sudo pacman -U ./omakana-*-x86_64.pkg.tar.zst
omakana enable
```

On Omarchy, switch with `Super + I`; the bar shows かな while it is on.

### From source

```bash
git clone https://github.com/eiei114/omakana
cd omakana/packaging/arch && makepkg -si
```

### Update

Run the same one-line command again. Updates are not automatic. If the panel is installed, this updates it too. On Omarchy, the script also restarts fcitx5 after installing a new version. Elsewhere, restart fcitx5 yourself.

### Remove

```bash
omakana disable
sudo pacman -Rns omakana
omarchy plugin remove eiei114.omakana   # if you also have the panel
```

## Quick start

1. Press `Super + I` to turn Omakana on. The bar shows かな.
2. Type `kyoutodehataraku`.
3. Press `Space`.
4. Press `Enter` to commit.

## Usage

| Key | |
|---|---|
| `Space` / `↓` | Convert. While candidates are shown, move to the next one. English words are committed as they are |
| `Enter` | Commit |
| `Tab` | Show candidates even for an English word |
| `Shift + Tab` / `↑` | Previous candidate |
| `1` 〜 `0` | Pick a candidate by number |
| `Backspace` / `Esc` | Cancel conversion |

- For ん, type `nn`. It becomes ん whatever follows (`junni` → 順位, `junnni` → 順に).
- Typing `.` `,` `?` `!` right after Japanese gives 。、？！. After letters, digits or spaces they stay half-width.
- Uppercase letters typed with `Shift` are treated as abbreviations.

## Bar panel

A bar widget that controls Omakana. On Omarchy, the [one-line install](#install-with-one-line) adds it for you. It lives in a separate repository: [eiei114/omakana-panel](https://github.com/eiei114/omakana-panel).

<img src="https://raw.githubusercontent.com/eiei114/omakana-panel/main/preview.png" alt="The Omakana panel, with switches for Japanese input and input history, a list of input to look back at, and a check for a new version" width="360">

To add only the panel (after a manual install, or after removing it), run this.

```bash
omarchy plugin add https://github.com/eiei114/omakana-panel --enable
```

It works on Omarchy 4.5 or later.

- See whether Omakana is on, and switch it.
- Turn input history on and off, see how much it holds, look back at input you had to correct in the last 7 days, and check for a new version.
- [Optimize](#optimizing) now, or choose how many new entries it takes to do so automatically.

## Configuration

### Commands

| Command | |
|---|---|
| `omakana enable` | Add Omakana to fcitx5's input methods |
| `omakana disable` | Remove Omakana from the input methods |
| `omakana status` | Show the current state |
| `omakana status --json` | Show the current state as JSON |
| `omakana history on` | Keep input history |
| `omakana history off` | Stop keeping input history |
| `omakana history report` | Show input that seems to have converted badly. `--days 7` limits it to the last 7 days, `--limit` sets the maximum lines per group, and `--json` prints JSON |
| `omakana history clear` | Delete the history and the candidates it learned from |
| `omakana words` | List your dictionary |
| `omakana words add READING TEXT` | Add a word to your dictionary. `omakana words remove READING` removes it |
| `omakana optimize` | Show an agent the input you corrected, and add the missing words to your dictionary |
| `omakana --version` | Show the version number |

### Input history

**Nothing is stored by default.** When you turn it on, Omakana remembers the candidates you picked across restarts, and lets you look back at input that converted badly.

```bash
omakana history on
omakana history report --days 7
omakana history off
omakana history clear
```

- It stores the time, the keys you typed, the committed text, the candidates and the app's name in `~/.local/state/omakana/`, readable only by you.
- Input that an app marks as a password field is not stored. Passwords typed in a terminal such as `sudo` cannot be told apart: turn Omakana off before typing one.

### Your dictionary

```bash
omakana words add おまーきー Omarchy   # oma-ki- now offers Omarchy first
omakana words                          # list
omakana words remove おまーきー
```

- Write the reading in kana. A new word is used from the next conversion, without restarting fcitx5.
- Readings of three characters or more also work inside a phrase, like `oma-ki-nosettei` (Omarchyの設定).
- The words are kept in `~/.local/share/omakana/words.tsv`.

### Optimizing

This shows Omarchy's default agent the input that converted badly and that you corrected, and adds the missing words to your
dictionary. **It is off by default**, and needs input history to be on.

```bash
omakana optimize --show      # see what the agent would get, without sending anything
omakana optimize             # do it now
omakana optimize --undo      # remove the words added last
omakana optimize --auto 300  # do it after every 300 new entries (needs the panel)
omakana optimize --auto off
```

- **If your agent's model runs elsewhere, what the agent gets is sent there.**
- The agent gets up to 150 inputs you corrected since the last time (the keys, the candidates, the text you picked, and what you
  retyped) and your dictionary. It does not get input you committed without correcting, input you dropped before converting,
  times or app names.
- The agent runs in an empty folder, with its tools removed or restricted, and only answers. `omakana` writes the dictionary: it drops malformed words, never changes a
  reading that is already there, and adds at most 30 words at a time.
- It works with fx, Claude Code, Codex and Pi. Set `OMAKANA_AGENT` to use another.
- After an automatic run fails, it waits 6 hours before trying again.
- The panel sends a notification when an automatic run adds words, lists them, and lets you remove them one by one.

### Environment variables

A non-empty value makes Omakana use that file or setting.

| Variable | |
|---|---|
| `OMAKANA_MODEL` | Path to the model. Without it, Omakana looks for `$XDG_DATA_HOME/omakana/model.gguf` (or `~/.local/share/omakana/model.gguf`), then `/usr/share/omakana/model.gguf` |
| `OMAKANA_LOANWORDS` | Path to the katakana word file. Without it, Omakana looks for `loanwords.tsv` in the same order |
| `OMAKANA_HOMOPHONES` | Path to the homophone candidate file. Without it, Omakana looks for `homophones.tsv` in the same order |
| `OMAKANA_HISTORY` | `1` keeps input history; any other value does not. Without it, `~/.local/state/omakana/enabled` decides |
| `OMAKANA_AGENT` | The command used for optimizing. It reads the question on standard input and writes the answer to standard output. Without it, Omarchy's default agent is used |

## How it works

1. It reads romaji as kana (hiragana) and decides where English words and file names start and end.
2. zenz, a small model, converts the reading into text with kanji.
3. It checks the converted text against the reading. Where the reading does not match, it splits at a word boundary and converts the parts again.
4. It adds words with the same reading as candidates, learns from the one you pick, and puts it first next time.

| Where | |
|---|---|
| `core/` | Romaji reading, English word boundaries, typo suggestions (Rust) |
| `engine/` | zenz inference (Rust), with the same results as llama.cpp |
| `src/` | fcitx5 addon, homophones, learning, history and your dictionary (C++) |
| `data/` | Dictionaries built from JMdict. Can be rebuilt with `scripts/` |

## Troubleshooting

<details>
<summary>"omakana enable" says it cannot find Omakana</summary>

Log in again, then run it once more.

</details>

<details>
<summary>Only hiragana and katakana come out</summary>

Omakana could not load the model. This shows why:

```bash
journalctl --user -b | grep omakana
```

</details>

<details>
<summary>An English word becomes Japanese, or Japanese becomes English</summary>

The candidates shown after `Space` include the other one too. Pick it, and it comes first next time. For words you use often, tell us in an [Issue](https://github.com/eiei114/omakana/issues).

</details>

<details>
<summary>A new version does not seem to take effect</summary>

Restart fcitx5. On Omarchy:

```bash
systemctl --user restart omarchy-fcitx5
```

</details>

## Limitations

- Changing phrase boundaries, or converting only part of a sentence again
- Kana input, AZIK and other non-romaji input
- Running on ARM (aarch64) machines
- Fixing typos like `koruiu` (こういう) that still read as a sequence of words. Inputs that do not form words (`hyoujisitehoii`) get the corrected suggestion as the second candidate
- Some English words that also read as romaji, like `future`, become Japanese. The original spelling is available from the candidates

## Development

fcitx5, Rust and a C++20 compiler are required.

```bash
make                                    # build/libomakana.so
make check                              # unit tests
make check-model MODEL=model.gguf       # check inference and key input end to end
sudo make install
sudo install -Dm644 model.gguf /usr/share/omakana/model.gguf
```

`model.gguf` is `ggml-model-Q8_0.gguf` from [zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall-gguf).

To record the animation at the top again, run `scripts/demo.sh omakana-*-x86_64.pkg.tar.zst assets/demo.gif`. The top of the script lists what it needs.

## Contributing

- If an input does not convert well, tell us in an [Issue](https://github.com/eiei114/omakana/issues) with the keys you typed and the text you expected.
- Add English words that are not split off to `KNOWN` in `core/src/words.rs`.
- Run `make check` before sending.

## Acknowledgements

- Conversion model: [zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall) (Miwa Keita)
- Dictionary: [JMdict](https://www.edrdg.org/wiki/index.php/JMdict-EDICT_Dictionary_Project) (EDRDG)
- Inspiration: [V's article (in Japanese)](https://voluntas.ghost.io/jisaku-ime/)

## License

The code is under the [MIT License](LICENSE). The dictionaries and the model are CC BY-SA 4.0. See [THIRD_PARTY.md](THIRD_PARTY.md).

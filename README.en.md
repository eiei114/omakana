<img src="assets/omakana.svg" alt="" width="96">

# Omakana

[日本語](README.md) · **English**

A Japanese input method for fcitx5, made for [Omarchy](https://omarchy.org). Type romaji, press `Space`, and a small
language model on your own machine turns it into Japanese. No network, no GPU.

The name is *omakase* ("leave it to me") + *kana*.

> [!NOTE]
> This is an **unofficial** community project, not affiliated with Omarchy's developers. It is young, and tested only on
> x86_64 Omarchy (Arch Linux) with a US keyboard.

## What it does

| Type | Get | |
|---|---|---|
| `kyoutodehataraku` | 京都で働く | converts whole phrases |
| `konoIMEhabennri` | このIMEは便利 | English and Japanese can be mixed |
| `githubnokusa` | githubの草 | recognizes lowercase English words too |
| `asa7jiniokiru` | 朝7時に起きる | keeps numbers in the flow |
| `susumetekudsai` | 進めてください | fixes a typo |
| `KYOUTO` | 京都 | reads input typed with Caps Lock on |

- Offers homophones as candidates, and puts the ones you pick first next time.
- Converts a short phrase in about 5 ms (measured on an i7-1068NG7 laptop from 2020).
- Works alongside Mozc and other input methods.

## Install

Packages for Arch Linux are on the [releases page](https://github.com/eiei114/omakana/releases) (x86_64, about 45 MB).

```bash
cd "$(mktemp -d)"
base=https://github.com/eiei114/omakana/releases/download/v0.1.0
curl -fLO "$base/omakana-0.1.0-1-x86_64.pkg.tar.zst" -O "$base/SHA256SUMS"
sha256sum -c SHA256SUMS && sudo pacman -U omakana-0.1.0-1-x86_64.pkg.tar.zst
omakana enable
```

On Omarchy, switch with `Super + I`; the bar shows かな while it is on. Updates are not automatic: install a new version
the same way, then restart fcitx5.

To build the package yourself:

```bash
git clone https://github.com/eiei114/omakana
cd omakana/packaging/arch && makepkg -si
```

To remove it:

```bash
omakana disable
sudo pacman -Rns omakana
```

## Input history

**Off by default.** When you turn it on, Omakana remembers the candidates you picked across restarts, and lets you look
back at input that converted badly.

```bash
omakana history on
omakana history report --days 7
omakana history off
omakana history clear
```

It stores the time, the keys you typed, the committed text, the candidates and the app's name in
`~/.local/state/omakana/`, readable only by you. Nothing is sent anywhere. Fields that an app marks as passwords are
skipped, but passwords typed in a terminal cannot be told apart: turn Omakana off before typing one.

## License

The code is under the [MIT License](LICENSE). The dictionaries (from [JMdict](https://www.edrdg.org/wiki/index.php/JMdict-EDICT_Dictionary_Project), EDRDG)
and the model ([zenz-v3.5-xsmall](https://huggingface.co/Miwa-Keita/zenz-v3.5-xsmall)) are CC BY-SA 4.0. See
[THIRD_PARTY.md](THIRD_PARTY.md).

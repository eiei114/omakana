#!/bin/bash
# README の動く画像 (assets/demo.gif) を撮り直す。普段の画面、設定、履歴には触れない。
#   scripts/demo.sh omakana-*-x86_64.pkg.tar.zst assets/demo.gif
# 要るもの: Omarchy、sway、foot、wtype、grim、ImageMagick、Noto Sans CJK、JetBrainsMono Nerd Font
set -euo pipefail

# 隔離した画面の中で動く部分。1文字ずつ打ち、そのつど撮る。
if [[ ${1:-} == --record ]]; then
  work=$2
  number=0
  shot() { # 表示する時間 (1/100 秒)
    number=$((number + 1))
    grim "$work/shots/$(printf %03d $number).png"
    echo "$1" >> "$work/delays"
  }
  key() { wtype -k "$1"; sleep 0.25; }
  romaji() {
    local i
    for ((i = 0; i < ${#1}; i++)); do
      wtype "${1:i:1}"
      sleep 0.08
      shot 9
    done
  }
  sway -c "$work/sway.conf" > "$work/sway.log" 2>&1 &
  until WAYLAND_DISPLAY=$(cd "$XDG_RUNTIME_DIR" && ls -d wayland-? 2>/dev/null); do sleep 0.1; done
  export WAYLAND_DISPLAY
  fcitx5 --disable xcb,xim,kimpanel,notificationitem,notifications > "$work/fcitx.log" 2>&1 &
  until busctl --user status org.fcitx.Fcitx5 >/dev/null 2>&1; do sleep 0.1; done
  foot sh -c 'while printf "\033[34m❯\033[0m " && read -r _; do :; done' > "$work/foot.log" 2>&1 &
  sleep 1.5
  fcitx5-remote -s omakana
  sleep 0.5
  [[ $(fcitx5-remote -n) == omakana ]]
  shot 60
  romaji konoIMEhabennri; key space; shot 110; key Return; shot 50; key Return
  romaji githubnokusa; key space; shot 110; key Return; shot 50; key Return
  romaji kisyade; key space; shot 90; key space; shot 110; key Return; shot 250
  kill %3 %2 %1
  wait || true
  exit 0
fi

if (($# != 2)); then
  sed -n '2,4s/^# *//p' "$0" >&2
  exit 2
fi
package=$(realpath "$1")
output=$(realpath -m "$2")
script=$(realpath "$0")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work"/{root,run,shots,state,config/fcitx5/conf,config/foot,data/fcitx5/themes/omakana}
chmod 700 "$work/run"
tar -xf "$package" -C "$work/root"
cp -r "$work/root/usr/share/." "$work/data/"

# 候補の窓は、Omarchy が Tokyo Night のときに作るものと同じ見た目にする。
/usr/bin/python3 - "$work/data/fcitx5/themes/omakana/theme.conf" <<'PYTHON'
import re
import sys
import tomllib

with open("/usr/share/omarchy/themes/tokyo-night/colors.toml", "rb") as f:
    colors = tomllib.load(f)
with open("/usr/share/omarchy/default/themed/fcitx5-theme.conf.tpl", encoding="utf-8") as f:
    template = f.read()
with open(sys.argv[1], "w", encoding="utf-8") as f:
    f.write(re.sub(r"\{\{ (\w+) \}\}", lambda m: colors[m[1]], template))
PYTHON
cp /usr/share/fcitx5/themes/default/*.svg "$work/data/fcitx5/themes/omakana/"
cat > "$work/config/fcitx5/conf/classicui.conf" <<'CONF'
Theme=omakana
DarkTheme=omakana
Font="Noto Sans CJK JP 12"
CONF
cat > "$work/config/fcitx5/profile" <<'CONF'
[Groups/0]
Name=Default
Default Layout=us
DefaultIM=omakana

[Groups/0/Items/0]
Name=keyboard-us

[Groups/0/Items/1]
Name=omakana

[GroupOrder]
0=Default
CONF
cat > "$work/config/foot/foot.ini" <<'CONF'
[main]
font=JetBrainsMono Nerd Font:size=15,Noto Sans CJK JP:size=15
pad=28x24
[cursor]
style=beam
blink=no
[colors-dark]
background=1a1b26
foreground=c0caf5
regular4=7aa2f7
CONF
cat > "$work/sway.conf" <<'CONF'
output HEADLESS-1 mode 1840x440 scale 2
default_border none
seat seat0 hide_cursor 1
CONF

env -u DISPLAY -u WAYLAND_DISPLAY -u SWAYSOCK -u OMAKANA_HISTORY -u OMAKANA_MODEL \
  HOME="$work" XDG_RUNTIME_DIR="$work/run" XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data" \
  XDG_STATE_HOME="$work/state" FCITX_ADDON_DIRS="$work/root/usr/lib/fcitx5:/usr/lib/fcitx5" LANG=C.UTF-8 \
  WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 WLR_RENDERER=pixman \
  timeout 60 dbus-run-session -- bash "$script" --record "$work" 2> "$work/session.log" ||
  { cat "$work"/*.log >&2; exit 1; }

frames=()
for shot in "$work"/shots/*.png; do
  read -r delay
  frames+=(-delay "$delay" "$shot")
done < "$work/delays"
magick "${frames[@]}" -loop 0 +dither -colors 64 -layers OptimizeTransparency "gif:$work/demo.gif"
install -Dm644 "$work/demo.gif" "$output"
echo "$output: $((${#frames[@]} / 3)) frames"

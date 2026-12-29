#!/bin/bash
# 普段の設定に触れずに fcitx5 を起動し、有効化、キー入力、確定、自分の辞書、学習を確かめる。
#   tests/e2e.sh model.gguf        (make の後に)
#   tests/e2e.sh --installed       (パッケージで /usr に入れた後に)
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/config/fcitx5" "$work/data" "$work/state"

if [[ ${1:-} == --installed ]]; then
  addons=/usr/lib/fcitx5
else
  model=$(realpath "$1")
  make --silent install DESTDIR="$work/root" PREFIX=/usr
  addons=$work/root/usr/lib/fcitx5:/usr/lib/fcitx5
  cp -r "$work/root/usr/share/." "$work/data/"
  ln -s "$model" "$work/data/omakana/model.gguf"
fi

cat > "$work/config/fcitx5/profile" <<'PROFILE'
[Groups/0]
Name=Default
Default Layout=us
DefaultIM=keyboard-us

[Groups/0/Items/0]
Name=keyboard-us

[GroupOrder]
0=Default
PROFILE

run() {
  env -u WAYLAND_DISPLAY -u DISPLAY -u OMAKANA_HISTORY HOME="$work" XDG_CONFIG_HOME="$work/config" \
    XDG_DATA_HOME="$work/data" XDG_STATE_HOME="$work/state" FCITX_ADDON_DIRS="$addons" \
    timeout 180 dbus-run-session -- bash -c '
      fcitx5 --disable wayland,waylandim,xcb,xim,kimpanel,classicui,notificationitem,notifications \
        >"$0/fcitx.log" 2>&1 &
      until busctl --user status org.fcitx.Fcitx5 >/dev/null 2>&1; do sleep 0.1; done
      scripts/omakana enable && /usr/bin/python3 tests/e2e.py "$1"; status=$?
      kill %1; wait %1 || status=1
      exit $status' "$work" "$1" || { cat "$work/fcitx.log"; exit 1; }
}

run conversion
if [[ -e $work/state/omakana ]]; then
  echo "history was written although it is off"
  exit 1
fi
run words
XDG_STATE_HOME="$work/state" scripts/omakana history on >/dev/null
run learning
run learned
[[ $(stat -c %a "$work"/state/omakana/history-*.jsonl) == 600 ]]
XDG_STATE_HOME="$work/state" scripts/omakana history report | sed -n 1p

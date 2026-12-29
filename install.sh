#!/bin/bash
set -euo pipefail

PANEL_ID=eiei114.omakana
PANEL_URL=https://github.com/eiei114/omakana-panel

# Omarchy では、上部バーのパネルも入れる。失敗しても、IME のインストールは成功のままにする。
install_panel() {
    if [ "$panel" != 1 ] || ! command -v omarchy >/dev/null 2>&1; then
        return 0
    fi
    dir="$HOME/.config/omarchy/plugins/$PANEL_ID"
    if [ -d "$dir/.git" ]; then
        if ! omarchy plugin update "$PANEL_ID" --yes </dev/null; then
            echo "パネルを更新できませんでした。あとで実行してください: omarchy plugin update $PANEL_ID / Could not update the panel. Run it later: omarchy plugin update $PANEL_ID" >&2
        fi
    elif [ -e "$dir" ]; then
        : # 自分で置いたパネルには触らない
    elif [ "$fresh" = 1 ]; then
        echo "上部バーのパネルも入れます: $PANEL_URL (外すには omarchy plugin remove $PANEL_ID) / Also installing the top bar panel (remove it with omarchy plugin remove $PANEL_ID)"
        if ! omarchy plugin add "$PANEL_URL" --enable --yes </dev/null; then
            echo "パネルを入れられませんでした。あとで実行してください: omarchy plugin add $PANEL_URL --enable / Could not install the panel. Run it later: omarchy plugin add $PANEL_URL --enable" >&2
        fi
    else
        echo "上部バーのパネルを入れるには: omarchy plugin add $PANEL_URL --enable / To add the top bar panel: omarchy plugin add $PANEL_URL --enable"
    fi
}

main() {
    panel=1
    for arg in "$@"; do
        case "$arg" in
            --no-panel) panel=0 ;;
            *)
                echo "知らない引数です: $arg / Unknown argument: $arg" >&2
                exit 2
                ;;
        esac
    done

    if [ "${EUID:-$(id -u)}" -eq 0 ]; then
        echo "root ではなく、普段のユーザーで実行してください / Do not run as root; run as your normal user" >&2
        exit 1
    fi

    if [ "$(uname -m)" != "x86_64" ]; then
        echo "x86_64 以外のマシンには対応していません / Only x86_64 machines are supported" >&2
        exit 1
    fi

    if ! command -v pacman >/dev/null 2>&1; then
        echo "pacman が見つかりません。Arch Linux 系だけに対応しています / pacman not found; only Arch Linux systems are supported" >&2
        exit 1
    fi
    for cmd in curl sha256sum sudo; do
        if ! command -v "$cmd" >/dev/null 2>&1; then
            echo "$cmd が見つかりません / $cmd not found" >&2
            exit 1
        fi
    done

    version=""
    if [ -n "${OMAKANA_VERSION:-}" ]; then
        version=${OMAKANA_VERSION#v}
    else
        if ! latest=$(curl -fsSLI -o /dev/null -w '%{url_effective}' \
            https://github.com/eiei114/omakana/releases/latest); then
            echo "最新の版を取得できませんでした / Could not fetch the latest version" >&2
            exit 1
        fi
        version=${latest##*/}
        version=${version#v}
    fi
    if [[ ! "$version" =~ ^[0-9]+(\.[0-9]+)+$ ]]; then
        echo "版の番号を確認できませんでした: $version / Could not determine the version" >&2
        exit 1
    fi

    installed=""
    fresh=0
    if line=$(pacman -Q omakana 2>/dev/null); then
        installed=${line##* }
    fi

    if [ "$installed" = "$version-1" ]; then
        echo "Omakana $version はもう最新です / Omakana $version is already up to date"
    else
        was_installed=0
        if [ -n "$installed" ]; then
            was_installed=1
        else
            fresh=1
        fi
        echo "Omakana $version を入れます / Installing Omakana $version"

        work=$(mktemp -d)
        trap 'rm -rf "$work"' EXIT

        pkg="omakana-${version}-1-x86_64.pkg.tar.zst"
        base="https://github.com/eiei114/omakana/releases/download/v${version}"
        if ! curl -fsSL -o "$work/$pkg" "$base/$pkg" ||
            ! curl -fsSL -o "$work/SHA256SUMS" "$base/SHA256SUMS"; then
            echo "ダウンロードに失敗しました / Download failed" >&2
            exit 1
        fi
        if ! (cd "$work" && sha256sum --check --ignore-missing SHA256SUMS); then
            echo "チェックサムが合いません。インストールを中止します / Checksum mismatch; aborting" >&2
            exit 1
        fi

        # パイプで渡されたスクリプトは標準入力がスクリプト本体なので、sudo には端末か /dev/null を渡す。
        if { : </dev/tty; } 2>/dev/null; then
            sudo pacman -U "$work/$pkg" </dev/tty
        else
            sudo pacman -U --noconfirm "$work/$pkg" </dev/null
        fi

        if [ "$was_installed" = 1 ]; then
            if systemctl --user is-active --quiet omarchy-fcitx5; then
                systemctl --user restart omarchy-fcitx5
            else
                echo "fcitx5 を再起動すると新しい版になります / Restart fcitx5 to use the new version"
            fi
        fi
    fi

    enabled=0
    attempt=1
    while [ "$attempt" -le 10 ]; do
        if omakana enable >/dev/null 2>&1; then
            enabled=1
            break
        fi
        if [ "$attempt" -lt 10 ]; then
            sleep "${OMAKANA_RETRY_DELAY:-1}"
        fi
        attempt=$((attempt + 1))
    done
    install_panel
    if [ "$enabled" = 1 ]; then
        echo "Super + I で切り替えます(Omarchy) / Switch with Super + I (Omarchy)"
    else
        echo "パッケージは入りました。ログインし直してから omakana enable を実行してください / Installed. Log in again and run omakana enable"
    fi
    exit 0
}

main "$@"

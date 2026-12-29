#!/bin/bash
set -euo pipefail

main() {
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
    if line=$(pacman -Q omakana 2>/dev/null); then
        installed=${line##* }
    fi

    if [ "$installed" = "$version-1" ]; then
        echo "Omakana $version はもう最新です / Omakana $version is already up to date"
    else
        was_installed=0
        if [ -n "$installed" ]; then
            was_installed=1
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

    attempt=1
    while [ "$attempt" -le 10 ]; do
        if omakana enable >/dev/null 2>&1; then
            echo "Super + I で切り替えます(Omarchy) / Switch with Super + I (Omarchy)"
            exit 0
        fi
        if [ "$attempt" -lt 10 ]; then
            sleep "${OMAKANA_RETRY_DELAY:-1}"
        fi
        attempt=$((attempt + 1))
    done
    echo "パッケージは入りました。ログインし直してから omakana enable を実行してください / Installed. Log in again and run omakana enable"
    exit 0
}

main "$@"

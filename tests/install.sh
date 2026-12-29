#!/bin/bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
installer="$root/install.sh"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

bin="$tmp/bin"
mkdir -p "$bin" "$tmp/home"

cat > "$bin/curl" <<'EOF'
#!/bin/bash
printf 'curl %s\n' "$*" >> "$FAKE_LOG"
out=""
url=""
while [ "$#" -gt 0 ]; do
    case "$1" in
        -o)
            out=$2
            shift 2
            continue
            ;;
        http://*|https://*)
            url=$1
            ;;
    esac
    shift
done
case "$url" in
    */releases/latest)
        echo "https://github.com/eiei114/omakana/releases/tag/v${FAKE_LATEST:-0.2.0}"
        ;;
    */SHA256SUMS)
        version=${url%/SHA256SUMS}
        version=${version##*/}
        version=${version#v}
        hash=$(printf 'good package' | sha256sum | cut -d' ' -f1)
        printf '%s  %s\n' "$hash" "omakana-${version}-1-x86_64.pkg.tar.zst" > "$out"
        ;;
    *.pkg.tar.zst)
        if [ "${FAKE_CHECKSUM_BAD:-}" = 1 ]; then
            printf 'bad package' > "$out"
        else
            printf 'good package' > "$out"
        fi
        ;;
esac
EOF

cat > "$bin/sudo" <<'EOF'
#!/bin/bash
printf 'sudo %s\n' "$*" >> "$FAKE_LOG"
exec "$@"
EOF

cat > "$bin/pacman" <<'EOF'
#!/bin/bash
printf 'pacman %s\n' "$*" >> "$FAKE_LOG"
if [ "${1:-}" = "-Q" ] && [ "${2:-}" = "omakana" ]; then
    if [ -n "${FAKE_INSTALLED:-}" ]; then
        echo "omakana $FAKE_INSTALLED"
        exit 0
    fi
    echo "error: package 'omakana' was not found" >&2
    exit 1
fi
exit 0
EOF

cat > "$bin/systemctl" <<'EOF'
#!/bin/bash
printf 'systemctl %s\n' "$*" >> "$FAKE_LOG"
case "$*" in
    *is-active*omarchy-fcitx5*)
        if [ "${FAKE_FCITX_ACTIVE:-}" = 1 ]; then
            exit 0
        fi
        exit 3
        ;;
esac
exit 0
EOF

cat > "$bin/omakana" <<'EOF'
#!/bin/bash
printf 'omakana %s\n' "$*" >> "$FAKE_LOG"
if [ "${1:-}" = "enable" ] && [ "${FAKE_ENABLE_FAIL:-}" = 1 ]; then
    exit 1
fi
exit 0
EOF

cat > "$bin/uname" <<'EOF'
#!/bin/bash
printf 'uname %s\n' "$*" >> "$FAKE_LOG"
echo "${FAKE_ARCH:-x86_64}"
EOF

chmod +x "$bin/curl" "$bin/sudo" "$bin/pacman" "$bin/systemctl" "$bin/omakana" "$bin/uname"

run_case() {
    case_name=$1
    shift
    log="$tmp/$case_name.log"
    out="$tmp/$case_name.out"
    err="$tmp/$case_name.err"
    : > "$log"
    set +e
    env -i PATH="$bin:/usr/bin:/bin" HOME="$tmp/home" FAKE_LOG="$log" OMAKANA_RETRY_DELAY=0 "$@" \
        bash "$installer" >"$out" 2>"$err"
    code=$?
    set -e
}

run_piped() {
    case_name=$1
    shift
    log="$tmp/$case_name.log"
    out="$tmp/$case_name.out"
    err="$tmp/$case_name.err"
    : > "$log"
    set +e
    env -i PATH="$bin:/usr/bin:/bin" HOME="$tmp/home" FAKE_LOG="$log" OMAKANA_RETRY_DELAY=0 "$@" \
        bash -c 'cat "$1" | bash' bash "$installer" >"$out" 2>"$err"
    code=$?
    set -e
}

fail() {
    echo "FAIL [$case_name]: $1" >&2
    echo "--- log" >&2
    cat "$log" >&2
    echo "--- stdout" >&2
    cat "$out" >&2
    echo "--- stderr" >&2
    cat "$err" >&2
    exit 1
}

expect_exit_zero() {
    [ "$code" -eq 0 ] || fail "exit code was $code"
}

expect_exit_nonzero() {
    [ "$code" -ne 0 ] || fail "expected a non-zero exit code"
}

expect_log() {
    grep -Eq -- "$1" "$log" || fail "missing log line matching: $1"
}

reject_log() {
    if grep -Eq -- "$1" "$log"; then
        fail "unexpected log line matching: $1"
    fi
}

count_log() {
    grep -Ec -- "$1" "$log" || true
}

# 1. 新規インストール
run_case new
expect_exit_zero
[ "$(count_log '^pacman -U (--noconfirm )?/.*omakana-0\.2\.0-1-x86_64\.pkg\.tar\.zst$')" = 1 ] ||
    fail "pacman -U was not called once with the package file"
expect_log '^omakana enable$'
reject_log '^systemctl --user restart'

# 2. 更新 (omarchy-fcitx5 が動いている)
run_case update FAKE_INSTALLED=0.1.1 FAKE_FCITX_ACTIVE=1
expect_exit_zero
[ "$(count_log '^pacman -U ')" = 1 ] || fail "pacman -U was not called once"
pac=$(grep -n '^pacman -U ' "$log" | cut -d: -f1 | head -n1 || true)
rest=$(grep -n '^systemctl --user restart omarchy-fcitx5$' "$log" | cut -d: -f1 | head -n1 || true)
ena=$(grep -n '^omakana enable$' "$log" | cut -d: -f1 | head -n1 || true)
if [ -z "$pac" ] || [ -z "$rest" ] || [ -z "$ena" ]; then
    fail "expected pacman -U, systemctl restart and omakana enable"
fi
[ "$pac" -lt "$rest" ] && [ "$rest" -lt "$ena" ] || fail "wrong order: $pac, $rest, $ena"

# 3. 同じ版が入っている
run_case same FAKE_INSTALLED=0.2.0-1
expect_exit_zero
reject_log 'releases/download'
reject_log '^pacman -U '
reject_log '^systemctl --user restart'
expect_log '^omakana enable$'
grep -q 'もう最新' "$out" || fail "expected the up-to-date message"

# 4. チェックサム不一致
run_case checksum FAKE_CHECKSUM_BAD=1
expect_exit_nonzero
reject_log '^pacman -U '
reject_log '^omakana enable$'

# 5. aarch64
run_case arch FAKE_ARCH=aarch64
expect_exit_nonzero
reject_log '^curl '
reject_log '^pacman -U '

# 6. enable が失敗し続ける
run_case retry FAKE_ENABLE_FAIL=1
expect_exit_zero
[ "$(count_log '^omakana enable$')" = 10 ] || fail "omakana enable was not called 10 times"
grep -q 'ログインし直して' "$out" || fail "expected the login-again message"

# 7. OMAKANA_VERSION を指定する
run_case version OMAKANA_VERSION=v0.1.1
expect_exit_zero
reject_log 'releases/latest'
expect_log 'curl .*releases/download/v0\.1\.1/omakana-0\.1\.1-1-x86_64\.pkg\.tar\.zst'
expect_log '^pacman -U (--noconfirm )?/.*omakana-0\.1\.1-1-x86_64\.pkg\.tar\.zst$'
expect_log '^omakana enable$'

# 8. パイプで渡す
run_piped piped
expect_exit_zero
[ "$(count_log '^pacman -U (--noconfirm )?/.*omakana-0\.2\.0-1-x86_64\.pkg\.tar\.zst$')" = 1 ] ||
    fail "pacman -U was not called once with the package file"
expect_log '^omakana enable$'
reject_log '^systemctl --user restart'

echo "install.sh: 8 tests passed"

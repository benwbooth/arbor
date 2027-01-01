#!/usr/bin/env bash
# Exercise real wl-clipboard clients in a private compositor.
set -euo pipefail
ulimit -c 0
arbor=$(realpath -e "${1:?pass the built Arbor binary}")
rt=$(mktemp -d)
export HOME=$rt XDG_RUNTIME_DIR=$rt ARBOR_WAYLAND_DISPLAY=wayland-test ARBOR_SOCKET=$rt/arbor.sock
unset DISPLAY WAYLAND_DISPLAY WAYLAND_SOCKET ARBOR_CONFIG
cleanup() {
    if [[ -n ${owner:-} ]]; then kill "$owner" 2>/dev/null || true; fi
    kill "$pid" 2>/dev/null || true
    wait || true
    rm -rf -- "$rt"
}
timeout 15 "$arbor" --headless &
pid=$!
trap cleanup EXIT
export WAYLAND_DISPLAY=$ARBOR_WAYLAND_DISPLAY
for _ in {1..100}; do [[ -S $rt/$WAYLAND_DISPLAY ]] && break; sleep .02; done
[[ -S $rt/$WAYLAND_DISPLAY ]]
rc=0
timeout 3 wl-paste --list-types >"$rt/types" 2>"$rt/error" || rc=$?
[[ $rc == 1 && ! -s $rt/types ]]
[[ $("$arbor" msg windows) == *'"Windows":[]'* ]]
payload="Arbor clipboard $BASHPID"
timeout 10 wl-copy --foreground "$payload" &
owner=$!
sleep .4
actual=$(timeout 4 wl-paste --no-newline)
[[ $actual == "$payload" ]]
echo "Clipboard round trip passed"

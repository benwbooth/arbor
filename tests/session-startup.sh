#!/usr/bin/env bash
set -euo pipefail
arbor=$(realpath -e "${1:?pass the built Arbor binary}")
rt=$(mktemp -d)
trap 'rm -rf -- "$rt"' EXIT
cd "$rt"
cat >config.kdl <<'KDL'
spawn-at-startup "/bin/sh" "-c" "printf '%s' \"$1\" > direct" "sh" "a b=c"
spawn-sh-at-startup "v=ok; echo \"$WAYLAND_DISPLAY $ARBOR_SOCKET $v\" > shell"
KDL
run() {
    env -i PATH="$PATH" HOME="$rt" XDG_RUNTIME_DIR="$rt" ARBOR_MAX_MS=800 \
        ARBOR_SOCKET="$rt/arbor.sock" ARBOR_WAYLAND_DISPLAY=wayland-test \
        timeout 5 "$arbor" --headless "$@"
}
run --session -c "$rt/config.kdl" -- /bin/sh -c 'echo started > explicit'
[[ $(cat direct) == "a b=c" ]]
[[ $(cat shell) == "wayland-test $rt/arbor.sock ok" ]]
[[ $(cat explicit) == started ]]
rm direct shell
run -c "$rt/config.kdl" --screenshot "$rt/frame.png"
[[ -s frame.png && ! -e direct && ! -e shell ]]
if run --session -c "$rt/missing.kdl"; then exit 1; fi
[[ $(ARBOR_DRM_DEVICE="$rt/no-card" "$arbor" --print-drm-device) == "$rt/no-card" ]]
rc=0
env -i HOME="$rt" PATH="$PATH" XDG_RUNTIME_DIR="$rt" ARBOR_DRM_DEVICE="$rt/no-card" \
    timeout 3 "$arbor" --session -c "$rt/config.kdl" || rc=$?
[[ $rc == 1 && ! -e direct ]]
echo "Session startup checks passed"

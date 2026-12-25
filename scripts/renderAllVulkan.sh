#!/usr/bin/env bash
# Renders the test scenes on the GPU (--vulkan), several at the same time. The
# PNG images and the logs go to outputVulkan/. It only renders: testVulkan.py
# compares with the golden images. The scenes are the ones of vulkanLimits.txt.
#
#   scripts/renderAllVulkan.sh [scenes at the same time]
set -euo pipefail

JOBS="${1:-8}"
if [[ ! "$JOBS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Usage: $0 [scenes at the same time]" >&2
    exit 2
fi

start_time=$(date +%s)

ROOT="$(pwd)"
POVRAY_BIN="${ROOT}/build/povray"
OUTPUT="${ROOT}/outputVulkan"
FAILED="${OUTPUT}/failed.log"

mkdir -p "$OUTPUT"
: >"$FAILED"

render_scene() {
    local scene="$1"
    local name="${scene##*/}"
    local file
    file=$(find "${ROOT}/etc/${scene%%/*}" -name "${name}.pov" -print -quit)
    if [[ -z "$file" ]]; then
        echo "$scene" >>"$FAILED"
        return
    fi

    mkdir -p "${OUTPUT}/${scene%%/*}"
    rm -f "${OUTPUT}/${scene}.png"
    cd "$(dirname "$file")"
    # Relative, because the program limits the length of the paths
    "$POVRAY_BIN" \
        "+l$(realpath --relative-to=. "${ROOT}/etc/include")" \
        "+i${name}.pov" \
        "+o$(realpath -m --relative-to=. "${OUTPUT}/${scene}.png")" \
        +w1280 +h800 -d -v +x --vulkan ${EXTRA_POVRAY_OPTS:-} \
        >"${OUTPUT}/${scene}_stdout.log" 2>"${OUTPUT}/${scene}_stderr.log" ||
        echo "$scene" >>"$FAILED"
}

started=0
running=0
finished=0

wait_for_one() {
    wait -n
    running=$((running - 1))
    finished=$((finished + 1))
    printf "." >&2
    if ((finished % 50 == 0)); then
        printf "\n" >&2
    elif ((finished % 10 == 0)); then
        printf " " >&2
    fi
}

while read -r scene _; do
    if [[ -z "$scene" || "$scene" == "#"* ]]; then
        continue
    fi
    if ((running == JOBS)); then
        wait_for_one
    fi
    render_scene "$scene" </dev/null &
    running=$((running + 1))
    started=$((started + 1))
done <"${ROOT}/scripts/vulkanLimits.txt"
while ((running > 0)); do
    wait_for_one
done
printf "\n" >&2

elapsed_seconds=$(($(date +%s) - start_time))
echo "${started} scenes rendered, ${JOBS} at the same time. Total execution time: ${elapsed_seconds} seconds."
if [[ -s "$FAILED" ]]; then
    echo "$(wc -l <"$FAILED") failed (see outputVulkan/<scene>_stderr.log): $(tr '\n' ' ' <"$FAILED")" >&2
    exit 1
fi

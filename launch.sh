#!/bin/bash
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
if [[ -f "$here/bono-0.1-preview.fwsc" ]]; then
    image="$here/bono-0.1-preview.fwsc"
    emulator="$here/fm1-live"
    state="$here/bono-preview-state.bin"
else
    image="$here/build/felucca.fwsc"
    emulator="${FM1_EMULATOR:-/Users/p/Downloads/AMBplus_Codex_Execute_All_v1_7/release/tono-0.92-opt/fm1-live}"
    state="$here/build/bono-preview-state.bin"
fi
exec "$emulator" --fwsc "$image" --flash "${BONO_EMULATOR_STATE:-$state}" --midi none --mhz 240 --flash-chip uc25hq80 "$@"

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ -f "$here/VERSION" ]; then
    version=$(cat "$here/VERSION")
    image="$here/bono-$version.fwsc"
    emulator="$here/fm1-live"
    state="$here/bono-state-$version.bin"
else
    image="$here/build/felucca.fwsc"
    if [ ! -f "$image" ]; then
        version=$(sed -n 's/^#define TONO_RELEASE_VERSION "\([^"]*\)"/\1/p' "$here/firmware/src/tono_version.h")
        image="$here/build/bono-$version.fwsc"
    fi
    emulator=${FM1_EMULATOR:-fm1-live}
    state="$here/build/bono-state.bin"
fi
exec "$emulator" --fwsc "$image" --flash "${BONO_EMULATOR_STATE:-$state}" --midi none --mhz 240 --flash-chip uc25hq80 "$@"

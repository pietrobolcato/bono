#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Noninteractive host tests; no physical-device IO, no golden/budget updates.
set -eu
AMB_PROJECT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$AMB_PROJECT"
mkdir -p build/host build/amb-ui
"${PYTHON:-python3}" tests/tono_boot_payload_test.py build
cc -O1 -w -Ibuild/gen -Ifirmware/src tests/bono_splice_test.c -lm -o build/host/bono_splice_test
build/host/bono_splice_test
cc -O1 -w -Ibuild/gen -Ifirmware/src tests/bono_lfo_test.c -lm -o build/host/bono_lfo_test
build/host/bono_lfo_test
cc -O1 -w -Ibuild/gen -Ifirmware/src tests/bono_acid_test.c -lm -o build/host/bono_acid_test
build/host/bono_acid_test
for AMB_TEST in bono_reprise_test bono_port_test bono_master_test bono_grid_test; do
    cc -O1 -w -Ibuild/gen -Ifirmware/src "tests/$AMB_TEST.c" -lm -o "build/host/$AMB_TEST"
    "build/host/$AMB_TEST"
done
cc -O1 -w -Ibuild/gen -Ifirmware/src tests/bono_layers_test.c -lm -o build/host/bono_layers_test
build/host/bono_layers_test
cc -O1 -w -DBONO_SPLASH_ONLY -Ibuild/gen -Ifirmware/src tests/amb_render_test.c -lm -o build/host/bono_splash_test
build/host/bono_splash_test build/amb-ui
for AMB_TEST in amb_pcm_octets_test amb_controls_test amb_policy_test amb_music_test; do
    cc -std=c11 -O2 -Wall -Wextra -Werror "tests/$AMB_TEST.c" -o "build/host/$AMB_TEST"
    "build/host/$AMB_TEST"
done
for AMB_TEST in amb_arp_test amb_manual_arp_test amb_melody_test amb_calm_breaks_test amb_layer_recall_test amb_phrase_memory_test amb_song_settings_test amb_a22_bank_test amb_acid_phrase_test amb_evolve_layer_test amb_sound_variations_test amb_soft_knee_test amb_tremolo_test amb_headroom_test amb_native_test amb_feedback_test amb_transition_test amb_live_filter_test amb_dual_lfo_test amb_normal_playback_test amb_handoff_test amb_min_release_test amb_texture_test amb_generation_test amb_garden_test amb_ensemble_test amb_routing_test amb_volume_audio_test amb_overlap_test amb_monitor_test amb_bar_octave_test amb_landscape_test amb_zen_test amb_auto_travel_test amb_take_test amb_ensemble_clocks_test amb_render_test; do
    cc -O1 -w -Ibuild/gen -Ifirmware/src "tests/$AMB_TEST.c" -lm -o "build/host/$AMB_TEST"
    case "$AMB_TEST" in
        amb_volume_audio_test) build/host/amb_volume_audio_test 0 && build/host/amb_volume_audio_test 100 ;;
        amb_native_test) build/host/amb_native_test build/amb-demo.wav ;;
        amb_render_test) build/host/amb_render_test build/amb-ui ;;
        *) "build/host/$AMB_TEST" ;;
    esac
done
# The firmware's compact USB resampler and its actual sample packet handler.
set -- -O2 -DT_CDC=1 -DHALF_FRAMES=128 -Ibuild/gen
if [ "$(uname -s)" = Darwin ]; then set -- "$@" '-D__attribute__(x)='; fi
cc "$@" tests/amb_uac_take_test.c -lm -o build/host/amb_uac_take_test
build/host/amb_uac_take_test
printf '%s\n' 'AMB+ targeted tests completed. Also run the full JIANT suite against an AMBPLUS=0 build and exact-package emulator tests; see ambplus/README.md.'

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# OberVave's host tests (no hardware). Run from the repo root after building, the SMK-37 first, the FM-1 last
# (both boards write the same build/ intermediates; the tests expect the FM-1 binaries):
#   BOARD=smk37 sh build.sh; BOARD=smk37 MODEL=elite sh build.sh; BOARD=smk37 MODEL=mke sh build.sh; sh build.sh
#   sh tests/run_tests.sh
# The FM-1 app on the host (tests/run_host.sh), the SMK-37 mapping (tests/smk_ui_test.py), the flash map, the
# update path (ota.c, the loader, tools/fm1_install.py; from the fm1-to-smk37 kit's reference layer,
# genkigenki/sloop-fm1 smk37) and the packages.
set -e
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"   # (fm1pkg_make.py: the SDK files of a package)
cd "$(dirname "$0")/.."
OUT=build/host
mkdir -p "$OUT"
CC="${CC:-cc} -O1 -Wall -Wno-unused-function"
fail=0
run() { echo "== $1"; shift; "$@" || fail=1; }

[ -f build/obervave.fwsc ] || { echo "run ./build.sh first"; exit 1; }

run "FM-1 app on the host: the default script plays, screens and sound" sh tests/run_host.sh
run "SMK-37 app on the host: the default script" env BOARD=smk37 sh tests/run_host.sh
run "MIDI clock: the beats and the tracks stay on the master's quarters for minutes (no drift)" python3 tests/clock_sync_test.py
run "SMK-37 mapping: step pads, REC pads, fader banks, wheels, outer keys" python3 tests/smk_ui_test.py
run "MIDI clock out (3.7, the SETUP page): START, 24 clocks a quarter, STOP; off: nothing" python3 tests/clock_out_test.py
run "flash saves wait for real silence (an erase stops the audio ~50 ms): effect tails too, never lost" python3 tests/quiet_save_test.py
run "keys held through a program change to MONO / UNISON / the arp: let go, no note hangs" python3 tests/held_switch_test.py
run "hanging notes: the repros (tracks, octave, MIDI channels, MONO hand-over, REC pads)" python3 tests/hang_test.py
run "SIDECHAIN (4.1): a kick ducks the pad, muted too, switched on the fly; the kick stays; no step" python3 tests/sidechain_test.py
run "recording: a note held through a K3 track change ends on the track it began on" python3 tests/rec_track_test.py
run "the whole panel fuzzed under ASan + UBSan (both boards): no memory error, no overflow" python3 tests/fuzz_ui.py --n 12 --seed 11
run "hanging notes, fuzzed: 150 random bursts of keys, MIDI, programs, modes, tracks, layers, PLAY / REC" python3 tests/fuzz_notes.py --n 150 --seed 7 --transport

$CC -DBOARD_SMK37=1 -Ifirmware/hal -o "$OUT/smk_flash_test" tests/smk_flash_test.c
run "SMK-37 flash map: settings, patterns, owner tag in the store; never the head, BTIF/USRTRIM, USR, key_mac" "$OUT/smk_flash_test"
$CC -o "$OUT/smk_wheel_test" tests/smk_wheel_test.c
run "SMK-37 pitch wheel: the bend is back to 0 at rest, however slowly the wheel was moved" "$OUT/smk_wheel_test"

$CC -Ifirmware/src -o "$OUT/backup_test" tests/backup_test.c
run "backup page's protocol (3.5): HELLO, READ, ERASE, WRITE, DONE, only OberVave's own regions, pack7" "$OUT/backup_test"
$CC -o "$OUT/master_gain_test" tests/master_gain_test.c
run "MASTER gain: steady as before, a glide when the level moves (no click a knob step)" "$OUT/master_gain_test"

$CC -o "$OUT/cpu_meter_test" tests/cpu_meter_test.c
run "CPU meter: a slow half held 2 s on the GLOBAL page, the late halves counted" "$OUT/cpu_meter_test"

$CC -o "$OUT/ota_test" tests/ota_test.c
run "M-UPGRADE entry (FM-1)" "$OUT/ota_test" build/obervave.fwsc
head -c 60000 build/obervave.bin > "$OUT/old_app.bin"
python3 tools/fm1pkg_make.py "$OUT/old_app.bin" build/loader/ota.bin "$OUT/old.fwsc" >/dev/null
$CC -o "$OUT/ldr_screen_test" tests/ldr_screen_test.c
run "update loader's screen (from Skiff): UPDATE MODE, WRITING and its bar, UPDATE FAILED" "$OUT/ldr_screen_test" "$OUT"
$CC -o "$OUT/ldr_test" tests/ldr_test.c
run "update loader (FM-1): other app -> this build" "$OUT/ldr_test" "$OUT/old.fwsc" build/obervave.fwsc

# SMK-37: the OTA staging and the loader windows on SMK-layout packages (made here from the FM-1 binaries: only the
# layout and the protocol are under test), then the real SMK packages
python3 tools/fm1pkg_make.py --board smk37 build/obervave.bin build/loader/ota.bin "$OUT/smk_new.fwsc" >/dev/null
python3 tools/fm1pkg_make.py --board smk37 "$OUT/old_app.bin" build/loader/ota.bin "$OUT/smk_old.fwsc" >/dev/null
run "SMK-37 package layout (fm1pkg_make --board smk37): PRCT 0x9D000, stock region table" \
    python3 tests/smk_pkg_test.py "$OUT/smk_new.fwsc" "SMK-37 Pro_900"
$CC -DBOARD_SMK37=1 -o "$OUT/ota_test_smk" tests/ota_test.c
run "M-UPGRADE entry, SMK-37 Pro (staging 0xBB000, parm ota-SMK-37 Pro_016)" "$OUT/ota_test_smk" "$OUT/smk_new.fwsc"
for m in 1 2; do
    $CC -DBOARD_SMK37=1 -DT_MODEL=$m -o "$OUT/ota_test_smk_m$m" tests/ota_test.c
    run "M-UPGRADE entry, SMK-37 model $m (1 Elite, 2 MKE-P37): identity and parm under its name" "$OUT/ota_test_smk_m$m" "$OUT/smk_new.fwsc"
done
$CC -DBOARD_SMK37=1 -o "$OUT/ldr_test_smk" tests/ldr_test.c
run "update loader, SMK-37: app area 0x4000-0x9CFFF, protected ranges untouched" "$OUT/ldr_test_smk" "$OUT/smk_old.fwsc" "$OUT/smk_new.fwsc"
found=0
for m in ":SMK-37 Pro_95" "-elite:SMK-37 Elite_95" "-mke:MKE-P37_95"; do
    for f in build/obervave*-smk37${m%%:*}.fwsc; do
        [ -f "$f" ] || continue
        found=1
        v=$(echo "$f" | sed -n 's/.*obervave-\([0-9]\)\.\([0-9]\).*/\1\2/p'); v=${v:-00}   # (95XY since 3.0.1; 00: a dev build)
        run "SMK-37 package $f: layout, identity ${m#*:}$v, the loader marker" python3 tests/smk_pkg_test.py "$f" "${m#*:}$v"
    done
done
[ "$found" = 1 ] || echo "(no SMK-37 packages in build/: BOARD=smk37 sh build.sh first)"

NODE=$(command -v node || true)
if [ -n "$NODE" ] && [ -f docs/sim/obervave.wasm ]; then
    run "browser simulator (docs/sim, web/sim/build.sh): boots, sounds, the screen, speed, storage, the worklet; = the host build" "$NODE" tests/sim_test.mjs
else
    echo "(no node or no docs/sim/obervave.wasm: the browser simulator's test is skipped)"
fi

run "installer (tools/fm1_install.py): FM-1 and SMK-37, install and the update-mode resume check the model" python3 tests/install_test.py

[ "$fail" = 0 ] && echo "ALL TESTS PASSED" || echo "SOME TESTS FAILED"
exit "$fail"

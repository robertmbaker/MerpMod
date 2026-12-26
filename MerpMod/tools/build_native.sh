#!/usr/bin/env bash
# GPL-3.0-or-later. Native GNU SH build including generated DynamicRamtune config.
# Usage: bash tools/build_native.sh [source-root] [output.mot] [target]
# GNUSH_ROOT overrides toolchain root. SSM_B7_WRITE_OVERRIDE=0/1 overrides Switch.h.
# KNOCK_SLOT_RECORDER_OVERRIDE=1 adds the experimental A2TB000N knock slot recorder.
# MERPMOD_A2UI_BENCH=1 opts into isolated A2UI001L A8/B7 qualification output.
set -eu
M="${1:-$(cd "$(dirname "$0")/.." && pwd)}"
TARGET="${3:-${TARGETROM:-A2TB000N}}"
[[ "$TARGET" =~ ^[A-Za-z0-9_]+$ ]] || { printf 'Invalid target identifier\n' >&2; exit 1; }
BENCH="${MERPMOD_A2UI_BENCH:-0}"
case "$BENCH" in
  0) ;;
  1)
    [ "$TARGET" = A2UI001L ] || { printf 'Bench build is only for A2UI001L\n' >&2; exit 1; }
    [ -z "${2:-}" ] || { printf 'Bench build chooses its own output\n' >&2; exit 1; }
    if [ -n "${SSM_EXTENDED_READ_OVERRIDE:-}${SSM_B7_WRITE_OVERRIDE:-}${SSM_PORT_TEST_BUILD:-}" ]; then
      printf 'Bench build owns all three feature overrides; unset them first\n' >&2
      exit 1
    fi
    SSM_EXTENDED_READ_OVERRIDE=1
    SSM_B7_WRITE_OVERRIDE=1
    SSM_PORT_TEST_BUILD=1
    ;;
  *) printf 'MERPMOD_A2UI_BENCH must be 0 or 1\n' >&2; exit 1 ;;
esac
[ -f "$M/Targets/$TARGET/$TARGET.h" ] || { printf 'Target header missing\n' >&2; exit 1; }
TC="${GNUSH_ROOT:-/c/Program Files (x86)/Renesas/Hew/Tools/KPIT/GNUSH-ELF/v13.01/sh-elf}"
if command -v cygpath >/dev/null 2>&1; then
  TC_POSIX="$(cygpath -u "$TC")"
  TCW="$(cygpath -w "$TC")"
  native_path() { cygpath -w "$1"; }
  export TCDIR="$(cygpath -d "$TCW")"
  export PROJDIR="$(cygpath -d "$M")"
else
  TC_POSIX="$TC"; TCW="$TC"
  native_path() { printf '%s' "$1"; }
  export TCDIR="$TC" PROJDIR="$M"
fi
export PATH="$TC_POSIX/bin:$TC_POSIX/libexec/gcc/sh-elf/4.7-GNUSH_v13.01:$PATH"
export TARGETROM="$TARGET"
CC="${CC:-sh-elf-gcc}"
AS="${AS:-sh-elf-as}"
W="$M/build/$TARGET/work"
OUT="${2:-$M/build/$TARGET/$TARGET.mot}"
if [ "$BENCH" = 1 ]; then
  BENCH_ROOT="$M/build/A2UI001L-bench"
  mkdir -p "$BENCH_ROOT"
  RUN="$(mktemp -d "$BENCH_ROOT/run-XXXXXXXX")"
  W="$RUN/work"
  OUT="$RUN/A2UI001L-bench.mot"
  printf 'A2UI001L bench qualification only (A8=1, B7=1, port-test=1): %s\n' "$RUN"
fi
mkdir -p "$W" "$(dirname "$OUT")"
if [ -f "$M/Targets/$TARGET/push_v2.tsv" ]; then
  python "$(native_path "$M/tools/generate_push_v2.py")" --target "$TARGET" --output "$(native_path "$W/PushV2Catalog.h")"
  cmp "$W/PushV2Catalog.h" "$M/Targets/$TARGET/PushV2Catalog.h"
fi
FEATURE_FLAGS=()
if [ -n "${SSM_B7_WRITE_OVERRIDE:-}" ]; then
  case "$SSM_B7_WRITE_OVERRIDE" in 0|1) ;; *) printf 'B7 override must be 0 or 1\n' >&2; exit 1;; esac
  FEATURE_FLAGS=(-D "SSM_B7_WRITE=$SSM_B7_WRITE_OVERRIDE")
fi
if [ -n "${KNOCK_SLOT_RECORDER_OVERRIDE:-}" ]; then
  [ "$TARGET" = A2TB000N ] || { printf 'The knock slot recorder is only for A2TB000N\n' >&2; exit 1; }
  case "$KNOCK_SLOT_RECORDER_OVERRIDE" in 0|1) ;; *) printf 'Knock recorder override must be 0 or 1\n' >&2; exit 1;; esac
  FEATURE_FLAGS+=(-D "KNOCK_SLOT_RECORDER=$KNOCK_SLOT_RECORDER_OVERRIDE")
fi
if [ -n "${SSM_EXTENDED_READ_OVERRIDE:-}" ]; then
  case "$SSM_EXTENDED_READ_OVERRIDE" in 0|1) ;; *) printf 'Extended read override must be 0 or 1\n' >&2; exit 1;; esac
  FEATURE_FLAGS+=(-D "SSM_EXTENDED_READ=$SSM_EXTENDED_READ_OVERRIDE")
fi
if [ -n "${SSM_PORT_TEST_BUILD:-}" ]; then
  case "$SSM_PORT_TEST_BUILD" in 0|1) ;; *) printf 'Port-test flag must be 0 or 1\n' >&2; exit 1;; esac
  FEATURE_FLAGS+=(-D "SSM_PORT_TEST_BUILD=$SSM_PORT_TEST_BUILD")
fi
if [ ! -s "$W/libMerpMod.a" ]; then
  printf '== Generate optlib math archive ==\n'
  sh-elf-libgen --compiler-options=-m2e,-mrenesas,-mieee,-Os,-fdata-sections,-ffunction-sections,-falign-jumps,-fno-function-cse,-funit-at-a-time \
    --output="$(native_path "$W/libMerpMod.a")" --select-lib=optlib --header-files=math
  [ -s "$W/libMerpMod.a" ] || { printf 'Library generation produced no archive\n' >&2; exit 1; }
fi
CFLAGS=(-Wall -c -x c -m2e -mb -mrenesas -mieee
  -I "$TCW/sh-elf/sh-elf/optlibinc"
  -I "$TCW/sh-elf/lib/gcc/sh-elf/4.7-GNUSH_v13.01/optlibinc"
  -I "$(native_path "$M/include")" -I "$(native_path "$M/Targets/$TARGET")"
  -D "_TARGET_HEADER_=$TARGET.h" -nostdinc -g -g2)
ASFLAGS=(--isa=sh2e --big --fatal-warnings --renesas
  -I "$(native_path "$W")" -I "$(native_path "$M/asm")" --gdwarf2)
rm -f "$W"/*.o
printf '== C ==\n'
while IFS= read -r f; do
  o="$W/$(basename "${f%.*}").o"
  if [ -f "${f%.c}.asmflags" ]; then
    printf '  %s (generated assembly config)\n' "$f"
    fl=$(< "${f%.c}.asmflags")
    fl=${fl//\$TCDIR/$TCDIR}
    fl=${fl//\$PROJDIR/$PROJDIR}
    fl=${fl//\$TARGETROM/$TARGETROM}
    # The trusted source flag file uses space-free TCDIR/PROJDIR expansions.
    # shellcheck disable=SC2086
    "$CC" $fl "${FEATURE_FLAGS[@]}" -o "$(native_path "$W/$(basename "${f%.*}").s")" "$(native_path "$f")"
  else
    [ ! -f "${f%.c}.objflags" ] || { printf 'Unsupported per-file objflags: %s\n' "$f" >&2; exit 1; }
    printf '  %s\n' "$f"
    "$CC" "${CFLAGS[@]}" "${FEATURE_FLAGS[@]}" -o "$(native_path "$o")" "$(native_path "$f")"
  fi
done < <(find "$M" -name '*.c' ! -path "$M/build/*" | sort)
printf '== SH-2E assembly ==\n'
while IFS= read -r f; do
  [ ! -f "${f%.s}.flags" ] || { printf 'Unsupported per-file asm flags: %s\n' "$f" >&2; exit 1; }
  printf '  %s\n' "$f"
  "$AS" "${ASFLAGS[@]}" -o "$(native_path "$W/$(basename "${f%.*}").o")" "$(native_path "$f")"
done < <(find "$M/asm" -name '*.s' | sort)
link_output() {
  sh-elf-ld "$(native_path "$W")"/*.o \
    -L "$TCW/lib/gcc/sh-elf/4.7-GNUSH_v13.01" \
    -L "$TCW/lib/gcc/sh-elf/4.7-GNUSH_v13.01/mrenesas/m2e" \
    -L "$(native_path "$W")" -renesas --start-group -l MerpMod -l gcc-Os-4-200 -l gcc --end-group \
    -e _ResetHandler -T "$(native_path "$M/include/LinkerScript.txt")" \
    -T "$(native_path "$M/Targets/$TARGET/$TARGET.txt")" "$@"
}
printf '== Link S-record + ELF/map ==\n'
link_output -EB --oformat srec -o "$(native_path "$OUT")" -Map "$(native_path "$OUT.map")"
link_output -EB -o "$(native_path "$OUT.elf")"
if [ "$BENCH" = 1 ]; then
  # The A8 check needs a stock ROM: see tools/ssm_extended_read/check_image.py.
  for service in b7; do
    report="$RUN/verify-$service.json"
    python "$(native_path "$M/tools/verify_ssm_$service.py")" "$(native_path "$OUT")" \
      --report "$(native_path "$report")"
    # The verifiers also return success for a correctly disabled service.
    python -c 'import json, sys; sys.exit(None if json.load(open(sys.argv[1]))[sys.argv[2]] is True else sys.argv[2] + " must be true")' \
      "$(native_path "$report")" "${service^^}_enabled"
  done
fi
printf 'BUILD COMPLETE: %s\nELF: %s.elf\nMAP: %s.map\n' "$OUT" "$OUT" "$OUT"

#!/usr/bin/env bash
set -euo pipefail
PROJECT_ROOT=$(cd -- "$(dirname -- "$0")/.." && pwd)
TEST_BUILD=$(mktemp -d)
export PYTHONDONTWRITEBYTECODE=1
python3 "$PROJECT_ROOT/tests/static_audit.py"
python3 "$PROJECT_ROOT/tests/make_greet_power_variants.py" "$TEST_BUILD"
for name in exercise_tests native_tests frog_small_lift_tests handstand_sync_tests roll_peak_hold_tests right_roll_tests time_control_tests independent_time_tests greet_support_tests greet_wave_tests greet_power_tests pee_support_tests handstand_full_adc_tests http_tests; do
  includes=(-I"$PROJECT_ROOT/tests/stubs" -I"$TEST_BUILD")
  if [[ "$name" == http_tests ]]; then includes=(-I"$PROJECT_ROOT/tests/http_stubs" "${includes[@]}"); fi
  c++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-rtti -fno-exceptions "${includes[@]}" "$PROJECT_ROOT/tests/$name.cpp" -o "$TEST_BUILD/$name"
  "$TEST_BUILD/$name"
done
python3 "$PROJECT_ROOT/tests/check_config.py"
printf '%s\n' 'PASS: independent-time and preserved-gait regression suite'

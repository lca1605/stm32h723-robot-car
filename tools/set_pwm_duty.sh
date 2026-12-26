#!/usr/bin/env sh
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 <duty-percent: 1..99>" >&2
    exit 2
fi

case "$1" in
    ''|*[!0-9]*)
        echo "Duty must be an integer from 1 to 99." >&2
        exit 2
        ;;
esac

percent=$1
if [ "$percent" -lt 1 ] || [ "$percent" -gt 99 ]; then
    echo "Duty must be in the range 1..99." >&2
    exit 2
fi

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
project_dir=$(CDPATH= cd -- "$script_dir/.." && pwd)
source_file="$project_dir/src/main.c"
ticks=$((percent * 3200 / 100))

if ! grep -Eq '^#define PWM_DUTY_TICKS [0-9]+U$' "$source_file"; then
    echo "Cannot find PWM_DUTY_TICKS in $source_file." >&2
    exit 1
fi

sed -i -E "s/^#define PWM_DUTY_TICKS [0-9]+U$/#define PWM_DUTY_TICKS ${ticks}U/" "$source_file"

if [ ! -f "$project_dir/build/CMakeCache.txt" ]; then
    cmake -S "$project_dir" -B "$project_dir/build" \
        -DCMAKE_TOOLCHAIN_FILE="$project_dir/cmake/arm-none-eabi-gcc.cmake"
fi
cmake --build "$project_dir/build"

echo "Built PWM ${percent}% (${ticks}/3200 ticks): $project_dir/build/fk723m1_blink.elf"

if ! command -v st-info >/dev/null 2>&1 || ! command -v openocd >/dev/null 2>&1; then
    echo "Missing st-info or openocd; firmware was built but not flashed." >&2
    exit 1
fi

probe_output=$(st-info --probe)
printf '%s\n' "$probe_output"
case "$probe_output" in
    *"chipid:     0x483"*"dev-type:   STM32H72x_H73x"*) ;;
    *)
        echo "STM32H723 probe not detected; refusing to flash." >&2
        exit 1
        ;;
esac

openocd -f interface/stlink.cfg -f target/stm32h7x.cfg \
    -c "program $project_dir/build/fk723m1_blink.elf verify reset exit"
echo "Flashed and verified PWM ${percent}% successfully."

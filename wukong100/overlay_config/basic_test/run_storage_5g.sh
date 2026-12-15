#!/bin/sh
# SPDX-License-Identifier: Apache-2.0

set -eu

probe=${1:-$(dirname "$0")/basicTest}
suite=${2:-all}
target_kib=$((5 * 1024 * 1024))
tolerance_kib=$((64 * 1024))
low_kib=$((target_kib - tolerance_kib))
high_kib=$((target_kib + tolerance_kib))
file_mib=256

fail()
{
    printf 'FAIL %s\n' "$*" >&2
    exit 1
}

available_kib()
{
    df_output=$(df -kP "$1") || fail "cannot run df for $1"
    {
        IFS= read -r header && read -r filesystem blocks used available remaining
    } <<EOF || fail "cannot read disk usage for $1"
$df_output
EOF
    case "$available" in
        ''|*[!0-9]*) fail "cannot read available space for $1" ;;
    esac
    printf '%s\n' "$available"
}

check_space()
{
    current=$(available_kib "$work")
    printf '%s available_KiB=%s\n' "$1" "$current"
    [ "$current" -ge "$low_kib" ] && [ "$current" -le "$high_kib" ] || fail 'outside the 5 GiB window'
}

[ -x "$probe" ] || fail "missing executable $probe"
case "$suite" in
    seq) set -- seq-read seq-write ;;
    all) set -- seq-read seq-write rand-read rand-write ;;
    *) fail 'usage: run_storage_5g.sh [PROBE] [seq|all]' ;;
esac
[ -d /data/local/tmp ] || fail 'device test directory unavailable'
work=$(mktemp -d /data/local/tmp/erofs-5g.XXXXXX)
test_file="$work/io.bin"
filler="$work/fill.bin"
cleanup()
{
    rm -f "$test_file" "$filler"
    rmdir "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

printf 'test_dir=%s target_KiB=%s window_KiB=[%s,%s]\n' "$work" "$target_kib" "$low_kib" "$high_kib"
printf 'probe=%s\n' "$probe"
printf 'modes=%s\n' "$*"
uname -a
grep -E '^[^[:space:]]+ /(data|system|vendor|sys_prod) |^[^[:space:]]+ / (ext4|erofs) ' /proc/mounts
df -kP /data "$work"
data_device=$(stat -c %d /data)
work_device=$(stat -c %d "$work")
[ "$data_device" = "$work_device" ] || fail 'test directory must be on /data'
free_work=$(available_kib "$work")
[ "$free_work" -ge "$((target_kib + file_mib * 1024))" ] || fail 'insufficient space to prepare the test file'

dd if=/dev/urandom of="$test_file" bs=1048576 count="$file_mib"
sync
free_work=$(available_kib "$work")
while [ "$free_work" -gt "$high_kib" ]; do
    chunk_mib=$(((free_work - target_kib) / 1024))
    if [ "$chunk_mib" -gt 1024 ]; then
        chunk_mib=1024
    fi
    dd if=/dev/urandom bs=1048576 count="$chunk_mib" >> "$filler"
    sync
    next_free=$(available_kib "$work")
    [ "$next_free" -lt "$free_work" ] || fail 'filling did not reduce available space'
    free_work=$next_free
    printf 'fill available_KiB=%s\n' "$free_work"
done

sleep 30
check_space ready
for mode in "$@"; do
    for round in 1 2 3; do
        check_space "$mode round=$round before"
        "$probe" "$mode" "$test_file"
        check_space "$mode round=$round after"
        sleep 10
    done
done
printf 'PASS sampling complete; compare the two images on the host\n'

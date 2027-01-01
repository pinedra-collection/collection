#!/bin/sh
# Exercise the production parser without touching any game files or display registers.
set -eu
cd "$(dirname "$0")"
. ./display.sh
conf=$(mktemp)
trap 'rm -f "$conf"' EXIT
check() {
    pw64_settings "$conf"
    actual="$PW64_ASPECT/$PW64_4X3_HEIGHT/$PW64_RENDER_HZ/$PW64_LOD/$PW64_MIPMAPS/$PW64_MSAA/$PW64_ANALOG_CAMERA"
    if [ "${PW64_KUN_N64-unset}" != "${3-unset}" ]; then
        echo "Expected PW64_KUN_N64=${3-unset}, saw ${PW64_KUN_N64-unset}" >&2
        exit 1
    fi
    if [ "${PND_THREE_POINT-unset}" != "${2-unset}" ]; then
        echo "Expected PND_THREE_POINT=${2-unset}, saw ${PND_THREE_POINT-unset}" >&2
        exit 1
    fi
    if [ "$actual" != "$1" ] || [ "$PND_MSAA" != "$PW64_MSAA" ] || [ "$PND_VSYNC" != 1 ]; then
        cat "$conf" >&2
        echo "Expected $1, saw $actual" >&2
        exit 1
    fi
}
# An inherited override, an absent setting and an invalid choice must all give bilinear.
export PND_THREE_POINT=1 PW64_KUN_N64=1 PW64_ANALOG_CAMERA=0
check 4:3/480/60/100/1/1/1
printf 'pw_controller=unknown\npw_camera=0\n' >"$conf"
check 4:3/480/60/100/1/1/0
printf 'pw_controller=mister\r\npw_controller=n64' >"$conf"
check 4:3/480/60/100/1/1/1 unset 1
sh -c 'test "${PW64_KUN_N64-unset}" = 1'
printf 'pw_controller=n64\npw_controller=mister\n' >"$conf"
check 4:3/480/60/100/1/1/1
sh -c 'test "${PW64_KUN_N64-unset}" = unset'
printf 'pw_filter=threeish\n' >"$conf"
check 4:3/480/60/100/1/1/1
printf 'pw_filter=bilinear\r\npw_filter=three' >"$conf"
check 4:3/480/60/100/1/1/1 1
sh -c 'test "${PND_THREE_POINT-unset}" = 1'
printf 'pw_filter=three\r\npw_filter=bilinear\r\n' >"$conf"
check 4:3/480/60/100/1/1/1
sh -c 'test "${PND_THREE_POINT-unset}" = unset'
printf 'pw_rate=25\npw_rate=60$(exit 2)\npw_msaa=2\npw_lod=99\npw_camera=Y\npw_mips=00\npw_aspect=bad\n' >"$conf"
check 4:3/480/60/100/1/1/1
printf 'pw_rate=30\r\npw_preset=normal\r\npw_preset=enhanced\r\npw_lod=100' >"$conf"
check 4:3/768/30/100/1/0/1
printf 'pw_preset=enhanced\n' >"$conf"
for PND_SPLASH in 0 1; do
    selected=$PND_SPLASH
    check 4:3/768/60/125/1/0/1
    [ "$PND_SPLASH" = "$selected" ] || exit 1
done
count=0
for mode in normal enhanced; do
for hz in 30 60; do
for shape in 4:3 16:9; do
for res in auto 480; do
for detail in 100 125; do
for mip in 0 1; do
for aa in 0 1; do
for look in 0 1; do
    printf '%s\n' "pw_preset=$mode" "pw_rate=$hz" "pw_aspect=$shape" "pw_size=$res" \
        "pw_lod=$detail" "pw_mips=$mip" "pw_msaa=$aa" "pw_camera=$look" >"$conf"
    case "$mode/$shape/$res" in
        normal/*) expected="4:3/480/$hz/100/1/1/$look" ;;
        enhanced/16:9/480) expected="anamorphic/480/$hz/$detail/$mip/$aa/$look" ;;
        enhanced/4:3/480) expected="4:3/480/$hz/$detail/$mip/$aa/$look" ;;
        enhanced/*/auto) expected="$shape/768/$hz/$detail/$mip/$aa/$look" ;;
    esac
    for controller in mister n64; do
        flag=unset
        if [ "$controller" = n64 ]; then flag=1; fi
        printf '%s\n' "pw_controller=$controller" pw_filter=bilinear >>"$conf"
        check "$expected" unset "$flag"
        echo pw_filter=three >>"$conf"
        check "$expected" 1 "$flag"
        count=$((count+2))
    done
done
done
done
done
done
done
done
done
echo "Passed $count combinations plus defaults, invalid keys and CRLF"

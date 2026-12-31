#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail
unset BUILD_NUMBER SOURCE_DATE_EPOCH
kernel_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
kernel_out="$kernel_root/out/nezha-kernel"
stock_inputs=""
analysis_only=false
while (( $# )); do
    case "$1" in
        --stock|--out)
            (( $# >= 2 )) || { echo "Missing argument for $1" >&2; exit 2; }
            if [[ "$1" == --stock ]]; then stock_inputs="$2"; else kernel_out="$2"; fi
            shift 2 ;;
        --check) analysis_only=true; shift ;;
        -h|--help)
            echo 'Usage: ./build.sh --stock DIR [--out DIR] [--check]'
            echo 'DIR contains the original OS4.0.5.0 vendor_ramdisk/lib/modules and vendor_dlkm/lib/modules trees.'
            exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done
[[ -n "$stock_inputs" ]] || { echo '--stock is required for retained providers and UFS firmware data.' >&2; exit 2; }
stock_inputs="$(cd -- "$stock_inputs" && pwd)"
mkdir -p "$kernel_out"
kernel_out="$(cd -- "$kernel_out" && pwd)"
case "$kernel_out" in /dev/shm|/dev/shm/*) echo 'Use a disk-backed output directory.' >&2; exit 2 ;; esac
exec 9>"$kernel_out/build.lock"
flock 9
python3 "$kernel_root/tools/verify_sources.py" --stamp --record "$kernel_out/source-state-before.json"
python3 "$kernel_root/tools/prepare_inputs.py" --stock "$stock_inputs"
python3 "$kernel_root/scripts/prepare_ufs_firmware.py" --stock "$stock_inputs" \
    --soc "$kernel_root/vendor/xiaomi/sm8850"
read -r kernel_jobs kernel_heap_mb kernel_ram_mb < <(python3 "$kernel_root/tools/resources.py")
[[ "$kernel_jobs" =~ ^[1-9][0-9]*$ ]] || exit 1
cd "$kernel_root"
bazel=(./tools/bazel --output_user_root="$kernel_out/bazel" --output_root="$kernel_out" --host_jvm_args="-Xmx${kernel_heap_mb}m")
flags=(--jobs="$kernel_jobs" --local_resources="memory=$kernel_ram_mb" --config=stamp --config=local
    --kleaf_localversion --defconfig_fragment=//crdroid:branding.config --allow_ddk_unsafe_headers
    --cache_dir="$kernel_out/kleaf-cache" --repo_manifest="$kernel_root:$kernel_root/manifests/stamp.xml"
    --experimental_convenience_symlinks=ignore)
if [[ "$analysis_only" == true ]]; then
    "${bazel[@]}" build "${flags[@]}" --nobuild //crdroid:gki_dist 9>&-
    exit 0
fi
"${bazel[@]}" build "${flags[@]}" --make_jobs="$kernel_jobs" //common:kernel_aarch64 9>&-
"${bazel[@]}" run "${flags[@]}" --make_jobs=1 //crdroid:gki_dist -- --destdir="$kernel_out/dist" 9>&-
python3 "$kernel_root/scripts/stage_kernel.py" --stock "$stock_inputs" --dist "$kernel_out/dist" \
    --out "$kernel_out/staged" --module-list "$kernel_root/crdroid/gki-modules.list" \
    --reference-abi "$kernel_root/common/gki/aarch64/abi.stg" --kernel-kmi 6 --kernel-version 6.12.122
for partition in vendor_ramdisk vendor_dlkm system_dlkm; do
    cp "$kernel_root/configs/module-layout/$partition/"* "$kernel_out/staged/$partition/"
done
python3 "$kernel_root/tools/verify_sources.py" --record "$kernel_out/source-state-after.json"
cmp "$kernel_out/source-state-before.json" "$kernel_out/source-state-after.json" || {
    echo 'Source state changed during compilation; release attestation rejected.' >&2
    exit 1
}

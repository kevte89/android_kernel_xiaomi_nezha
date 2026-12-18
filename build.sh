#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Kernel-only entry point derived from the Nezha ROM's kernel build wrapper.
set -euo pipefail
unset BUILD_NUMBER
nezha_platform="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
nezha_out="$nezha_platform/out/nezha-kernel"
nezha_oem=""
while (( $# )); do
    case "$1" in
        --out|--oem-modules)
            (( $# >= 2 )) || { echo "Missing argument for $1" >&2; exit 2; }
            if [[ "$1" == --out ]]; then nezha_out="$2"; else nezha_oem="$2"; fi
            shift 2 ;;
        -h|--help)
            echo 'Usage: ./build.sh [--out DIR] [--oem-modules DIR]'
            echo 'Requires the pinned manifest dependencies and six original OEM provider modules.'
            exit 0 ;;
        *) echo "Unknown argument: $1" >&2; exit 2 ;;
    esac
done
[[ -x "$nezha_platform/prebuilts/build-tools/linux_musl-x86/bin/py3-cmd" ]] || {
    echo 'Missing toolchains. Sync manifests/default.xml as described in README.md.' >&2
    exit 1
}
mkdir -p "$nezha_out"
nezha_out="$(cd -- "$nezha_out" && pwd)"
exec 9>"$nezha_out/build.lock"
flock 9
trap 'flock -u 9' EXIT
if [[ -n "$nezha_oem" ]]; then nezha_oem="$(cd -- "$nezha_oem" && pwd)"; fi
for nezha_module in clk-qcom debug-regulator panel_event_notifier qcom-dcvs qcom_dma_heaps ufshcd-crypto-qti; do
    if [[ -n "$nezha_oem" ]]; then
        [[ -f "$nezha_oem/$nezha_module.ko" ]] || { echo "Missing OEM input: $nezha_oem/$nezha_module.ko" >&2; exit 1; }
        ln -sfn -- "$nezha_oem/$nezha_module.ko" "$nezha_platform/crdroid/original_modules/$nezha_module.ko"
    fi
    [[ -f "$nezha_platform/crdroid/original_modules/$nezha_module.ko" ]] || {
        echo "Supply the original OS4.0.5.0 $nezha_module.ko using --oem-modules DIR." >&2
        exit 1
    }
done
read -r nezha_jobs nezha_heap_mb nezha_ram_mb < <(python3 - <<'PY'
import os
from pathlib import Path
stats = {k.rstrip(':'): int(v.split()[0]) * 1024
         for k, v in (line.split(':', 1) for line in Path('/proc/meminfo').read_text().splitlines())}
available = stats['MemAvailable']
groups = [(Path('/sys/fs/cgroup'), '', 'memory.max', 'memory.current')]
for line in Path('/proc/self/cgroup').read_text().splitlines():
    _, controllers, group = line.split(':', 2)
    if not controllers:
        groups.append((Path('/sys/fs/cgroup'), group.lstrip('/'), 'memory.max', 'memory.current'))
    elif 'memory' in controllers.split(','):
        groups.append((Path('/sys/fs/cgroup/memory'), group.lstrip('/'),
                       'memory.limit_in_bytes', 'memory.usage_in_bytes'))
for base, group, limit_name, used_name in groups:
    directory = base / group
    while directory == base or base in directory.parents:
        try:
            limit = (directory / limit_name).read_text().strip()
            if limit != 'max':
                cache = dict(line.split() for line in (directory / 'memory.stat').read_text().splitlines())
                reclaimable = int(cache.get('total_inactive_file', cache.get('inactive_file', '0')))
                available = min(available, int(limit) - int((directory / used_name).read_text()) + reclaimable)
        except FileNotFoundError:
            pass
        directory = directory.parent
mb = available // (1024 * 1024)
if mb < 8192:
    raise SystemExit('Less than 8 GiB headroom for GKI compilation/linking; retry with fewer concurrent heavy jobs')
print(min(len(os.sched_getaffinity(0)), max(1, mb // 1024)), max(1024, mb // 5120 * 512), mb * 7 // 10)
PY
)
[[ "${nezha_jobs:-}" =~ ^[1-9][0-9]*$ ]] || exit 1

cd "$nezha_platform"
nezha_log="$nezha_out/kernel-$(date -u +%Y%m%d-%H%M%S).log"
nezha_bazel=(./tools/bazel --output_user_root="$nezha_out/bazel" --output_root="$nezha_out" --host_jvm_args="-Xmx${nezha_heap_mb}m")
nezha_flags=(--jobs="$nezha_jobs" --local_resources="memory=$nezha_ram_mb" --config=stamp --config=local
    --defconfig_fragment=//crdroid:branding.config
    --repo_manifest="$nezha_platform:$nezha_platform/manifests/stamp.xml"
    --experimental_convenience_symlinks=ignore)
{
    "${nezha_bazel[@]}" build "${nezha_flags[@]}" --make_jobs="$nezha_jobs" //common:kernel_aarch64 9>&- || exit "$?"
    "${nezha_bazel[@]}" run "${nezha_flags[@]}" --make_jobs=1 --allow_ddk_unsafe_headers //crdroid:gki_dist -- --destdir="$nezha_out/dist" 9>&- || exit "$?"
} 2>&1 | tee "$nezha_log"

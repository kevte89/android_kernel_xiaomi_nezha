# Xiaomi 17 Ultra kernel

Linux **6.12.122**, Android 16 GKI, **KMI6**, ARM64, **4 KiB** pages.
Used by crDroid 13.2 for Xiaomi 17 Ultra (`nezha`, SM8850).

Based on Android Common Kernel and Xiaomi's official `nezha-w-oss` sources.
Upstream revisions are listed in `UPSTREAMS.json`. The changes in `patches/`
are already applied. `configs/nezha_gki.config` contains the resolved kernel
configuration; Kleaf uses the configuration fragments in `crdroid/`.

## Build

Requires a Linux x86-64 host with Git, Repo, Python 3, Bash and `flock`.
From a new workspace:

```sh
repo init -u https://github.com/kevte89/android_kernel_xiaomi_nezha.git -b main -m manifests/default.xml
repo sync -c
cd kernel
./build.sh --oem-modules /path/to/OS4.0.5.0/original-modules
```

Supply the original Nezha OS4.0.5.0 provider modules separately:
`clk-qcom.ko`, `debug-regulator.ko`, `panel_event_notifier.ko`, `qcom-dcvs.ko`,
`qcom_dma_heaps.ko` and `ufshcd-crypto-qti.ko`. Their symbol/order metadata is
included. The proprietary binaries, other unpublished hardware modules,
firmware and device trees are not included.

Build outputs go to `out/nezha-kernel/dist/`. Use `--out DIR` to change this.
The script keeps incremental caches and schedules work according to available
RAM. The standalone build wrapper has not yet been tested. Boot-image and ROM
packaging remain in the device tree.

The local version suffix is `kevte89-nezha-4k`. SCM stamping uses this
repository's history, so its release string may differ from the ROM build.

## Credits

Linux contributors, the Android Open Source Project, Qualcomm and Xiaomi/MiCode.
Nezha integration and maintenance: **kevte89**.

Original copyright notices and licenses are preserved. See `COPYING`,
`LICENSES/`, `build/kernel/LICENSE` and the individual source files.

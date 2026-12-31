# Xiaomi 17 Ultra kernel

Linux 6.12.122, Android GKI, KMI6, ARM64 with 4 KiB pages for Xiaomi 17 Ultra
(`nezha`, SM8850). Firmware reference: HyperOS OS4.0.5.0.XPACNXM.
Maintained by kevte89 for crDroid 13.2 / Android 17.

| Source tag | ROM build | Source-built modules | Retained original modules |
| --- | --- | ---: | ---: |
| `crdroid-13.2-20261229` | 29 December 2026, XDA release | 589 | 76 |
| `crdroid-13.2-20261230` | 30 December 2026, tester build | 606 | 59 |

Each tag contains its own build selection. `releases/<tag>/` records the ROM and
kernel hashes, canonical source revisions, module identities and source gaps.
The two releases use the same GKI Image; their driver sets and packaging differ.

## Layout

- `common/`: Android Common Kernel and Nezha KMI6 changes.
- `vendor/xiaomi/sm8850/`: Xiaomi/Qualcomm platform and driver sources.
- `build/kernel/`: Kleaf with the required DDK generated-source path fix.
- `crdroid/`: kernel configuration fragments, module selections and DDK rules.
- `scripts/`, `tools/`, `build.sh`: firmware input preparation, build and staging.
- `manifests/`: immutable public toolchain and techpack dependencies.
- `history/`: original authored patches, with pinned public upstream bases.

## Build

Use an x86-64 Linux host with Git, Repo, Python 3, Bash, Make and standard Android
kernel build prerequisites. The manifest selects the required Clang, Rust,
Bazel and host tools.

```sh
mkdir nezha-kernel && cd nezha-kernel
repo init -u https://github.com/kevte89/android_kernel_xiaomi_nezha \
    -b refs/tags/crdroid-13.2-20261229 -m manifests/default.xml --depth=1
repo sync -c -j8
cd kernel
./build.sh --stock /path/to/OS4.0.5.0-modules
```

Select the other tag in `repo init` to build the tester source release. The stock
input directory must contain the original `vendor_ramdisk/lib/modules`,
`vendor_dlkm/lib/modules` and `system_dlkm/lib/modules` trees. Original provider
modules and UFS firmware payloads are still required; none are included here.
`configs/oem-link-inputs.json` lists the provider and firmware-extraction inputs.

Outputs and the original module load profiles are written to
`out/nezha-kernel/{dist,staged}`. `--out DIR` selects a
separate disk-backed output directory. `--check` resolves the Bazel graph without
compiling. Staging enforces the recorded KMI, module and loader checks. It does
not generate or flash an Android ROM.

Non-build development notes are excluded; driver code and configuration match
the recorded canonical revisions. The wrapper verifies these exported source
trees before using Kleaf's supported
`workspace_status.json` mechanism to preserve their canonical SCM identities.
It does not rewrite module versions, symbol CRCs or kernel interfaces. Modified
sources require a new recorded source release.

## Sources and licences

See [SOURCES.md](SOURCES.md), original file notices, `COPYING` and `LICENSES/`.
Linux, Android, Qualcomm, Xiaomi and the credited upstream driver authors retain
their copyrights. Additional driver origins are recorded in `source-origins.json` and
`crdroid/techpack-source-patches.json`.

Corresponding source has not been established for all retained GPL-marked
modules. These releases do **not** establish complete GPL source coverage for
those binaries. Source reconstruction and static checks do not replace a
reproduction build or hardware validation.

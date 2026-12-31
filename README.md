# Xiaomi 17 Ultra kernel

Linux 6.12.122, Android GKI/KMI6, ARM64 with 4 KiB pages for Xiaomi 17 Ultra
(`nezha`, SM8850). Used by crDroid 13.2 / Android 17 with HyperOS
OS4.0.5.0.XPACNXM firmware. Maintained by kevte89.

## Build

Use an x86-64 Linux host with Git, Repo, Python 3, Bash, Make and standard Android
kernel build prerequisites. The manifest pins the toolchains and dependencies.

```sh
mkdir nezha-kernel && cd nezha-kernel
repo init -u https://github.com/kevte89/android_kernel_xiaomi_nezha \
    -b refs/tags/crdroid-13.2-20261229 -m manifests/default.xml --depth=1
repo sync -c -j8
cd kernel
./build.sh --stock /path/to/OS4.0.5.0-modules
```

The stock input directory must contain the original `vendor_ramdisk/lib/modules`,
`vendor_dlkm/lib/modules` and `system_dlkm/lib/modules` trees. Required provider
and firmware-extraction inputs are listed in `configs/oem-link-inputs.json`.
Original modules and firmware payloads are not included in this repository.

Outputs are written to `out/nezha-kernel/{dist,staged}`. Use `--out DIR` for a
separate disk-backed output directory, or `--check` for Bazel analysis without
compilation. The build does not generate or flash an Android ROM.

## Sources and licences

Canonical source revisions are recorded in `configs/source-revisions.json`;
public dependencies are pinned in `manifests/default.xml`. Driver origins and
original authored patches are retained in `source-origins.json`, `history/` and
`crdroid/`.

Linux is licensed under GPL-2.0-only with the syscall exception in `COPYING`.
Individual files retain their copyright, author, SPDX, exception and dual-licence
notices. Kleaf and build helpers retain their Apache-2.0 or per-file licences.
See `LICENSES/` and the licence files in each dependency.

Exact corresponding source has not been established for all 76 retained
original GPL-marked modules in this release. Their names and declared licences
are recorded in [source-gaps.json](releases/crdroid-13.2-20261229/source-gaps.json)
and [modules.json](releases/crdroid-13.2-20261229/modules.json).
The original Nezha DTB/DTBO source mapping and redistribution terms for required
firmware data also remain unresolved. Complete GPL source coverage for the
distributed kernel and module set is not established.

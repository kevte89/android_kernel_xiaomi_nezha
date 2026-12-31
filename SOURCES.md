# Source provenance and coverage

The common kernel, Xiaomi platform modules and patched Kleaf source code are
included in this repository. Their original component
identities and source-tree hashes are recorded in `configs/source-revisions.json`
at each release tag. Original authored patches are preserved in `history/`; this repository's release
commits group their import without inventing upstream commits. Non-build
development notes are omitted as listed in the source revision mapping. The
exported tree hashes cover the unchanged compilation inputs. Original upstream
history remains available at the pinned public bases.

| Component | Public upstream | Base / revision |
| --- | --- | --- |
| GKI | https://android.googlesource.com/kernel/common | `e8f0748eedc3c7ed262c04ed4bb4d6610d5c2f56`, `android16-6.12.122_r00` |
| SM8850 platform | https://github.com/MiCode/Xiaomi_Kernel_OpenSource | `823bd8f905ead167227e5d79ed5c40070b6e3a68`, `nezha-w-oss` |
| Kleaf | https://android.googlesource.com/kernel/build | `49c23544dbfb75daa8adef329cb0d01b84d2a6ab` plus `patches/0001-kleaf-external-generated-sources.patch` |
| Qualcomm/Xiaomi techpacks | https://github.com/lolipuru/android_kernel_xiaomi_sm8850-modules | `da005d08671a43fd21593cdc44bdfba7f8a5063e` |
| Camera source dependency | https://github.com/MiCode/vendor_qcom_opensource_camera-kernel | `4422f9b31c69ca633cb4ea48ba22f0203487ea74` |

Toolchains and other public dependencies are pinned by commit in
`manifests/default.xml`. The actual techpack patches and module rules are included under `crdroid/`;
`source-origins.json` retains the source repository, revision and licence records. Camera replacement work after these release
pins is not included. Firmware data and original Nezha DTB/DTBO binaries are not
represented as newly authored source.

## Remaining corresponding-source gaps

The 29 December ROM contains 76 retained original module names: 55 declare
`GPL v2`, 19 `GPL` and two `Dual BSD/GPL`. The 30 December tester contains 59:
44 declare `GPL v2`, 13 `GPL` and two `Dual BSD/GPL`. Exact corresponding source
has not been established for all of these binaries. Available partial or later
replacement code is not evidence that it produced the released binary.

`releases/<tag>/source-gaps.json` lists every retained module requiring source
closure; `modules.json` records its actual image-derived identity and declared
licence. This list describes unestablished correspondence, not a claim that no
related code has ever been published. The original Nezha DTB/DTBO source mapping
and redistribution terms for required firmware data also remain to be resolved.

A firmware origin or private repository does not remove source obligations.
These source releases must not be described as complete GPL coverage for the
whole distributed kernel/module set while these gaps remain. Supplying the
available sources does not by itself resolve the missing-source obligations.

No original module binary, signing key, root package, GBL implementation,
application, server credential or unrelated private ROM patch is included.
Required kernel build code exported from the ROM tree is included regardless of
its former repository visibility.

## Licence notices

Linux is licensed under GPL-2.0-only with the syscall exception described in
`COPYING`. Individual files retain their SPDX identifiers, exceptions and dual
licences. Kleaf and build helpers retain their Apache-2.0 or per-file notices.
See `LICENSES/`, the upstream licence files and the Linux
[licensing rules](https://docs.kernel.org/process/license-rules.html).

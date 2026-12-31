# Xiaomi 17 Ultra (nezha)

Linux 6.12.122 KMI6.

## Build

```sh
repo init -u https://github.com/kevte89/android_kernel_xiaomi_nezha \
    -b refs/tags/crdroid-13.2-20261230 -m manifests/default.xml --depth=1
repo sync -c -j8
cd kernel
./build.sh --stock /path/to/OS4.0.5.0-modules
```

`--stock` requires the original `vendor_ramdisk`, `vendor_dlkm` and `system_dlkm`
module trees, each with its `lib/modules` directory.

## License and Attribution

Reuse, modification and redistribution of kernel code, drivers, patches and
build scripts must comply with their applicable licences. Preserve existing
copyright, author and SPDX notices, including those of the original upstream
authors, in accordance with those licences.

When reusing changes maintained by kevte89, please credit kevte89 and link to
[this repository](https://github.com/kevte89/android_kernel_xiaomi_nezha).
This request does not add conditions to the applicable licences.

See [COPYING](COPYING), [LICENSES](LICENSES/) and [source notices](releases/README.md).

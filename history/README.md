# Component patches

`common.patch` and `sm8850.patch` record source changes against the public bases
in `UPSTREAMS.json`. Patch headers retain original authors and commit identifiers.
Canonical revisions, exported tree hashes and excluded non-build metadata are
listed in `configs/source-revisions.json`. Applying these filtered patches does
not recreate the original full commit hashes.

Apply a series in a separate checkout of the corresponding public upstream base:

```sh
git checkout <upstream-base>
git am /path/to/kernel/history/common.patch
```

Use `sm8850.patch` for the platform component. Kleaf's patch is under `patches/`.
Original copyright and licence notices remain in the source files; additional
driver provenance is recorded in `source-origins.json`.

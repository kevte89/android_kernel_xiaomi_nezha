# Component changes

`common.patch` and `sm8850.patch` contain the original authored source changes
above their pinned public upstream bases. Standard Git format-patch headers
retain the actual author, date, subject and original commit identifier. Release
integration commits group the imported trees; no upstream history is fabricated.

Non-build development notes and internal qualification records are excluded.
Their omission does not change compiled source or configuration. The omitted
paths, canonical revisions, original tree hashes and exported tree hashes are
recorded in `configs/source-revisions.json`. Applying these filtered patches
reproduces the exported source, not the original commits' complete metadata trees
or their commit hashes.

Full upstream history remains available from the public repositories and bases
listed in `SOURCES.md`. To inspect or apply a series, use a separate checkout of
that component's public base:

```sh
git checkout <upstream-base>
git am /path/to/kernel/history/common.patch
```

Use `sm8850.patch` for the platform component. Kleaf is the pinned public upstream
plus `patches/0001-kleaf-external-generated-sources.patch`. File-level licence
and copyright notices remain unchanged; `source-origins.json` retains additional
driver provenance without the internal development reports.

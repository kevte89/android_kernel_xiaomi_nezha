# SPDX-License-Identifier: Apache-2.0
"""Expose the pinned MiCode source with a device-owned, partial DDK BUILD file."""

def _soc_repository_impl(ctx):
    source = ctx.workspace_root.get_child(ctx.attr.source)
    for entry in source.readdir():
        if entry.basename not in ["BUILD", "BUILD.bazel", "WORKSPACE", "WORKSPACE.bazel", "MODULE.bazel", ".git"]:
            ctx.symlink(entry, entry.basename)
    ctx.symlink(ctx.attr.build_file, "BUILD.bazel")
    ctx.file("WORKSPACE", "workspace(name = \"nezha_soc\")\n")

nezha_soc_repository = repository_rule(
    implementation = _soc_repository_impl,
    attrs = {
        "source": attr.string(mandatory = True),
        "build_file": attr.label(allow_single_file = True, mandatory = True),
    },
    local = True,
)

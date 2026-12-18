# SPDX-License-Identifier: Apache-2.0
"""Select ROM inputs without copying kernel signing keys or foreign images."""

def _selected_artifacts_impl(ctx):
    selected = {}
    for source in ctx.attr.srcs:
        for item in source[DefaultInfo].files.to_list():
            if item.basename in ctx.attr.basenames:
                if item.basename in selected and selected[item.basename] != item:
                    fail("Duplicate kernel artifact: " + item.basename)
                selected[item.basename] = item
    missing = [name for name in ctx.attr.basenames if name not in selected]
    if missing:
        fail("Missing kernel artifacts: " + str(missing))
    return [DefaultInfo(files = depset(selected.values()))]

selected_artifacts = rule(
    implementation = _selected_artifacts_impl,
    attrs = {
        "srcs": attr.label_list(),
        "basenames": attr.string_list(),
    },
)


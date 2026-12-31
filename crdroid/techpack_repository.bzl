# SPDX-License-Identifier: Apache-2.0
"""Expose pinned sources with device-owned candidate BUILD definitions."""

def _check_revision(ctx, directory, expected):
    result = ctx.execute(["git", "-C", str(directory), "rev-parse", "HEAD"], quiet = True)
    if result.return_code or result.stdout.strip() != expected:
        fail("Unexpected source revision at {} (expected {})".format(directory, expected))

def _mirror(ctx, directory, relative = "", patch_files = []):
    result = ctx.execute(["git", "-C", str(directory), "ls-tree", "-r", "--name-only", "HEAD"], quiet = True)
    if result.return_code:
        fail("Cannot enumerate pinned sources at {}".format(directory))
    for source_path in result.stdout.splitlines():
        name = source_path.split("/")[-1]
        path = relative + "/" + source_path if relative else source_path
        if name in [".git", "BUILD", "BUILD.bazel", "BUILD.nezha.bazel", "WORKSPACE", "WORKSPACE.bazel", "MODULE.bazel"]:
            continue
        if not relative and path.startswith("qcom/opensource/camera-kernel/"):
            continue
        if path in patch_files:
            # Patch real copies, never the tracked upstream source symlinks.
            ctx.file(path, ctx.read(directory.get_child(source_path)), executable = False)
        else:
            ctx.symlink(directory.get_child(source_path), path)

def _techpack_repository_impl(ctx):
    manifest = json.decode(ctx.read(ctx.attr.overlays))
    source = ctx.workspace_root.get_child(ctx.attr.source)
    camera = ctx.workspace_root.get_child(ctx.attr.camera_source)
    _check_revision(ctx, source, manifest["source_revision"])
    _check_revision(ctx, camera, manifest["camera_revision"])
    patch_files = manifest.get("patch_files", [])
    for path in patch_files:
        if path.startswith("/") or ".." in path.split("/"):
            fail("Invalid techpack patch path: " + path)
    _mirror(ctx, source, patch_files = patch_files)
    _mirror(ctx, camera, "qcom/opensource/camera-kernel", patch_files)
    for patch in manifest.get("patches", []):
        ctx.patch(ctx.path(Label(patch)), strip = 1)
    for target, label in manifest["files"].items():
        ctx.symlink(ctx.path(Label(label)), target)
    ctx.file("WORKSPACE", "workspace(name = \"nezha_techpacks\")\n")

nezha_techpacks_repository = repository_rule(
    implementation = _techpack_repository_impl,
    attrs = {
        "source": attr.string(mandatory = True),
        "camera_source": attr.string(mandatory = True),
        "overlays": attr.label(allow_single_file = True, mandatory = True),
    },
    local = True,
)

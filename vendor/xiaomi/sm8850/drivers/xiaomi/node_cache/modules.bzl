# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = "drivers/xiaomi/node_cache",
        out = "node_cache.ko",
        config = "CONFIG_MI_NODE_CACHE",
        srcs = ["drivers/xiaomi/node_cache/node_cache.c"],
        deps = ["legacy/mm/zsmalloc"],
    )

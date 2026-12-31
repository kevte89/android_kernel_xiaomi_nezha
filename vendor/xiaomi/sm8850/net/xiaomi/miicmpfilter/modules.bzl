# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = 'net/xiaomi/miicmpfilter/miicmpfilter',
        out = 'miicmpfilter.ko',
        config = 'CONFIG_NET_MIICMPFILTER',
        srcs = ['net/xiaomi/miicmpfilter/miicmpfilter.h', 'net/xiaomi/miicmpfilter/miicmpfilter_core.c', 'net/xiaomi/miicmpfilter/miicmpfilter_nl.c', 'net/xiaomi/miicmpfilter/miicmpfilter_nl.h'],
        includes = ['net/xiaomi/miicmpfilter'],
        deps = [],
    )

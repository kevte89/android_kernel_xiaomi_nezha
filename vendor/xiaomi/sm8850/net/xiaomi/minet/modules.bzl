# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = 'net/xiaomi/minet/minet',
        out = 'minet.ko',
        config = 'CONFIG_NET_MINET',
        srcs = ['net/xiaomi/minet/minet_core.c', 'net/xiaomi/minet/minet_debug.h', 'net/xiaomi/minet/minet_nl.c', 'net/xiaomi/minet/minet_nl.h'],
        includes = ['net/xiaomi/minet'],
        deps = [],
    )

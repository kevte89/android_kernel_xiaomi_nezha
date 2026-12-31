# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = 'net/xiaomi/ftun/ftun',
        out = 'ftun.ko',
        config = 'CONFIG_FTUN',
        srcs = ['net/xiaomi/ftun/ftun.h', 'net/xiaomi/ftun/ftun_internal.h', 'net/xiaomi/ftun/ftun_main.c', 'net/xiaomi/ftun/ftun_proc.c', 'net/xiaomi/ftun/ftun_strp.c', 'net/xiaomi/ftun/ftun_sw.c'],
        includes = ['net/xiaomi/ftun'],
        deps = [],
    )

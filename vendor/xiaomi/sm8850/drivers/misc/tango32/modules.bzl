# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = "drivers/misc/tango32",
        out = "tango32.ko",
        config = "CONFIG_TANGO32",
        srcs = ["drivers/misc/tango32/tango32.c"],
        hdrs = ["drivers/misc/tango32/tango32.h"],
        deps = [],
    )

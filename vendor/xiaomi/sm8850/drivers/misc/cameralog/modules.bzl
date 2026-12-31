# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = 'drivers/misc/cameralog',
        out = 'cameralog.ko',
        config = 'CONFIG_XIAOMI_CAMERALOG',
        srcs = ['drivers/misc/cameralog/cam_log.c'],
        hdrs = ['drivers/misc/cameralog/cam_log.h'],
        deps = [],
    )

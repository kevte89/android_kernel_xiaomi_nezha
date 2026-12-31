# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = 'drivers/misc/mi_cam',
        out = 'mi_cam.ko',
        config = 'CONFIG_MI_CAM_WALT',
        srcs = ['drivers/misc/mi_cam/mi_cam.c'],
        hdrs = ['drivers/misc/mi_cam/mi_cam.h', 'drivers/misc/mi_cam/mi_cam_trace.h'],
        includes = ['drivers/misc'],
        deps = ['kernel/sched/walt/sched-walt'],
    )

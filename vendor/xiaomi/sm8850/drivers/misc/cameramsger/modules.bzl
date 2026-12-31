# SPDX-License-Identifier: GPL-2.0-only
def register_modules(registry):
    registry.register(
        name = "drivers/misc/cameramsger",
        out = "cameramsger.ko",
        config = "CONFIG_MI_CAMERAMSGER",
        srcs = [
            "drivers/misc/cameramsger/cam_msger.c",
            "drivers/misc/cameramsger/cam_msger_common.c",
            "drivers/misc/cameramsger/cam_pid.c",
            "drivers/misc/cameramsger/cam_sched.c",
            "drivers/misc/cameramsger/cam_preempt.c",
            "drivers/misc/cameramsger/cam_mm.c",
            "drivers/misc/cameramsger/cam_fs.c",
        ],
        hdrs = [
            "drivers/misc/cameramsger/cam_msger.h",
            "drivers/misc/cameramsger/cam_msger_common.h",
            "drivers/misc/cameramsger/cam_pid.h",
            "drivers/misc/cameramsger/cam_sched.h",
            "drivers/misc/cameramsger/cam_preempt.h",
            "drivers/misc/cameramsger/cam_mm.h",
            "drivers/misc/cameramsger/cam_fs.h",
        ],
    )

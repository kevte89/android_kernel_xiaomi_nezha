load(":drivers/mihw/powersave/modules.bzl", register_powersave = "register_modules")
load(":drivers/mihw/millet/modules.bzl", register_millet = "register_modules")

def register_modules(registry):
    register_powersave(registry)
    register_millet(registry)

    registry.register(
        name = "drivers/mihw/game/perfmgr",
        out = "perfmgr.ko",
        config = "CONFIG_MI_PERFMGR",
        srcs = [

        ],
        deps = [

        ],
    )


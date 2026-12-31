ccflags-y += -I$(srctree)/drivers/misc/hwid

obj-$(CONFIG_XM_POWER_SUPPLY)	+= mca_strategy_fg_comp.o
mca_strategy_fg_comp-objs := mca_strategy_fg.o mca_soc_smooth.o mca_battery_shutdown.o
ifeq ($(CONFIG_MCA_NEZHA_FG_SOURCE),y)
mca_strategy_fg_comp-objs += ../../source-candidates/fg-nezha/mca_vacc1.o \
	../../source-candidates/fg-nezha/mca_vacc2.o
mca_strategy_fg_class-objs := ../../source-candidates/fg-nezha/mca_strategy_fg_class.o
endif
obj-$(CONFIG_XM_POWER_SUPPLY)	+= mca_strategy_fg_class.o
obj-$(CONFIG_XM_POWER_SUPPLY)	+= mca_soc_limit.o


#  mca_battery_auth.o

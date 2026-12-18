# SPDX-License-Identifier: Apache-2.0
# Preserve the original Nezha host SI-core behavior when using the corresponding
# Qualcomm SI provider API. Stock si_core_module.ko contains adci_start/shutdown;
# the originally published Nezha SI source called adci_start unconditionally.
# No FFA or doorbell protocol is enabled: Stock uses the existing SCM/SHMBridge.
NEZHA_COMPAT_CONFIG = {
    "CONFIG_QCOM_SI_CORE_ADCI": "y",
}

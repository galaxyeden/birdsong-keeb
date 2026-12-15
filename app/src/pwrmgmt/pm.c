/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong power management
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/pwrmgmt/pm.c>

#if IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)
#include <nrfx_clock_hfclk.h>
#endif // IS_ENABLED(CONFIG_SOC_NRF5340_CPUAPP)

#if IS_ENABLED(CONFIG_BT_STMWBA)
#include <ble/stm32wba_quirks.h>
#endif // IS_ENABLED(CONFIG_BT_STMWBA)



/*
 * Copyright (c) 2027 eden ariel
 * faygele controller board lse trim init
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <errno.h>
#include <zephyr/init.h>
#include <stm32_backup_domain.h>
#include <stm32_ll_rcc.h>

static int stm32wba65_lse_trim_init(void)
{
    const uint32_t trim_set = LL_RCC_LSETRIMMING_1_2_R;

    stm32_backup_domain_enable_access();
    LL_RCC_LSE_SetClockTrimming(trim_set);
    uint32_t trim_read = LL_RCC_LSE_GetClockTrimming();
    stm32_backup_domain_disable_access();

    return trim_read == trim_set ? 0 : -EIO;
}

SYS_INIT(stm32wba65_lse_trim_init, PRE_KERNEL_1, 0);

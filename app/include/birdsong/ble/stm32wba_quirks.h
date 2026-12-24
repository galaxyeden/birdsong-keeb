/*
 * birdsong project keyboard firmware
 * stm32wba-specific commands
 *
 * Copyright (c) 2026 the birdsong team
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#include <stddef.h>

#define BT_HCI_OP_STM32WBA_SET_TX_POWER  BT_OP(BT_OGF_VS, 0x000f)
#define STM32WBA_CMD_BUFFER_TIMEOUT_MSEC 400
#define BIRDS_WBA_LATENCY_BIT            BIT(0)

#define BIRDS_WBA_QUIRKS_FLAGS_INIT_VALS BIRDS_WBA_LATENCY_BIT

int wba_peripheral_latency_mode(bool en);
int wba_set_tx_power_config(void);
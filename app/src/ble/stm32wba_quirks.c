/*
 * birdsong project keyboard firmware
 * stm32wba-specific quirks handling
 *
 * Copyright (c) 2026 the birdsong team
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <zephyr/bluetooth/hci.h>
#include <zephyr/logging/log.h>

#include <birdsong/ble/ble.h>
#include <birdsong/ble/stm32wba_quirks.h>

#include <ll_intf_cmn.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

extern struct birdsong_ble_status* birds_ble;

atomic_t birds_wba_quirks_flags = ATOMIC_INIT(BIRDS_WBA_QUIRKS_FLAGS_INIT_VALS); 

// this is a quirk to disable latency without re-negotiating, since the peripheral following
// latency is optional – this allows a fast change in parameters without waiting for a host
// reply.
int wba_peripheral_latency_mode(bool en) {
  int ret;
  if (en == atomic_test_bit(&birds_wba_quirks_flags, BIRDS_WBA_LATENCY_BIT)) {
    return -EALREADY;
  };

  struct net_buf* buf = bt_hci_cmd_alloc(K_MSEC(STM32WBA_CMD_BUFFER_TIMEOUT_MSEC));

  if (!buf) {
    return -ENOBUFS;
  };

  net_buf_add_u8(buf, en ? 1 : 0);
  ret = bt_hci_cmd_send_sync(0xFC20, buf, NULL);
  if (ret < 0) {
    LOG_ERR("latency mode command send failed, err: %d", ret);
    return ret;
  };
  atomic_set_bit_to(&birds_wba_quirks_flags, BIRDS_WBA_LATENCY_BIT, en);
  birds_ble->latency_enabled = en;
  return ret;
};

int wba_set_tx_power_config() {
  int ret;

  ret = ll_intf_cmn_select_tx_power_table(
      CONFIG_BIRDSONG_BLE_STM32WBA_TX_POWER_TABLE);

  if (ret) {
    LOG_ERR("Failed to select Tx power table, err: %d", ret);
    return ret;
  };

  struct net_buf* buf = bt_hci_cmd_alloc(K_NO_WAIT);

  if (!buf) {
    LOG_ERR("Failed to create Tx power command buffer");
    return -ENOBUFS;
  };

  net_buf_add_u8(buf, 0);
  net_buf_add_u8(buf, CONFIG_BIRDSONG_BLE_STM32WBA_TX_POWER_LEVEL);

  ret = bt_hci_cmd_send_sync(BT_HCI_OP_STM32WBA_SET_TX_POWER, buf, NULL);

  if (ret) {
    LOG_ERR("Failed to select Tx power level, err: %d", ret);
  };

  return ret;
};
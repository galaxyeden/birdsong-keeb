/*
 * birdsong project stm32wba quirks
 *
 * changes latency on the fly to work around stm32wba not transmitting
 * until next unskipped radio slot
 *
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/ble/stm32wba_quirks.h>

#include <zephyr/bluetooth/hci.h>
#include <zephyr/net_buf.h>

#define ACI_HAL_SET_PERIPHERAL_LATENCY BT_OP(BT_OGF_VS, 0x020) /* 0xFC20 */

int stm32wba_low_latency_mode(bool en)
{
    struct net_buf *buf;
    struct net_buf *rsp = NULL;
    uint8_t status;
    int err;

    buf = bt_hci_cmd_alloc(K_FOREVER);
    if (buf == NULL) {
        return -ENOBUFS;
    }

    net_buf_add_u8(buf, en ? 1U : 0U);

    err = bt_hci_cmd_send_sync(ACI_HAL_SET_PERIPHERAL_LATENCY, buf, &rsp);
    if (err != 0) {
        return err;
    }

    status = rsp->data[0];
    net_buf_unref(rsp);

    return (status == 0U) ? 0 : -EIO;
}

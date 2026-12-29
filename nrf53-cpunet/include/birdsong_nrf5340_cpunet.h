/*
 * birdsong
 * nRF5340 CPUNET core firmware
 * required for ble support in birdsong on the nRF5340
 *
 * Copyright (c) 2026 the birdsong team
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#define NRF_DEFAULT_IRQ_PRIORITY 5
#define HCI_IPC_CMD              0x01
#define HCI_IPC_ACL              0x02
#define HCI_IPC_SCO              0x03
#define HCI_IPC_EVT              0x04
#define HCI_IPC_ISO              0x05

#define HCI_FATAL_ERR_MSG        true
#define HCI_REGULAR_MSG          false

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/util.h>

#include <zephyr/ipc/ipc_service.h>

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/buf.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/hci_raw.h>
#include <zephyr/bluetooth/hci_vs.h>
#include <zephyr/bluetooth/l2cap.h>
#include <zephyr/net_buf.h>

#include <zephyr/logging/log.h>
#include <zephyr/logging/log_ctrl.h>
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

#pragma once

int set_stm32wba_low_latency_mode(bool en)

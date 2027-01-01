# Copyright (c) 2027 eden ariel
# SPDX-License-Identifier: EUPL-1.2

zephyr_library()
zephyr_library_sources_ifdef(CONFIG_BOARD_FAYGELE board.c)
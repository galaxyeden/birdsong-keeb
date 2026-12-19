/*
 * Copyright (c) 2026 eden ariel and ember ana
 * birdsong shell main menu
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

// clang-format Language: C

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/kernel.h>

#if IS_ENABLED(CONFIG_BIRDSONG_SHELL_COLOR)

#define TERM_COLOR(code)    "\e[38;5;" #code "m"
#define TERM_BG_COLOR(code) "\e[48;5;" #code "m"
#define TERM_ITALICS        "\e[3m"
#define TERM_BOLD           "\e[1m"

#define TERM_CLR_STYLE      "\e[0m"
#define TERM_CLR_BOLD       "\e[22m"
#define TERM_CLR_ITALIC     "\e[23m"

#else

#define TERM_COLOR(code)    ""
#define TERM_BG_COLOR(code) ""
#define TERM_ITALICS        ""
#define TERM_BOLD           ""

#define TERM_CLR_STYLE      ""
#define TERM_CLR_BOLD       ""
#define TERM_CLR_ITALIC     ""

#endif  // IS_ENABLED(CONFIG_BIRDSONG_SHELL_COLOR)

# birdsong rhythm (beat clock) CMakeLists
# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_RHYTHM app PRIVATE rhythm.c)

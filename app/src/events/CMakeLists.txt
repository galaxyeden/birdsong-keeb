# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

target_sources(app PRIVATE event_manager.c)
target_sources(app PRIVATE sensor_event.c)

target_sources_ifdef(CONFIG_BIRDSONG_WPM app PRIVATE wpm_state_changed.c)

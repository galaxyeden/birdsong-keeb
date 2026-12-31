# Copyright (c) 2027 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_DISPLAY app PRIVATE main.c)
target_sources_ifdef(CONFIG_BIRDSONG_DISPLAY_STATUS_SCREEN_BUILT_IN app PRIVATE status_screen.c)
target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_BIRDBAT app PRIVATE icons/heart_icons.c)

add_subdirectory_ifdef(CONFIG_BIRDSONG_DISPLAY widgets/)

# Copyright (c) 2027 the birdsong team
# SPDX-License-Identifier: EUPL-1.2

target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_BATTERY_STATUS app PRIVATE battery_status.c)
target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_BIRDBAT app PRIVATE birdbat_widget.c)
target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_OUTPUT_STATUS app PRIVATE output_status.c)
target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_PERIPHERAL_STATUS app PRIVATE peripheral_status.c)
target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_LAYER_STATUS app PRIVATE layer_status.c)
target_sources_ifdef(CONFIG_BIRDSONG_WIDGET_WPM_STATUS app PRIVATE wpm_status.c)

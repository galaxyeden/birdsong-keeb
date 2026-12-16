# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_BIRDSONG_PRIMARY)
    target_sources(app PRIVATE behavior.c)
    target_sources(app PRIVATE behavior_queue.c)
    target_sources(app PRIVATE combo.c)
    target_sources(app PRIVATE conditional_layer.c)
    target_sources(app PRIVATE keymap.c)
endif() # CONFIG_BIRDSONG_PRIMARY

target_sources(app PRIVATE matrix_transform.c)
target_sources(app PRIVATE physical_layouts.c)
target_sources(app PRIVATE sensors.c)
target_sources_ifdef(CONFIG_BIRDSONG_GPIO_KEY_WAKEUP_TRIGGER app PRIVATE gpio_key_wakeup_trigger.c)
target_sources_ifdef(CONFIG_BIRDSONG_INPUT_SIDEBAND_BEHAVIORS app PRIVATE input_sideband_behaviors.c)

# Copyright (c) 2027 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_BIRDSONG_FIREFLIES)
    target_sources(app PRIVATE fireflies.c)
    target_sources(app PRIVATE paint.c)
    target_sources_ifdef(CONFIG_LED app PRIVATE zephyr_led_api.c)
    target_sources_ifdef(CONFIG_LED_STRIP app PRIVATE argb.c)
endif() # CONFIG_BIRDSONG_FIREFLIES


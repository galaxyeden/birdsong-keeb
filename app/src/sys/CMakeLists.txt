# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_BIRDSONG_PRIMARY)
    target_sources(app PRIVATE endpoints.c)
    target_sources(app PRIVATE hid.c)
    target_sources(app PRIVATE hid_listener.c)
    target_sources_ifdef(CONFIG_BIRDSONG_HID_INDICATORS app PRIVATE hid_indicators.c)
endif() # CONFIG_BIRDSONG_PRIMARY

target_sources(app PRIVATE stdlib.c)

target_sources_ifdef(CONFIG_BIRDSONG_LOW_PRI_WORK_Q app PRIVATE workqueue.c)
target_sources_ifdef(CONFIG_BIRDSONG_WPM app PRIVATE src/wpm.c)

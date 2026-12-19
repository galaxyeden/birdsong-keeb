# Copyright (c) 2026 the birdsong project
# SPDX-License-Identifier: EUPL-1.2

if(CONFIG_BIRDSONG_PRIMARY)
    target_sources(app PRIVATE endpoint_changed.c)
    target_sources(app PRIVATE keycode_state_changed.c)
    target_sources(app PRIVATE layer_state_changed.c)
    target_sources(app PRIVATE modifiers_state_changed.c)
endif() # CONFIG_BIRDSONG_PRIMARY

target_sources(app PRIVATE activity_state_changed.c)
target_sources(app PRIVATE event_manager.c)
target_sources(app PRIVATE position_state_changed.c)
target_sources(app PRIVATE sensor_event.c)

target_sources_ifdef(CONFIG_BIRDSONG_BATTERY app PRIVATE battery_state_changed.c)
target_sources_ifdef(CONFIG_BIRDSONG_BLE app PRIVATE ble_active_profile_changed.c)
target_sources_ifdef(CONFIG_BIRDSONG_HID_INDICATORS app PRIVATE hid_indicators_changed.c)
target_sources_ifdef(CONFIG_BIRDSONG_SPLIT app PRIVATE split_peripheral_status_changed.c)
target_sources_ifdef(CONFIG_USB_DEVICE_STACK_NEXT app PRIVATE usb_conn_state_changed.c)

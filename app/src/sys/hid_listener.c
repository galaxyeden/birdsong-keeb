/*
 * birdsong project keyboard firmware
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <drivers/behavior.h>
#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#include <birdsong/events/event_manager.h>
#include <birdsong/events/keycode_state_changed.h>
#include <birdsong/events/modifiers_state_changed.h>
#include <birdsong/sys/hid.h>
#include <dt-bindings/birdsong/hid_usage_pages.h>
#include <birdsong/sys/endpoints.h>

static int hid_listener_keycode_pressed(const struct birdsong_keycode_state_changed *ev) {
    int err, explicit_mods_changed, implicit_mods_changed;

    if (!is_mod(ev->usage_page, ev->keycode) &&
        birdsong_hid_is_pressed(BIRDSONG_HID_USAGE(ev->usage_page, ev->keycode))) {
        LOG_DBG("unregistering usage_page 0x%02X keycode 0x%02X since it was already pressed",
                ev->usage_page, ev->keycode);
        err = birdsong_hid_release(BIRDSONG_HID_USAGE(ev->usage_page, ev->keycode));
        if (err < 0) {
            LOG_DBG("Unable to pre-release keycode (%d)", err);
            return err;
        }
        err = birdsong_endpoint_send_report(ev->usage_page);
        if (err < 0) {
            LOG_ERR("Failed to send key report for pre-releasing keycode (%d)", err);
        }
    }

    LOG_DBG("usage_page 0x%02X keycode 0x%02X implicit_mods 0x%02X explicit_mods 0x%02X",
            ev->usage_page, ev->keycode, ev->implicit_modifiers, ev->explicit_modifiers);
    err = birdsong_hid_press(BIRDSONG_HID_USAGE(ev->usage_page, ev->keycode));
    if (err < 0) {
        LOG_DBG("Unable to press keycode");
        return err;
    }
    explicit_mods_changed = birdsong_hid_register_mods(ev->explicit_modifiers);
    implicit_mods_changed = birdsong_hid_implicit_modifiers_press(ev->implicit_modifiers);
    if (ev->usage_page != HID_USAGE_KEY &&
        (explicit_mods_changed > 0 || implicit_mods_changed > 0)) {
        err = birdsong_endpoint_send_report(HID_USAGE_KEY);
        if (err < 0) {
            LOG_ERR("Failed to send key report for changed mofifiers for consumer page event (%d)",
                    err);
        }
    }

    return birdsong_endpoint_send_report(ev->usage_page);
}

static int hid_listener_keycode_released(const struct birdsong_keycode_state_changed *ev) {
    int err, explicit_mods_changed, implicit_mods_changed;

    LOG_DBG("usage_page 0x%02X keycode 0x%02X implicit_mods 0x%02X explicit_mods 0x%02X",
            ev->usage_page, ev->keycode, ev->implicit_modifiers, ev->explicit_modifiers);
    err = birdsong_hid_release(BIRDSONG_HID_USAGE(ev->usage_page, ev->keycode));
    if (err < 0) {
        LOG_DBG("Unable to release keycode");
        return err;
    }

#if IS_ENABLED(CONFIG_BIRDSONG_HID_SEPARATE_MOD_RELEASE_REPORT)

    // send report of normal key release early to fix the issue
    // of some programs recognizing the implicit_mod release before the actual key release
    err = birdsong_endpoint_send_report(ev->usage_page);
    if (err < 0) {
        LOG_ERR("Failed to send key report for the released keycode (%d)", err);
    }

#endif // IS_ENABLED(CONFIG_BIRDSONG_HID_SEPARATE_MOD_RELEASE_REPORT)

    explicit_mods_changed = birdsong_hid_unregister_mods(ev->explicit_modifiers);
    // There is a minor issue with this code.
    // If LC(A) is pressed, then LS(B), then LC(A) is released, the shift for B will be released
    // prematurely. This causes if LS(B) to repeat like Bbbbbbbb when pressed for a long time.
    // Solving this would require keeping track of which key's implicit modifiers are currently
    // active and only releasing modifiers at that time.
    implicit_mods_changed = birdsong_hid_implicit_modifiers_release();

    if (ev->usage_page != HID_USAGE_KEY &&
        (explicit_mods_changed > 0 || implicit_mods_changed > 0)) {
        err = birdsong_endpoint_send_report(HID_USAGE_KEY);
        if (err < 0) {
            LOG_ERR("Failed to send key report for changed mofifiers for consumer page event (%d)",
                    err);
        }
    }
    return birdsong_endpoint_send_report(ev->usage_page);
}

int hid_listener(const birdsong_event_t *eh) {
    const struct birdsong_keycode_state_changed *ev = as_birdsong_keycode_state_changed(eh);
    if (ev) {
        if (ev->state) {
            hid_listener_keycode_pressed(ev);
        } else {
            hid_listener_keycode_released(ev);
        }
    }
    return 0;
}

BIRDSONG_LISTENER(hid_listener, hid_listener);
BIRDSONG_SUBSCRIPTION(hid_listener, birdsong_keycode_state_changed);

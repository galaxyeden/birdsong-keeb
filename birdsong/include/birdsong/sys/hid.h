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

// clang-format Language: C

#pragma once

#include <zephyr/sys/util.h>

#include <zephyr/usb/class/hid.h>

#include <birdsong/input/keys.h>
#include <birdsong/usb/usb_hid.h>

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
#include <birdsong/input/mousey.h>
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

#include <dt-bindings/birdsong/hid_usage.h>
#include <dt-bindings/birdsong/hid_usage_pages.h>

#define HID_KEYBOARD_REPORT_MAX_KEYS 6
#define HID_CONSUMER_REPORT_MAX_KEYS CONFIG_BIRDSONG_HID_CONSUMER_REPORT_SIZE

#if IS_ENABLED(CONFIG_BIRDSONG_HID_KEEB_NKRO_EXTENDED_REPORT)
#define BIRDSONG_HID_KEEB_NKRO_MAX_USAGE HID_USAGE_KEY_KEYBOARD_LANG8
#else
#define BIRDSONG_HID_KEEB_NKRO_MAX_USAGE HID_USAGE_KEY_KEYPAD_EQUAL
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_USAGES_BASIC)
#define BIRDSONG_HID_CONSUMER_MAX_USAGE 0xFF
#elif IS_ENABLED(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_USAGES_FULL)
#define BIRDSONG_HID_CONSUMER_MAX_USAGE 0xFFF
#else
#error "Unknown consumer report usages configuration"
#endif

#if IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_NKRO)
#define BIRDSONG_HID_KEEB_MAX_USAGE BIRDSONG_HID_KEEB_NKRO_MAX_USAGE
#elif IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_HKRO)
#define BIRDSONG_HID_KEEB_MAX_USAGE 0xFF
#else
#error "Unknown keyboard report usages configuration"
#endif

#define BIRDSONG_HID_MOUSE_NUM_BUTTONS 0x05

// See https://www.usb.org/sites/default/files/hid1_11.pdf section 6.2.2.4 Main Items

#define BIRDSONG_HID_MAIN_VAL_DATA (0x00 << 0)
#define BIRDSONG_HID_MAIN_VAL_CONST (0x01 << 0)

#define BIRDSONG_HID_MAIN_VAL_ARRAY (0x00 << 1)
#define BIRDSONG_HID_MAIN_VAL_VAR (0x01 << 1)

#define BIRDSONG_HID_MAIN_VAL_ABS (0x00 << 2)
#define BIRDSONG_HID_MAIN_VAL_REL (0x01 << 2)

#define BIRDSONG_HID_MAIN_VAL_NO_WRAP (0x00 << 3)
#define BIRDSONG_HID_MAIN_VAL_WRAP (0x01 << 3)

#define BIRDSONG_HID_MAIN_VAL_LIN (0x00 << 4)
#define BIRDSONG_HID_MAIN_VAL_NON_LIN (0x01 << 4)

#define BIRDSONG_HID_MAIN_VAL_PREFERRED (0x00 << 5)
#define BIRDSONG_HID_MAIN_VAL_NO_PREFERRED (0x01 << 5)

#define BIRDSONG_HID_MAIN_VAL_NO_NULL (0x00 << 6)
#define BIRDSONG_HID_MAIN_VAL_NULL (0x01 << 6)

#define BIRDSONG_HID_MAIN_VAL_NON_VOL (0x00 << 7)
#define BIRDSONG_HID_MAIN_VAL_VOL (0x01 << 7)

#define BIRDSONG_HID_MAIN_VAL_BIT_FIELD (0x00 << 8)
#define BIRDSONG_HID_MAIN_VAL_BUFFERED_BYTES (0x01 << 8)

#define BIRDSONG_HID_REPORT_ID_KEYBOARD 0x01
#define BIRDSONG_HID_REPORT_ID_LEDS 0x01
#define BIRDSONG_HID_REPORT_ID_CONSUMER 0x02
#define BIRDSONG_HID_REPORT_ID_MOUSE 0x03

#ifndef HID_ITEM_TAG_PUSH
#define HID_ITEM_TAG_PUSH 0xA
#endif

#ifndef HID_ITEM_TAG_POP
#define HID_ITEM_TAG_POP 0xB
#endif

#define HID_PUSH HID_ITEM(HID_ITEM_TAG_PUSH, HID_ITEM_TYPE_GLOBAL, 0)

#define HID_POP HID_ITEM(HID_ITEM_TAG_POP, HID_ITEM_TYPE_GLOBAL, 0)

#ifndef HID_PHYSICAL_MIN8
#define HID_PHYSICAL_MIN8(a) HID_ITEM(HID_ITEM_TAG_PHYSICAL_MIN, HID_ITEM_TYPE_GLOBAL, 1), a
#endif

#ifndef HID_PHYSICAL_MAX8
#define HID_PHYSICAL_MAX8(a) HID_ITEM(HID_ITEM_TAG_PHYSICAL_MAX, HID_ITEM_TYPE_GLOBAL, 1), a
#endif

static const uint8_t birdsong_hid_report_desc[] = {
    HID_USAGE_PAGE(HID_USAGE_GEN_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_KEYBOARD),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),
    HID_REPORT_ID(BIRDSONG_HID_REPORT_ID_KEYBOARD),
    HID_USAGE_PAGE(HID_USAGE_KEY),
    HID_USAGE_MIN8(HID_USAGE_KEY_KEYBOARD_LEFTCONTROL),
    HID_USAGE_MAX8(HID_USAGE_KEY_KEYBOARD_RIGHT_GUI),
    HID_LOGICAL_MIN8(0x00),
    HID_LOGICAL_MAX8(0x01),

    HID_REPORT_SIZE(0x01),
    HID_REPORT_COUNT(0x08),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),

    HID_USAGE_PAGE(HID_USAGE_KEY),
    HID_REPORT_SIZE(0x08),
    HID_REPORT_COUNT(0x01),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_CONST | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),

#if IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)

    HID_USAGE_PAGE(HID_USAGE_LED),
    HID_USAGE_MIN8(HID_USAGE_LED_NUM_LOCK),
    HID_USAGE_MAX8(HID_USAGE_LED_KANA),
    HID_REPORT_SIZE(0x01),
    HID_REPORT_COUNT(0x05),
    HID_OUTPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),

    HID_USAGE_PAGE(HID_USAGE_LED),
    HID_REPORT_SIZE(0x03),
    HID_REPORT_COUNT(0x01),
    HID_OUTPUT(BIRDSONG_HID_MAIN_VAL_CONST | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),

#endif // IS_ENABLED(CONFIG_BIRDSONG_HID_INDICATORS)

    HID_USAGE_PAGE(HID_USAGE_KEY),

#if IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_NKRO)
    HID_LOGICAL_MIN8(0x00),
    HID_LOGICAL_MAX8(0x01),
    HID_USAGE_MIN8(0x00),
    HID_USAGE_MAX8(BIRDSONG_HID_KEEB_NKRO_MAX_USAGE),
    HID_REPORT_SIZE(0x01),
    HID_REPORT_COUNT(BIRDSONG_HID_KEEB_NKRO_MAX_USAGE + 1),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),
#elif IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_HKRO)
    HID_LOGICAL_MIN8(0x00),
    HID_LOGICAL_MAX16(0xFF, 0x00),
    HID_USAGE_MIN8(0x00),
    HID_USAGE_MAX8(0xFF),
    HID_REPORT_SIZE(0x08),
    HID_REPORT_COUNT(HID_KEYBOARD_REPORT_MAX_KEYS),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_ARRAY | BIRDSONG_HID_MAIN_VAL_ABS),
#else
#error "A proper HID report type must be selected"
#endif

    HID_END_COLLECTION,
    HID_USAGE_PAGE(HID_USAGE_CONSUMER),
    HID_USAGE(HID_USAGE_CONSUMER_CONSUMER_CONTROL),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),
    HID_REPORT_ID(BIRDSONG_HID_REPORT_ID_CONSUMER),
    HID_USAGE_PAGE(HID_USAGE_CONSUMER),
    HID_LOGICAL_MIN8(0x00),

#if IS_ENABLED(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_USAGES_BASIC)
    HID_LOGICAL_MAX16(0xFF, 0x00),
    HID_USAGE_MIN8(0x00),
    HID_USAGE_MAX8(0xFF),
    HID_REPORT_SIZE(0x08),
#elif IS_ENABLED(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_USAGES_FULL)
    HID_LOGICAL_MAX16(0xFF, 0x0F),
    HID_USAGE_MIN8(0x00),
    HID_USAGE_MAX16(0xFF, 0x0F),
    HID_REPORT_SIZE(0x10),
#else
#error "A proper consumer HID report usage range must be selected"
#endif
    HID_REPORT_COUNT(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_SIZE),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_ARRAY | BIRDSONG_HID_MAIN_VAL_ABS),
    HID_END_COLLECTION,

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
    HID_USAGE_PAGE(HID_USAGE_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_MOUSE),
    HID_COLLECTION(HID_COLLECTION_APPLICATION),
    HID_REPORT_ID(BIRDSONG_HID_REPORT_ID_MOUSE),
    HID_USAGE(HID_USAGE_DESKTOP_POINTER),
    HID_COLLECTION(HID_COLLECTION_PHYSICAL),
    HID_USAGE_PAGE(HID_USAGE_BUTTON),
    HID_USAGE_MIN8(0x1),
    HID_USAGE_MAX8(BIRDSONG_HID_MOUSE_NUM_BUTTONS),
    HID_LOGICAL_MIN8(0x00),
    HID_LOGICAL_MAX8(0x01),
    HID_REPORT_SIZE(0x01),
    HID_REPORT_COUNT(0x5),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),
    // Constant padding for the last 3 bits.
    HID_REPORT_SIZE(0x03),
    HID_REPORT_COUNT(0x01),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_CONST | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),
    // Some OSes ignore pointer devices without X/Y data.
    HID_USAGE_PAGE(HID_USAGE_GEN_DESKTOP),
    HID_USAGE(HID_USAGE_DESKTOP_X),
    HID_USAGE(HID_USAGE_DESKTOP_Y),
    HID_LOGICAL_MIN16(0x00, 0x80),
    HID_LOGICAL_MAX16(0xFF, 0x7F),
    HID_REPORT_SIZE(0x10),
    HID_REPORT_COUNT(0x02),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_REL),
    HID_COLLECTION(HID_COLLECTION_LOGICAL),
#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
    HID_USAGE(HID_USAGE_DESKTOP_RESOLUTION_MULTIPLIER),
    HID_LOGICAL_MIN8(0x00),
    HID_LOGICAL_MAX8(0x0F),
    HID_PHYSICAL_MIN8(0x01),
    HID_PHYSICAL_MAX8(0x10),
    HID_REPORT_SIZE(0x04),
    HID_REPORT_COUNT(0x01),
    HID_PUSH,
    HID_FEATURE(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
    HID_USAGE(HID_USAGE_DESKTOP_WHEEL),
    HID_LOGICAL_MIN16(0x00, 0x80),
    HID_LOGICAL_MAX16(0xFF, 0x7F),
    HID_PHYSICAL_MIN8(0x00),
    HID_PHYSICAL_MAX8(0x00),
    HID_REPORT_SIZE(0x10),
    HID_REPORT_COUNT(0x01),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_REL),
    HID_END_COLLECTION,
    HID_COLLECTION(HID_COLLECTION_LOGICAL),
#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
    HID_USAGE(HID_USAGE_DESKTOP_RESOLUTION_MULTIPLIER),
    HID_POP,
    HID_FEATURE(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_ABS),
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)
    HID_USAGE_PAGE(HID_USAGE_CONSUMER),
    HID_USAGE16(HID_USAGE_CONSUMER_AC_PAN),
    HID_LOGICAL_MIN16(0x00, 0x80),
    HID_LOGICAL_MAX16(0xFF, 0x7F),
    HID_PHYSICAL_MIN8(0x00),
    HID_PHYSICAL_MAX8(0x00),
    HID_REPORT_SIZE(0x10),
    HID_REPORT_COUNT(0x01),
    HID_INPUT(BIRDSONG_HID_MAIN_VAL_DATA | BIRDSONG_HID_MAIN_VAL_VAR | BIRDSONG_HID_MAIN_VAL_REL),
    HID_END_COLLECTION,
    HID_END_COLLECTION,
    HID_END_COLLECTION,
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
};

#if HID_MODE_KEYBOARD

#define HID_ERROR_ROLLOVER 0x1

#if IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_HKRO)
typedef struct birdsong_hid_keyboard_report_body birdsong_hid_boot_report_t;
#else
struct birdsong_hid_boot_report {
    birds_mod_flags_t modifiers;
    uint8_t _reserved;
    uint8_t keys[HID_KEYBOARD_REPORT_MAX_KEYS];
} __packed;

typedef struct birdsong_hid_boot_report birdsong_hid_boot_report_t;
#endif // IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_HKRO)

#endif // HID_MODE_KEYBOARD

struct birdsong_hid_keyboard_report_body {
    birds_mod_flags_t modifiers;
    uint8_t _reserved;
#if IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_NKRO)
    uint8_t keys[DIV_ROUND_UP(BIRDSONG_HID_KEEB_NKRO_MAX_USAGE + 1, 8)];
#elif IS_ENABLED(CONFIG_BIRDSONG_HID_REPORT_TYPE_HKRO)
    uint8_t keys[HID_KEYBOARD_REPORT_MAX_KEYS];
#endif
} __packed;

struct birdsong_hid_keyboard_report {
    uint8_t report_id;
    struct birdsong_hid_keyboard_report_body body;
} __packed;

struct birdsong_hid_led_report_body {
    uint8_t leds;
} __packed;

struct birdsong_hid_led_report {
    uint8_t report_id;
    struct birdsong_hid_led_report_body body;
} __packed;

struct birdsong_hid_consumer_report_body {
#if IS_ENABLED(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_USAGES_BASIC)
    uint8_t keys[HID_CONSUMER_REPORT_MAX_KEYS];
#elif IS_ENABLED(CONFIG_BIRDSONG_HID_CONSUMER_REPORT_USAGES_FULL)
    uint16_t keys[HID_CONSUMER_REPORT_MAX_KEYS];
#endif
} __packed;

struct birdsong_hid_consumer_report {
    uint8_t report_id;
    struct birdsong_hid_consumer_report_body body;
} __packed;

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
struct birdsong_hid_mouse_report_body {
    birdsong_mouse_button_flags_t buttons;
    int16_t d_x;
    int16_t d_y;
    int16_t d_scroll_y;
    int16_t d_scroll_x;
} __packed;

struct birdsong_hid_mouse_report {
    uint8_t report_id;
    struct birdsong_hid_mouse_report_body body;
} __packed;

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)

struct birdsong_hid_mouse_resolution_feature_report_body {
    uint8_t wheel_res : 4;
    uint8_t hwheel_res : 4;
} __packed;

struct birdsong_hid_mouse_resolution_feature_report {
    uint8_t report_id;
    struct birdsong_hid_mouse_resolution_feature_report_body body;
} __packed;

#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY_SMOOTH_SCROLLING)

#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

birds_mod_flags_t birdsong_hid_get_explicit_mods(void);
int birdsong_hid_register_mod(birds_mod_t modifier);
int birdsong_hid_unregister_mod(birds_mod_t modifier);
bool birdsong_hid_mod_is_pressed(birds_mod_t modifier);

int birdsong_hid_register_mods(birds_mod_flags_t explicit_modifiers);
int birdsong_hid_unregister_mods(birds_mod_flags_t explicit_modifiers);
int birdsong_hid_implicit_modifiers_press(birds_mod_flags_t implicit_modifiers);
int birdsong_hid_implicit_modifiers_release(void);
int birdsong_hid_masked_modifiers_set(birds_mod_flags_t masked_modifiers);
int birdsong_hid_masked_modifiers_clear(void);

int birdsong_hid_keyboard_press(birds_key_t key);
int birdsong_hid_keyboard_release(birds_key_t key);
void birdsong_hid_keyboard_clear(void);
bool birdsong_hid_keyboard_is_pressed(birds_key_t key);

int birdsong_hid_consumer_press(birds_key_t key);
int birdsong_hid_consumer_release(birds_key_t key);
void birdsong_hid_consumer_clear(void);
bool birdsong_hid_consumer_is_pressed(birds_key_t key);

int birdsong_hid_press(uint32_t usage);
int birdsong_hid_release(uint32_t usage);
bool birdsong_hid_is_pressed(uint32_t usage);

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
int birdsong_hid_mouse_button_press(birdsong_mouse_button_t button);
int birdsong_hid_mouse_button_release(birdsong_mouse_button_t button);
int birdsong_hid_mouse_buttons_press(birdsong_mouse_button_flags_t buttons);
int birdsong_hid_mouse_buttons_release(birdsong_mouse_button_flags_t buttons);
void birdsong_hid_mouse_movement_set(int16_t x, int16_t y);
void birdsong_hid_mouse_scroll_set(int16_t x, int16_t y);
void birdsong_hid_mouse_movement_update(int16_t x, int16_t y);
void birdsong_hid_mouse_scroll_update(int16_t x, int16_t y);
void birdsong_hid_mouse_clear(void);

#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

struct birdsong_hid_keyboard_report *birdsong_hid_get_keyboard_report(void);
struct birdsong_hid_consumer_report *birdsong_hid_get_consumer_report(void);

#if HID_MODE_KEYBOARD
birdsong_hid_boot_report_t *birdsong_hid_get_boot_report();
#endif // HID_MODE_KEYBOARD

// check that reports will fit inside the report size defined by the devicetree
BUILD_ASSERT(sizeof(struct birdsong_hid_keyboard_report) <= HID_IN_REPORT_SIZE,
             "HID in-report-size less than keyboard report size");
BUILD_ASSERT(sizeof(struct birdsong_hid_consumer_report) <= HID_IN_REPORT_SIZE,
             "HID in-report-size less than consumer report size");

#if IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)
struct birdsong_hid_mouse_report *birdsong_hid_get_mouse_report();
BUILD_ASSERT(sizeof(struct birdsong_hid_mouse_report) <= HID_IN_REPORT_SIZE,
             "HID in-report-size less than mouse report size");
#endif // IS_ENABLED(CONFIG_BIRDSONG_MOUSEY)

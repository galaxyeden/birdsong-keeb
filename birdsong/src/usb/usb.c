/*
 * birdsong project keyboard USB support
 * Copyright (c) 2026 eden ariel and the birdsong team
 *
 * Based on ZMK, which was released under the MIT license
 * and can be found at https://github.com/zmkfirmware/zmk
 * and is Copyright (c) The ZMK Contributors
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/usb/class/hid.h>
#include <zephyr/usb/usbd.h>

#include <birdsong/events/event_manager.h>
#include <birdsong/events/usb_conn_state_changed.h>
#include <birdsong/input/keymap.h>
#include <birdsong/usb/usb.h>
#include <birdsong/usb/usb_hid.h>

#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
#include <birdsong/pwrmgmt/pm.h>
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

BUILD_ASSERT(DT_HAS_CHOSEN(skji_usb_hid_device),
             "A skji,usb-hid-device chosen node must be declared");
BUILD_ASSERT(
    !IS_ENABLED(CONFIG_CDC_ACM_SERIAL_INITIALIZE_AT_BOOT),
    "birdsong manages USB, disable CONFIG_CDC_ACM_SERIAL_INITIALIZE_AT_BOOT");

#define BIRDSONG_USB_UDC_DEV DEVICE_DT_GET(DT_NODELABEL(zephyr_udc0))

// define USB device that will be used

BUILD_ASSERT((CONFIG_BIRDSONG_USB_PID != 0x0 && CONFIG_BIRDSONG_USB_VID != 0x0),
             "USB VID and/or PID not set");

USBD_DEVICE_DEFINE(birdsong_usbd, BIRDSONG_USB_UDC_DEV, CONFIG_BIRDSONG_USB_VID,
                   CONFIG_BIRDSONG_USB_PID);
USBD_DESC_MANUFACTURER_DEFINE(birdsong_usbd_mfr,
                              CONFIG_BIRDSONG_USB_MANUFACTURER_STRING);
USBD_DESC_PRODUCT_DEFINE(birdsong_usbd_product,
                         CONFIG_BIRDSONG_USB_PRODUCT_STRING);
USBD_DESC_LANG_DEFINE(birdsong_usbd_lang);
IF_ENABLED(CONFIG_HWINFO,
           (USBD_DESC_SERIAL_NUMBER_DEFINE(birdsong_usbd_serial)));

USBD_DESC_CONFIG_DEFINE(fs_cfg_desc, "full speed config");

USBD_CONFIGURATION_DEFINE(birdsong_usbd_fs_cfg, USB_ATTRIBUTES,
                          CONFIG_BIRDSONG_USB_MAX_POWER, &fs_cfg_desc);

#if IS_ENABLED(CONFIG_USBD_MAX_SPEED_HIGH)
USBD_DESC_CONFIG_DEFINE(hs_cfg_desc, "high speed config");
USBD_CONFIGURATION_DEFINE(birdsong_usbd_hs_cfg, USB_ATTRIBUTES,
                          CONFIG_BIRDSONG_USB_MAX_POWER, &hs_cfg_desc);
#endif  // IS_ENABLED(CONFIG_USBD_MAX_SPEED_HIGH)

static enum birdsong_usb_status usb_status = BIRDSONG_USB_STATUS_DISCONNECTED;

static void raise_usb_status_changed_event(struct k_work* _work) {
  raise_birdsong_usb_conn_state_changed(
      (struct birdsong_usb_conn_state_changed){
          .conn_state = birdsong_usb_get_conn_state()});
}

K_WORK_DEFINE(usb_status_notifier_work, raise_usb_status_changed_event);

static void set_usb_status(enum birdsong_usb_status status);
static void birdsong_usb_pwr_handler(struct k_work* work);

static enum birdsong_usb_status usb_target_status =
    BIRDSONG_USB_STATUS_DISCONNECTED;
static bool    usb_pwr_target      = false;
static uint8_t usb_pwr_retry_count = 0;
static bool    usb_vbus_external   = false;

static K_WORK_DELAYABLE_DEFINE(birdsong_usb_pwr_work, birdsong_usb_pwr_handler);

static int birdsong_usbd_setup(void);

static int birdsong_usb_pwr(bool vtgt) {
  int err;
  if (vtgt) {
    if (!birdsong_usbd.status.initialized) {
      LOG_DBG("USB device not initialized, configuring");
      err = birdsong_usbd_setup();
      if (err < 0) {
        // running shutdown to clear partial setup run
        usbd_shutdown(&birdsong_usbd);
        return err;
      };
    };
    return usbd_enable(&birdsong_usbd);
  } else {
    int err = usbd_disable(&birdsong_usbd);
    if (err < 0 && err != -EALREADY) {
      return err;
    };
    if (!usb_vbus_external || !birdsong_usbd.status.initialized) {
      return 0;
    };
    return usbd_shutdown(&birdsong_usbd);
  };
};

static void apply_usb_pwr(void) {
  int err;
  err = birdsong_usb_pwr(usb_pwr_target);
  if (err < 0 && err != -EALREADY) {
    if (usb_pwr_retry_count > 3) {
      LOG_ERR("USB power mode change failed too often, err: %d", err);
      usb_pwr_retry_count = 0;
      // if !VBUS then USB isn't an available HID endpoint, even if
      // the stack doesn't shut down
      if (!usb_pwr_target) {
        set_usb_status(BIRDSONG_USB_STATUS_DISCONNECTED);
      };
      return;
    } else {
      LOG_DBG("failed to set USB device power, error %d, retrying", err);
      usb_pwr_retry_count++;
      err = k_work_reschedule(&birdsong_usb_pwr_work,
                              K_MSEC(USB_PWR_MODE_RETRY_MSEC));
      return;
    };
  };
  usb_pwr_retry_count = 0;
  set_usb_status(usb_target_status);
};

static void birdsong_usb_pwr_handler(struct k_work* work) { apply_usb_pwr(); };

struct usbd_context* birdsong_usb_get_context(void) { return &birdsong_usbd; }

#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
extern struct birdsong_pwr_stats* bird_pwr;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)

enum birdsong_usb_status birdsong_usb_get_status(void) { return usb_status; }

enum birdsong_usb_conn_state birdsong_usb_get_conn_state(void) {
  LOG_DBG("state: %d", usb_status);
  switch (usb_status) {
    case BIRDSONG_USB_STATUS_CONFIGURED:
    case BIRDSONG_USB_STATUS_SUSPENDED:
      return BIRDSONG_USB_CONN_HID;
    case BIRDSONG_USB_STATUS_DISCONNECTED:
      return BIRDSONG_USB_CONN_NONE;
    default:
      return BIRDSONG_USB_CONN_POWERED;
  }
}

// return ready for suspended so that the keyboard can wake the host on keypress
bool birdsong_usb_is_hid_ready(void) {
  return usb_status == BIRDSONG_USB_STATUS_CONFIGURED ||
         usb_status == BIRDSONG_USB_STATUS_SUSPENDED;
}

static void set_usb_status(enum birdsong_usb_status status) {
  if (status == usb_status) {
    return;
  };
  usb_status = status;
  k_work_submit(&usb_status_notifier_work);
}

static void birdsong_usbd_msg_cb(struct usbd_context* const ctx,
                                 const struct usbd_msg*     msg) {
  LOG_DBG("USB msg: %s", usbd_msg_type_string(msg->type));

  switch (msg->type) {
    case USBD_MSG_VBUS_READY:
      usb_pwr_target    = true;
      usb_target_status = BIRDSONG_USB_STATUS_POWERED;
      k_work_schedule(&birdsong_usb_pwr_work,
                      K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
      break;
    case USBD_MSG_VBUS_REMOVED:
      usb_pwr_target    = false;
      usb_target_status = BIRDSONG_USB_STATUS_DISCONNECTED;
      k_work_schedule(&birdsong_usb_pwr_work,
                      K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
      break;
    case USBD_MSG_RESET:
      set_usb_status(BIRDSONG_USB_STATUS_POWERED);
      break;
    case USBD_MSG_CONFIGURATION:
      set_usb_status(msg->status ? BIRDSONG_USB_STATUS_CONFIGURED
                                 : BIRDSONG_USB_STATUS_POWERED);
      break;
    case USBD_MSG_SUSPEND:
      if (usb_status == BIRDSONG_USB_STATUS_CONFIGURED) {
        set_usb_status(BIRDSONG_USB_STATUS_SUSPENDED);
      }
      break;
    case USBD_MSG_RESUME:
      if (usb_status == BIRDSONG_USB_STATUS_SUSPENDED) {
        set_usb_status(BIRDSONG_USB_STATUS_CONFIGURED);
      }
      break;
    case USBD_MSG_UDC_ERROR:
    case USBD_MSG_STACK_ERROR:
      LOG_ERR("USB error: %s (%d)", usbd_msg_type_string(msg->type),
              msg->status);
      break;
    default:
      // possibly want to include a debug log here depending on noise of
      // unhandled messages?
      break;
  }
}

#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
int birdsong_report_vbus(bool vbus) {
  if (vbus) {
    usb_pwr_target    = true;
    usb_target_status = BIRDSONG_USB_STATUS_POWERED;
    k_work_schedule(&birdsong_usb_pwr_work,
                    K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
    return 0;
  } else {
    usb_pwr_target    = false;
    usb_target_status = BIRDSONG_USB_STATUS_DISCONNECTED;
    k_work_schedule(&birdsong_usb_pwr_work,
                    K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
  };
  return 0;
}
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)

// on wake, retry bringing USB up if VBUS is present but USB isn't enabled
void birdsong_usb_wake(void) {
  if (usb_pwr_target && !birdsong_usbd.status.enabled) {
    k_work_schedule(&birdsong_usb_pwr_work,
                    K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
  };
}

static int add_configuration(const enum usbd_speed    speed,
                             struct usbd_config_node* config) {
  int ret = usbd_add_configuration(&birdsong_usbd, speed, config);
  if (ret < 0) {
    LOG_ERR("unable to add configuration, error %d", ret);
    return ret;
  }

  // register all USB classes to allow for shell, logging, studio, etc shared
  // with HID)
  ret = usbd_register_all_classes(&birdsong_usbd, speed, 1, NULL);
  if (ret < 0) {
    LOG_ERR("unable to register classes, error %d", ret);
    return ret;
  }

  if (IS_ENABLED(CONFIG_USBD_CDC_ACM_CLASS)) {
    ret = usbd_device_set_code_triple(&birdsong_usbd, speed,
                                      USB_BCC_MISCELLANEOUS, 0x02, 0x01);
  } else {
    ret = usbd_device_set_code_triple(&birdsong_usbd, speed, 0, 0, 0);
  }

  return ret;
}

static int birdsong_usbd_setup(void) {
  int ret;

  ret = usbd_add_descriptor(&birdsong_usbd, &birdsong_usbd_lang);
  if (ret < 0) {
    LOG_ERR("unable to add language to descriptor, error %d", ret);
    return ret;
  }
  ret = usbd_add_descriptor(&birdsong_usbd, &birdsong_usbd_mfr);
  if (ret < 0) {
    LOG_ERR("unable to add manufacturer to descriptor, error %d", ret);
    return ret;
  }
  ret = usbd_add_descriptor(&birdsong_usbd, &birdsong_usbd_product);
  if (ret < 0) {
    LOG_ERR("unable to add product to descriptor, error %d", ret);
    return ret;
  }

#if IS_ENABLED(CONFIG_HWINFO)
  ret = usbd_add_descriptor(&birdsong_usbd, &birdsong_usbd_serial);
  if (ret < 0) {
    LOG_ERR("unable to add serial number to descriptor, error %d", ret);
    return ret;
  }
#endif  // IS_ENABLED(CONFIG_HWINFO)

#if IS_ENABLED(CONFIG_USBD_MAX_SPEED_HIGH)
  if (usbd_caps_speed(&birdsong_usbd) == USBD_SPEED_HS) {
    ret = add_configuration(USBD_SPEED_HS, &birdsong_usbd_hs_cfg);
    if (ret < 0) {
      LOG_ERR("unable to add high speed config, error %d", ret);
      return ret;
    }
  }
#endif  // IS_ENABLED(CONFIG_USBD_MAX_SPEED_HIGH)

  ret = add_configuration(USBD_SPEED_FS, &birdsong_usbd_fs_cfg);
  if (ret < 0) {
    LOG_ERR("unable to add full speed config, error %d", ret);
    return ret;
  }
  ret = usbd_msg_register_cb(&birdsong_usbd, birdsong_usbd_msg_cb);
  if (ret < 0) {
    LOG_ERR("unable to register USB message callback, error %d", ret);
    return ret;
  }
  ret = usbd_init(&birdsong_usbd);
  if (ret < 0) {
    LOG_ERR("failed to initialize USB device, error %d", ret);
    return ret;
  }

  return ret;
}

static int birdsong_usb_init(void) {
  if (usbd_can_detect_vbus(&birdsong_usbd)) {
    return birdsong_usbd_setup();
  }

#if IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
  usb_vbus_external = true;
  k_msleep(CHARGER_VBUS_DELAY_MSEC);
  if (bird_pwr->pg) {
    usb_pwr_target    = true;
    usb_target_status = BIRDSONG_USB_STATUS_POWERED;
    k_work_schedule(&birdsong_usb_pwr_work,
                    K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
  }
#else
  usb_pwr_target    = true;
  usb_target_status = BIRDSONG_USB_STATUS_POWERED;
  k_work_schedule(&birdsong_usb_pwr_work, K_MSEC(USB_PWR_MODE_BUS_READY_MSEC));
#endif  // IS_ENABLED(CONFIG_BIRDSONG_CHARGER_PG)
  return 0;
}

SYS_INIT(birdsong_usb_init, APPLICATION, CONFIG_BIRDSONG_USB_INIT_PRIORITY);

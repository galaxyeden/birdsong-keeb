/*
 * Copyright (c) 2026 eden ariel and ember ana
 *
 * TI LP5814 driver for the skji coquette keyboard, LP5814 only partially
 * implemented based in part on inspiration and understanding from studying
 * in-tree drivers, parts of them that are modified have their original licenses
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#define DT_DRV_COMPAT ti_lp5814_birdsong

#include <led/lp5814_birdsong.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>

LOG_MODULE_REGISTER(lp5814, CONFIG_LED_LOG_LEVEL);

enum lp5814_outputs {
  LP5814_OUT0,
  LP5814_OUT1,
  LP5814_OUT2,
  LP5814_OUT3,
  LP5814_OUTPUT_COUNT,
};

struct lp5814_config {
  struct i2c_dt_spec  i2c;
  struct gpio_dt_spec enable_gpio;
  bool                drive_current_high;
  int                 outputs_enabled;
  bool                log_scale_en;
  int                 outputs_fade_en;
  int                 led0_dot_current;
  int                 led1_dot_current;
  int                 led2_dot_current;
  int                 led3_dot_current;
  int                 led_fade_time;
  int                 startup_brightness;
};

static int lp5814_set_current(const struct device* dev) {
  const struct lp5814_config* config = dev->config;
  int                         ret;
  uint8_t tx_buf[5] = {LP5814_OUT0_DC, config->led0_dot_current,
                       config->led1_dot_current, config->led2_dot_current,
                       config->led3_dot_current};
  ret               = i2c_write_dt(&config->i2c, tx_buf, sizeof(tx_buf));
  return ret;
}

static int lp5814_set_brightness(const struct device* dev, uint32_t led,
                                 uint8_t brightness) {
  const struct lp5814_config* config = dev->config;
  uint8_t                     val;
  int                         ret;

  if (led >= 4) {
    return -EINVAL;
  }
  ret = i2c_reg_write_byte_dt(&config->i2c, LP5814_STOP_CMD, LP5814_STOP_VAL);
  if (ret < 0) {
    LOG_ERR("engine stop failed, error %d", ret);
    return ret;
  };
  ret = i2c_reg_update_byte_dt(&config->i2c, LP5814_DEV_CONFIG3, BIT(led), 0x0);
  if (ret < 0) {
    LOG_ERR("disable animation failed for channel %d", led);
    return ret;
  };
  val = brightness * 255 / 100;
  val = val > 0xFF ? 0xFF : (val < 0x00 ? 0x00 : val);
  ret = i2c_reg_write_byte_dt(&config->i2c, LP5814_OUT0_MANUAL_PWM + led, val);
  if (ret < 0) {
    LOG_ERR("channel %d update failed", led);
    return ret;
  }

  return 0;
}

static int lp5814_enable(const struct device* dev) {
  const struct lp5814_config* config     = dev->config;
  const struct i2c_dt_spec*   i2c_config = &config->i2c;
  const struct device*        i2c_dev    = i2c_config->bus;
  int                         ret;
  ret = pm_device_action_run(i2c_dev, PM_DEVICE_ACTION_RESUME);
  if ((ret != -EALREADY) && (ret < 0)) {
    LOG_ERR("i2c resume-from-eep failed, err: %d", ret);
    return ret;
  }
  if (!i2c_is_ready_dt(&config->i2c)) {
    LOG_ERR("I2C device not ready");
    return -ENODEV;
  }
  i2c_configure(i2c_dev, I2C_SPEED_SET(I2C_SPEED_STANDARD));
  if (config->enable_gpio.port) {
    if (!gpio_is_ready_dt(&config->enable_gpio)) {
      LOG_ERR("Enable GPIO not ready");
      return -ENODEV;
    }
    ret = gpio_pin_configure_dt(&config->enable_gpio, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
      LOG_ERR("Failed to configure enable_gpio, err: %d", ret);
      return ret;
    }
    k_msleep(4);
  }

  // restore to known state upon startup and set to manual pwm

  ret = i2c_reg_write_byte_dt(&config->i2c, LP5814_RESET_CMD, LP5814_RESET_VAL);
  if (ret < 0) {
    for (int i = 0; i < 8; i++) {
      i2c_recover_bus(i2c_dev);
      k_usleep(100);
    };
    k_msleep(4);
    ret =
        i2c_reg_write_byte_dt(&config->i2c, LP5814_RESET_CMD, LP5814_RESET_VAL);
    if (ret < 0) {
      LOG_ERR("chip reset failed, err: %d", ret);
      return ret;
    };
  };

  ret = i2c_reg_write_byte_dt(&config->i2c, LP5814_CHIP_EN, 0x01);
  if (ret < 0) {
    LOG_ERR("chip enable failed, err: %d", ret);
    return ret;
  }
  ret =
      i2c_reg_write_byte_dt(&config->i2c, LP5814_FLAG_CLR, LP5814_CLEAR_FLAGS);
  if (ret < 0) {
    LOG_ERR("flag clear failed, err: %d", ret);
    return ret;
  };
  ret = lp5814_set_current(dev);
  if (ret < 0) {
    LOG_ERR("led dot current update failed, err: %d", ret);
    return ret;
  };
  ret = i2c_reg_update_byte_dt(&config->i2c, LP5814_DEV_CONFIG1,
                               LP5814_DEV_CONFIG1_OUT_EN_MASK,
                               config->outputs_enabled);
  if (ret < 0) {
    LOG_ERR("enable leds failed %d", ret);
    return ret;
  };
  ret = i2c_reg_update_byte_dt(&config->i2c, LP5814_DEV_CONFIG2,
                               LP5814_DEV_CONFIG2_FADE_TIME_MASK,
                               config->led_fade_time);
  if (ret < 0) {
    LOG_ERR("set fade time failed %d", ret);
    return ret;
  };
  ret = i2c_reg_update_byte_dt(&config->i2c, LP5814_DEV_CONFIG2,
                               LP5814_DEV_CONFIG2_FADE_EN_MASK,
                               config->outputs_fade_en);
  if (ret < 0) {
    LOG_ERR("set fade enable failed %d", ret);
    return ret;
  };
  if (config->log_scale_en == true) {
    ret = i2c_reg_update_byte_dt(&config->i2c, LP5814_DEV_CONFIG3,
                                 LP5814_DEV_CONFIG3_EXP_PWM_MASK, 0xF);
    if (ret < 0) {
      printf("set exponential curve failed\n");
      return ret;
    };
  }
  ret = i2c_reg_update_byte_dt(&config->i2c, LP5814_DEV_CONFIG3,
                               LP5814_DEV_CONFIG3_ANIMATION_MASK, 0x0);
  if (ret < 0) {
    printf("set pwm manual failed\n");
    return ret;
  };
  ret =
      i2c_reg_write_byte_dt(&config->i2c, LP5814_UPDATE_CMD, LP5814_UPDATE_VAL);
  if (ret < 0) {
    LOG_ERR("settings update failed %d", ret);
    return ret;
  };
  uint8_t tx_buf[5] = {LP5814_OUT0_MANUAL_PWM, config->startup_brightness,
                       config->startup_brightness, config->startup_brightness,
                       config->startup_brightness};
  ret               = i2c_write_dt(&config->i2c, tx_buf, sizeof(tx_buf));
  if (ret < 0) {
    LOG_ERR("apply startup brightness level failed %d", ret);
    return ret;
  };
  LOG_INF("%s enabled and configured", dev->name);
  return 0;
}

static int lp5814_disable(const struct device* dev) {
  const struct lp5814_config* config     = dev->config;
  const struct i2c_dt_spec*   i2c_config = &config->i2c;
  const struct device*        i2c_dev    = i2c_config->bus;
  int                         ret;
  int                         i2c_eepy = 0;
  ret = pm_device_action_run(i2c_dev, PM_DEVICE_ACTION_RESUME);
  if ((ret != -EALREADY) && (ret < 0)) {
    LOG_ERR("i2c resume-to-eep failed, err: %d", ret);
    return ret;
  } else if (ret != -EALREADY) {
    i2c_eepy = 1;
  }
  if (!i2c_is_ready_dt(&config->i2c)) {
    LOG_ERR("I2C device not ready");
    return -ENODEV;
  };
  ret = i2c_reg_write_byte_dt(&config->i2c, LP5814_CHIP_EN, 0x00);
  if (ret < 0) {
    LOG_INF("chip en 0 write failed %d", ret);
  };
  ret = i2c_reg_write_byte_dt(&config->i2c, LP5814_SHUTDOWN_CMD,
                              LP5814_SHUTDOWN_VAL);
  if (ret < 0) {
    LOG_INF("shutdown write failed %d", ret);
  };
  if (i2c_eepy == 1) {
    ret = pm_device_action_run(i2c_dev, PM_DEVICE_ACTION_SUSPEND);
    if (ret < 0) {
      LOG_INF("shut i2c back down failed %d", ret);
    };
  }
  LOG_INF("%s disabled", dev->name);
  return 0;
}

static int lp5814_init(const struct device* dev) {
  int                         ret;
  const struct lp5814_config* config = dev->config;

  if (pm_device_on_power_domain(dev)) {
    pm_device_init_off(dev);
    LOG_INF("initialized %s in PM_DEVICE_STATE_OFF", dev->name);
    ret = pm_device_runtime_enable(dev);
    if ((ret < 0) && (ret != -ENOSYS)) {
      return ret;
    }
    return 0;
  }
  if (config->startup_brightness == 0x0) {
    pm_device_init_suspended(dev);
    LOG_INF("initialized %s in PM_DEVICE_STATE_SUSPENDED", dev->name);
    ret = pm_device_runtime_enable(dev);
    if ((ret < 0) && (ret != -ENOSYS)) {
      return ret;
    }
    return lp5814_disable(dev);
  }
  ret = pm_device_runtime_enable(dev);
  if ((ret < 0) && (ret != -ENOSYS)) {
    return ret;
  }
  return lp5814_enable(dev);
}

#ifdef CONFIG_PM_DEVICE
static int lp5814_pm_action(const struct device*  dev,
                            enum pm_device_action action) {
  int ret;
  switch (action) {
    case PM_DEVICE_ACTION_TURN_ON:
    case PM_DEVICE_ACTION_RESUME:
      ret = lp5814_enable(dev);
      if (ret < 0) {
        LOG_ERR("enable LP5814 failed %d", ret);
        return ret;
      }
      break;
    case PM_DEVICE_ACTION_TURN_OFF:
    case PM_DEVICE_ACTION_SUSPEND:
      ret = lp5814_disable(dev);
      if (ret < 0) {
        LOG_ERR("disable LP5814 failed %d", ret);
        return ret;
      }
      break;
    default:
      return -ENOTSUP;
  }
  return 0;
}
#endif /* CONFIG_PM_DEVICE */

#define LP5814_DEFINE(id)                                                    \
  static const struct lp5814_config lp5814_config_##id = {                   \
      .i2c                = I2C_DT_SPEC_INST_GET(id),                        \
      .enable_gpio        = GPIO_DT_SPEC_INST_GET_OR(id, enable_gpios, {0}), \
      .drive_current_high = DT_INST_PROP_OR(id, drive_current_high, false),  \
      .outputs_enabled    = DT_INST_PROP_OR(id, outputs_enabled, 0xF),       \
      .log_scale_en       = DT_INST_PROP_OR(id, log_scale_en, false),        \
      .outputs_fade_en    = DT_INST_PROP_OR(id, outputs_fade_en, 0x0),       \
      .led0_dot_current   = DT_INST_PROP_OR(id, led0_dot_current, 0xFF),     \
      .led1_dot_current   = DT_INST_PROP_OR(id, led1_dot_current, 0xFF),     \
      .led2_dot_current   = DT_INST_PROP_OR(id, led2_dot_current, 0xFF),     \
      .led3_dot_current   = DT_INST_PROP_OR(id, led3_dot_current, 0xFF),     \
      .led_fade_time      = DT_INST_PROP_OR(id, led_fade_time, 0x0),         \
      .startup_brightness = DT_INST_PROP_OR(id, startup_brightness, 0x0),    \
  };                                                                         \
                                                                             \
  PM_DEVICE_DT_INST_DEFINE(id, lp5814_pm_action);                            \
                                                                             \
  DEVICE_DT_INST_DEFINE(id, &lp5814_init, PM_DEVICE_DT_INST_GET(id), NULL,   \
                        &lp5814_config_##id, POST_KERNEL,                    \
                        CONFIG_LED_INIT_PRIORITY, &lp5814_led_api);

static DEVICE_API(led, lp5814_led_api) = {
    .set_brightness = lp5814_set_brightness,
};

DT_INST_FOREACH_STATUS_OKAY(LP5814_DEFINE)

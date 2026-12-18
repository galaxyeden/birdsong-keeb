/*
 * birdsong keyboard power controls
 * Copyright (c) 2026 the birdsong team
 *
 * SPDX-License-Identifier: EUPL-1.2
 */

#define DT_DRV_COMPAT skji_birdsong_behavior_pwr_ctrl

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <drivers/behavior.h>

#include <birdsong/pwrmgmt/states.h>
#include <dt-bindings/birdsong/pwr_ctrl.h>

#include <zephyr/logging/log.h>

LOG_MODULE_DECLARE(skji, CONFIG_BIRDSONG_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct behavior_pwr_ctrl_config {
  int type;
};

#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata no_arg_values[] = {
    {
     .display_name = "reboop",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = RST_CMD,
     },
    {
     .display_name = "hardware reboop",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = HWRST_CMD,
     },
    {
     .display_name = "booploader",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = BOOP_CMD,
     },
    {
     .display_name = "system off",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = PWROFF_CMD,
     },
    {
     .display_name = "ship mode",
     .type         = BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE,
     .value        = SHIP_CMD,
     },
};

static const struct behavior_parameter_metadata_set no_args_set = {
    .param1_values     = no_arg_values,
    .param1_values_len = ARRAY_SIZE(no_arg_values),
};

static const struct behavior_parameter_metadata_set sets[] = {no_args_set};

static const struct behavior_parameter_metadata metadata = {
    .sets_len = ARRAY_SIZE(sets),
    .sets     = sets,
};
#endif /*IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)*/

static int on_keymap_binding_pressed(
    struct birdsong_behavior_binding*      binding,
    struct birdsong_behavior_binding_event event) {
  const struct device* dev =
      birdsong_behavior_get_binding(binding->behavior_dev);
  const struct behavior_pwr_ctrl_config* cfg = dev->config;
#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  switch (cfg->type) {
    case RST_CMD:
      return set_birdsong_pwrmgmt_state(PWR_STATE_REBOOP);
    case HWRST_CMD:
      return set_birdsong_pwrmgmt_state(PWR_STATE_HW_REBOOP);
    case BOOP_CMD:
      return set_birdsong_pwrmgmt_state(PWR_STATE_BOOPLOADER);
    case PWROFF_CMD:
      return set_birdsong_pwrmgmt_state(PWR_STATE_OFF);
    case SHIP_CMD:
      return set_birdsong_pwrmgmt_state(PWR_STATE_SHIP);
    default:
      return -ENOTSUP;
  }
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  return -ENOTSUP;
}

static int on_keymap_binding_released(
    struct birdsong_behavior_binding*      binding,
    struct birdsong_behavior_binding_event event) {
  return BIRDSONG_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_birdsong_pwr_ctrl_driver_api =
    {
        .binding_pressed  = on_keymap_binding_pressed,
        .binding_released = on_keymap_binding_released,
        .locality         = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
        .parameter_metadata = &metadata,
#endif  // IS_ENABLED(CONFIG_BIRDSONG_BEHAVIOR_METADATA)
};

#define PWRCTRL_INST(n)                                                       \
  static const struct behavior_pwr_ctrl_config behavior_pwr_ctrl_config_##n = \
      {                                                                       \
          .type = DT_INST_PROP(n, type),                                      \
  };                                                                          \
  BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &behavior_pwr_ctrl_config_##n, \
                          POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,   \
                          &behavior_birdsong_pwr_ctrl_driver_api);

DT_INST_FOREACH_STATUS_OKAY(PWRCTRL_INST)

#endif  // DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

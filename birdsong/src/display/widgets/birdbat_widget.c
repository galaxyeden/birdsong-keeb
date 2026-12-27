/*
 * Copyright (c) 2025 eden ariel and ember ana
 * birdsong battery widget for lvgl
 */

#include <zephyr/logging/log.h>

#include <birdsong/hw_pwrmgmt.h>
#include <birdbat_widget.h>

LOG_MODULE_DECLARE(skji, CONFIG_LOG_DEFAULT_LEVEL);

extern struct birdsong_pwr_stats* bird_pwr;

extern const lv_image_dsc_t heart_empty;
extern const lv_image_dsc_t heart_1_4;
extern const lv_image_dsc_t heart_2_4;
extern const lv_image_dsc_t heart_3_4;
extern const lv_image_dsc_t heart_full;
extern const lv_image_dsc_t heart_in_heart;
extern const lv_image_dsc_t heart_charging;
extern const lv_image_dsc_t heart_warn;

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

static void update_battery_icon(lv_obj_t* birdbat) {
  switch (bird_pwr->indicator) {
    case BATTERY_EMPTY:
      lv_img_set_src(birdbat, &heart_warn);
      break;
    case BATTERY_1_4:
      lv_img_set_src(birdbat, &heart_1_4);
      break;
    case BATTERY_2_4:
      lv_img_set_src(birdbat, &heart_2_4);
      break;
    case BATTERY_3_4:
      lv_img_set_src(birdbat, &heart_3_4);
      break;
    case BATTERY_4_4:
      lv_img_set_src(birdbat, &heart_full);
      break;
    case CONNECTED_CHARGING:
      lv_img_set_src(birdbat, &heart_charging);
      break;
    case CONNECTED_CHARGED:
      lv_img_set_src(birdbat, &heart_in_heart);
      break;
    case BATTERY_ERROR:
    default:
      lv_img_set_src(birdbat, &heart_warn);
      break;
  };
};

void birdbat_update_icon_callback(void) {
  struct birdsong_battery_widget* widget;
  SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
    update_battery_icon(widget->obj);
  };
};

int birdbat_widget_init(struct birdsong_battery_widget* widget,
                                 lv_obj_t*                       parent) {
  widget->obj = lv_img_create(parent);
  sys_slist_append(&widgets, &widget->node);
  return 0;
};

lv_obj_t* birdbat_widget_obj(struct birdsong_battery_widget* widget) {
  return widget->obj;
};

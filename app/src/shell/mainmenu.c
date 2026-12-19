/*
 * birdsong shell main menu
 * Copyright (c) 2026 eden ariel and ember ana
 * exception - Rick Astley lyrics included as artistic quotation
 * SPDX-License-Identifier: EUPL-1.2
 */

#include <birdsong/shell/mainmenu.h>
#include <birdsong/pwrmgmt/pm.h>
#include <birdsong/pwrmgmt/states.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#if CONFIG_BOARD_COQUETTE
#include <coquette/coquette_glow_cmds.h>
#include <nrfx_clock_hfclk.h>
#endif  // CONFIG_BOARD_COQUETTE

#include <cmsis_core.h>

#include <zephyr/bindesc.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/pm/policy.h>
#include <zephyr/settings/settings.h>
#include <zephyr/shell/shell.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/printk.h>

#if CONFIG_BOARD_COQUETTE
#include <coquette/coquette_glow_cmds.h>
#endif  // CONFIG_BOARD_COQUETTE

LOG_MODULE_DECLARE(skji, CONFIG_LOG_DEFAULT_LEVEL);

#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
extern struct birdsong_pwr_stats* bird_pwr;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)

// switch to Zephyr shell
static int zephyr_shell_callback(const struct shell* shell, size_t argc,
                                 char** argv) {
  shell_fprintf(shell, SHELL_NORMAL,
                "%stime to look at the Zephyr shell together?%s\n",
                TERM_COLOR(69), TERM_CLR_STYLE);
  shell_set_root_cmd(NULL);
  return 0;
};

// yes we need a rickroll
static int rickroll(const struct shell* shell, size_t argc, char** argv) {
  shell_fprintf(shell, SHELL_NORMAL,
                "\n%sWe\'re no strangers to love\n\n"
                "%sYou know the rules and so do I\n"
                "A full commitment\'s what I\'m thinkin\' of\n"
                "\n%sYou wouldn\'t get this from any other guy\n\n"
                "%sI just wanna tell you how I\'m feeling\n"
                "\n%sGotta make you understand\n\n"
                "%sNever gonna give you up,\n"
                "  never gonna let you down\n"
                "Never gonna run around and desert you\n"
                "Never gonna make you cry,\n"
                "  never gonna say goodbye\n"
                "Never gonna tell a lie and hurt you%s\n\n",
                TERM_COLOR(81), TERM_COLOR(219), TERM_COLOR(81),
                TERM_COLOR(219), TERM_COLOR(81), TERM_COLOR(219),
                TERM_CLR_STYLE);
  return 0;
};

static int vcom_callback(const struct shell* shell, size_t argc, char** argv) {
  int vcom = strtol(argv[1], NULL, 10);
#if IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_VCOM_CTRL)
  int ret = birdsong_set_display_vcom(vcom);
  if (ret < 0) {
    shell_fprintf(shell, SHELL_NORMAL,
                  "%sbirdsong doesn't control your display!%s\n",
                  TERM_COLOR(196), TERM_CLR_STYLE);
    return -ENOTSUP;
  };
  shell_fprintf(shell, SHELL_NORMAL,
                "%sls0xx vcom inversion every %dms set!%s\n", TERM_COLOR(49),
                vcom, TERM_CLR_STYLE);
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_DISPLAY_VCOM_CTRL)
  shell_fprintf(shell, SHELL_NORMAL,
                "%sbirdsong doesn't control your display!%s\n", TERM_COLOR(196),
                TERM_CLR_STYLE);
  return -ENOTSUP;
};

static int clock_speed_callback(const struct shell* shell, size_t argc,
                                char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_SHELL_CLOCK)
  int spd = strtol(argv[1], NULL, 10);
  if (spd == 128) {
    nrfx_clock_hfclk_divider_set(NRF_CLOCK_HFCLK_DIV_1);
    shell_fprintf(shell, SHELL_NORMAL,
                  "%shere we go... hang on tight... now 128 MHz!\n%s",
                  TERM_COLOR(165), TERM_CLR_STYLE);
    return 0;
  } else if (spd == 64) {
    nrfx_clock_hfclk_divider_set(NRF_CLOCK_HFCLK_DIV_2);
    shell_fprintf(
        shell, SHELL_NORMAL,
        "%sslow down and smell the roses, there's no hurry at 64 MHz %s\n",
        TERM_COLOR(197), TERM_CLR_STYLE);
    return 0;
  } else {
    shell_fprintf(
        shell, SHELL_NORMAL,
        "%snRF5340 CPUAPP core can run only at 64 or 128 MHz, sorry!\n%s",
        TERM_COLOR(196), TERM_CLR_STYLE);
    return -EINVAL;
  };
#endif  // IS_ENABLED(CONFIG_BIRDSONG_SHELL_CLOCK)
  shell_fprintf(shell, SHELL_NORMAL, "%sbirdsong doesn't control time!\n%s",
                TERM_COLOR(196), TERM_CLR_STYLE);
  return -ENOTSUP;
};

#if DT_NODE_EXISTS(DT_NODELABEL(clktest))

static const struct gpio_dt_spec clktest_gpio =
    GPIO_DT_SPEC_GET(DT_NODELABEL(clktest), gpios);

void clock_test_handler(struct k_timer* dummy) {
  gpio_pin_toggle_dt(&clktest_gpio);
};

K_TIMER_DEFINE(blinkclk, clock_test_handler, NULL);

int clktest_callback(const struct shell* shell, size_t argc, char** argv) {
  int ticks = strtol(argv[1], NULL, 10);
  shell_fprintf(shell, SHELL_NORMAL,
                "\n%stoggling clktest pin every %d ticks%s\n", TERM_COLOR(27),
                ticks, TERM_CLR_STYLE);
  int ret;
  if (!gpio_is_ready_dt(&clktest_gpio)) {
    return -ENODEV;
  };
  ret = gpio_pin_configure_dt(&clktest_gpio, GPIO_OUTPUT_ACTIVE);
  if (ret < 0) {
    return ret;
  };
  if (ticks <= 0) {
    k_timer_stop(&blinkclk);
  } else {
    k_timer_start(&blinkclk, K_TICKS(ticks), K_TICKS(ticks));
  };
  return 0;
};

#elif IS_ENABLED(CONFIG_BOARD_FAYGELE)

int clktest_callback(const struct shell* shell, size_t argc, char** argv) {
  int          seconds = strtol(argv[1], NULL, 10);
  unsigned int key;
  uint32_t     lse0, hse0, lse1, hse1;

  pm_policy_state_all_lock_get();

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  key  = irq_lock();
  lse0 = k_cycle_get_32();
  hse0 = DWT->CYCCNT;
  irq_unlock(key);
  shell_fprintf(shell, SHELL_NORMAL,
                "\nRunning LSE vs HSE clock test for %d seconds\n", seconds);
  k_sleep(K_SECONDS(seconds));

  key  = irq_lock();
  lse1 = k_cycle_get_32();
  hse1 = DWT->CYCCNT;
  irq_unlock(key);

  pm_policy_state_all_lock_put();

  int64_t d_lse = (uint32_t)(lse1 - lse0);
  int64_t d_hse = (uint32_t)(hse1 - hse0);
  int64_t ppm   = (d_lse - d_hse) * 1000000 / d_hse;

  shell_fprintf(shell, SHELL_NORMAL, "\nLSE offset from HSE: %lld ppm\n", ppm);
  return 0;
};
#else
int clktest_callback(const struct shell* shell, size_t argc, char** argv) {
  shell_fprintf(shell, SHELL_NORMAL,
                "\n%sno node labeled clktest, test impossible%s\n",
                TERM_COLOR(196), TERM_CLR_STYLE);
  return 0;
};
#endif  // DT_NODE_EXISTS(DT_NODELABEL(clktest))

int birdsong_status_callback(const struct shell* shell, size_t argc,
                             char** argv) {
  shell_fprintf(shell, SHELL_NORMAL, "\n%syou know the rules, and so do i,%s\n",
                TERM_COLOR(45), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%strans rights %sare %shuman rights!%s\n\n", TERM_COLOR(219),
                TERM_COLOR(255), TERM_COLOR(81), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%s%sbirdsong device info:%s\n\n",
                TERM_BOLD, TERM_COLOR(201), TERM_CLR_STYLE);
  k_usleep(86);
  shell_fprintf(shell, SHELL_NORMAL, "%sname:         %s%s%s\n",
                TERM_COLOR(165), TERM_COLOR(212), CONFIG_BIRDSONG_NAME,
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%sboard:        %s%s%s\n",
                TERM_COLOR(165), TERM_COLOR(122), CONFIG_BOARD_TARGET,
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%sapp:          %s%s%s\n",
                TERM_COLOR(165), TERM_COLOR(9), CONFIG_RUNNING_APP_NAME,
                TERM_CLR_STYLE);
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  shell_fprintf(shell, SHELL_NORMAL, "%sbat voltage:  %s%d%s%s\n",
                TERM_COLOR(165), TERM_COLOR(225), bird_pwr->mv, " mV",
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%sbat level:    %s%d%s%s\n",
                TERM_COLOR(165), TERM_COLOR(208), bird_pwr->bat_percent, "%",
                TERM_CLR_STYLE);
  k_usleep(86);
  shell_fprintf(shell, SHELL_NORMAL, "%spower good?:  %s%s%s\n",
                TERM_COLOR(165), TERM_COLOR(198), bird_pwr->pg ? "yes" : "no",
                TERM_CLR_STYLE);
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  k_usleep(86);
  shell_fprintf(shell, SHELL_NORMAL, "%suptime:       %s%lld%s\n",
                TERM_COLOR(165), TERM_COLOR(46), k_uptime_get(),
                TERM_CLR_STYLE);
  return 0;
};

// command list
static int print_birdsong_cmd_list(const struct shell* shell) {
  k_msleep(18);
  shell_fprintf(shell, SHELL_NORMAL, "\n");
  shell_fprintf(shell, SHELL_NORMAL,
                "%s       🬭🬭 🬖🬋🬢 🬭🬭               %s🬖🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬢%s\n",
                TERM_COLOR(45), TERM_COLOR(198), TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s      🬔  🬧🬀 🬁🬔  🬧              %s▌ %sbirdsong device%s ▐%s\n",
      TERM_COLOR(45), TERM_COLOR(198), TERM_COLOR(49), TERM_COLOR(198),
      TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s      ▌  ▐   ▌  ▐              %s▌ %scontrol menu%s    ▐%s\n",
      TERM_COLOR(45), TERM_COLOR(198), TERM_COLOR(49), TERM_COLOR(198),
      TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s      ▌  ▐   ▌  ▐              %s🬈🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬋🬅%s\n",
                TERM_COLOR(45), TERM_COLOR(198), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s      ▌  ▐   ▌  ▐          %scommand list:%s\n",
                TERM_COLOR(45), TERM_COLOR(51), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s🬞🬅🬂🬂🬢 ▌  ▐   ▌  ▐ 🬖🬂🬂🬈🬏    %s- about          - glow%s\n",
                TERM_COLOR(45), TERM_COLOR(196), TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s🬁🬢   ▚🬈🬢🬖🬅🬢🬭🬖🬈🬢🬖🬅▞   🬖🬀    %s- status         - fireflies%s\n",
      TERM_COLOR(45), TERM_COLOR(208), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s  🬂🬢               🬖🬂      %s- booploader     - vcom%s\n",
                TERM_COLOR(45), TERM_COLOR(226), TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s   ▐      %s🬭🬭🬭%s      ▌       %s- reboop         - clkspd%s\n",
      TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(45), TERM_COLOR(118),
      TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s   ▐   %s🬭🬋🬂   🬂🬋🬭%s   ▌       %s- pwroff         - clktest%s\n",
      TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(45), TERM_COLOR(33),
      TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s   ▐ %s🬞🬅   %s🬵▇🬱%s   🬈🬏%s ▌       %s- zephyr         - home%s\n",
      TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(37), TERM_COLOR(255),
      TERM_COLOR(45), TERM_COLOR(93), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%s   ▐  %s🬈🬭  %s🬁🬎🬀%s  🬭🬅%s  ▌%s\n",
                TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(37),
                TERM_COLOR(255), TERM_COLOR(45), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s    🬈🬏  %s🬂🬋🬭🬭🬭🬋🬂 %s 🬞🬅        %srunning app: %s%s%s\n",
                TERM_COLOR(45), TERM_COLOR(255), TERM_COLOR(45),
                TERM_COLOR(129), TERM_COLOR(9), CONFIG_RUNNING_APP_NAME,
                TERM_CLR_STYLE);
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s     🬁🬈🬋🬭🬭🬭🬭🬭🬭🬭🬋🬅🬀    %sbattery lvl: %d%s  %spower good?: %s%s\n\n",
      TERM_COLOR(45), TERM_COLOR(84), bird_pwr->mv, "mV", TERM_COLOR(209),
      bird_pwr->pg ? "yes" : "no", TERM_CLR_STYLE);
#else
  shell_fprintf(shell, SHELL_NORMAL, "%s      🬂🬋🬭🬭🬭🬭🬭🬭🬭🬋🬂 %s\n\n",
                TERM_COLOR(45), TERM_CLR_STYLE);
#endif  //  IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  shell_fprintf(
      shell, SHELL_NORMAL,
      "  %s©2026 eden ariel, ember ana, and rest of the birdsong team%s\n\n",
      TERM_COLOR(213), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "                    🥺 %s%sbirdsong.club%s 🥺\n\n",
                TERM_ITALICS, TERM_COLOR(50), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "          %s~~~~trans rights %sare %shuman rights!!!~~~~%s\n",
                TERM_COLOR(81), TERM_COLOR(255), TERM_COLOR(213),
                TERM_CLR_STYLE);
  return 0;
};

// init function to switch to birdsong commands
static int birdsong_shell_init(void) {
  shell_set_root_cmd("birdsong_ctrl");
  return 0;
};

static int birdsong_devtools_shell_set(const struct shell* shell, size_t argc,
                                       char** argv) {
  int ret;
  ret = print_birdsong_cmd_list(shell);
  shell_set_root_cmd("birdsong_ctrl");
  return ret;
};

static int birdsong_app_shell_callback(const struct shell* shell, size_t argc,
                                       char** argv) {
  int ret;
  ret = print_birdsong_cmd_list(shell);
#if IS_ENABLED(CONFIG_BIRDSONG)
  shell_fprintf(shell, SHELL_NORMAL, "%stime to play together?%s\n",
                TERM_COLOR(207), TERM_CLR_STYLE);
  shell_set_root_cmd("birdsong");
#else
  shell_fprintf(shell, SHELL_NORMAL,
                "%stime to look at the Zephyr shell together?%s\n",
                TERM_COLOR(69), TERM_CLR_STYLE);
  shell_set_root_cmd(NULL);
#endif  // IS_ENABLED(CONFIG_BIRDSONG)
  return ret;
};

static int glow_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  int ret;
  ret = cq_glow_set(strtol(argv[1], NULL, 16));
  if (ret < 0) {
    shell_fprintf(shell, SHELL_NORMAL, "glow set command failed, err %d", ret);
  };
#else
  shell_fprintf(shell, SHELL_NORMAL, "\nwhere are the fireflies?\n");
#endif  // IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  return 0;
};
static int glow_fireflies_callback(const struct shell* shell, size_t argc,
                                   char** argv) {
#if IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  int ret;
  // note menu doesn't work, only for testing
  shell_fprintf(shell, SHELL_NORMAL,
                "%s 𜹶    %s🬦🬂🬢 🬖🬂🬓   %s𜹴   𜹶 %sfireflies ~ "
                "glowy "
                "rgb "
                "for "
                "birdsong! %s𜹩%s\n",
                TERM_COLOR(118), TERM_COLOR(93), TERM_COLOR(118),
                TERM_COLOR(207), TERM_COLOR(118), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%s       🬀🬉🬦🬀🬁%s\n", TERM_COLOR(93),
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s  🬦🬂🬋🬏  %s🬞🬋🬏%s  🬞🬋🬂🬓        %scontrol menu:%s\n",
                TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165),
                TERM_COLOR(51), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%s  ▌  🬁🬢 %s▌𜹓▐%s 🬖🬀  ▐%s\n",
                TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165),
                TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s  🬉🬏   🬈%s🬉🬭🬄%s🬅   🬞🬄        %sdance      %s~ light up the night "
      "sky!%s\n",
      TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165), TERM_COLOR(207),
      TERM_COLOR(221), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s   🬈🬭   %s🬘 🬣%s   🬭🬅 %s𜹙       %snext       %s~ "
                "next "
                "dance%s\n",
                TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165),
                TERM_COLOR(118), TERM_COLOR(207), TERM_COLOR(221),
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s 𜹩%s   🬂🬢🬏%s▌ ▐%s🬞🬖🬂           %sback       "
                "%s~ "
                "previous "
                "dance%s\n",
                TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(48),
                TERM_COLOR(165), TERM_COLOR(207), TERM_COLOR(221),
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s    🬖🬅🬀🬁%s🬣 🬘%s🬀🬁🬈🬢     %s𜹩    %sbri "
                "[val] "
                " "
                "%s~ "
                "set "
                "brightness%s\n",
                TERM_COLOR(165), TERM_COLOR(48), TERM_COLOR(165),
                TERM_COLOR(118), TERM_COLOR(207), TERM_COLOR(221),
                TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%s𜹶  %s🬔    %s🬁🬹🬀%s    🬧         %sdosado     %s~ "
                "swap "
                "control "
                "to/from app%s\n",
                TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(48),
                TERM_COLOR(165), TERM_COLOR(207), TERM_COLOR(221),
                TERM_CLR_STYLE);
  shell_fprintf(
      shell, SHELL_NORMAL,
      "%s  🬉🬏  🬭🬅 %s🬞%s 🬈🬭  🬞🬄        %sstats      %s~ fireflies status%s\n",
      TERM_COLOR(165), TERM_COLOR(118), TERM_COLOR(165), TERM_COLOR(207),
      TERM_COLOR(221), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL, "%s   🬁🬂🬂    %s🬇 🬞%s🬂🬂🬀%s𜹠 𜹔%s\n\n",
                TERM_COLOR(165), TERM_COLOR(118), TERM_COLOR(165),
                TERM_COLOR(118), TERM_CLR_STYLE);
  shell_fprintf(shell, SHELL_NORMAL,
                "%sbirdsong.club %s~~~ trans rights %sare %shuman rights! "
                "~~~%s\n",
                TERM_COLOR(49), TERM_COLOR(81), TERM_COLOR(255),
                TERM_COLOR(213), TERM_CLR_STYLE);
  ret = fireflies_test_sync();
  if (ret < 0) {
    shell_fprintf(shell, SHELL_NORMAL, "fireflies command failed, err %d", ret);
  };
#else
  shell_fprintf(shell, SHELL_NORMAL, "\nwhere are the fireflies?\n");
#endif  // IS_ENABLED(CONFIG_COQUETTE_GLOW_CMDS)
  return 0;
};

int poweroff_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  int ret;
  shell_fprintf(shell, SHELL_NORMAL, "\neepy time, nini 🥱\n");
  k_msleep(36);
  ret = set_birdsong_pwrmgmt_state(PWR_STATE_OFF);
  if (ret < 0) {
    shell_fprintf(shell, SHELL_NORMAL, "ahh, can't eepy, err %d\n", ret);
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  shell_fprintf(shell, SHELL_NORMAL,
                "\nimpossible! birdsong pwrmgmt disabled\n");
  return 0;
};

int reboop_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  int ret;
  shell_fprintf(shell, SHELL_NORMAL, "\n%srebooping you!%s 🥺\n",
                TERM_COLOR(141), TERM_CLR_STYLE);
  k_msleep(36);
  ret = set_birdsong_pwrmgmt_state(PWR_STATE_REBOOP);
  if (ret < 0) {
    shell_fprintf(shell, SHELL_NORMAL, "%sno reboop?, err %d%s\n",
                  TERM_COLOR(196), ret, TERM_CLR_STYLE);
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWRMGMT)
  shell_fprintf(shell, SHELL_NORMAL,
                "\nimpossible! birdsong pwrmgmt disabled\n");
  return 0;
};

int booploader_callback(const struct shell* shell, size_t argc, char** argv) {
#if IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
#if IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  int ret;
  shell_fprintf(shell, SHELL_NORMAL, "%s\nupgrade time??? 🥺🥺🥺%s\n",
                TERM_COLOR(203), TERM_CLR_STYLE);
  k_msleep(36);
  ret = set_birdsong_pwrmgmt_state(PWR_STATE_BOOPLOADER);
  if (ret < 0) {
    shell_fprintf(shell, SHELL_NORMAL, "no upgrade 😭, err %d\n", ret);
  };
  return 0;
#endif  // IS_ENABLED(CONFIG_RETENTION_BOOT_MODE)
  shell_fprintf(shell, SHELL_NORMAL, "\nretention boot mode isn't enabled\n");
  return 0;
#endif  // IS_ENABLED(CONFIG_BIRDSONG_PWR_MANAGED)
  shell_fprintf(shell, SHELL_NORMAL,
                "\n%simpossible! birdsong pwrmgmt disabled%s\n",
                TERM_COLOR(196), TERM_CLR_STYLE);
  return 0;
};

int pm_lock_callback(const struct shell* shell, size_t argc, char** argv) {
  static bool lock_state = false;
  if (lock_state == false) {
    pm_policy_state_all_lock_get();
    shell_fprintf(shell, SHELL_NORMAL, "pm policy state locked");
    lock_state = true;
    return 0;
  } else {
    pm_policy_state_all_lock_put();
    shell_fprintf(shell, SHELL_NORMAL, "pm policy state unlocked");
    lock_state = false;
    return 0;
  };
};

SHELL_STATIC_SUBCMD_SET_CREATE(
    birdsDev, SHELL_CMD(about, NULL, "about birdsong", rickroll),
    SHELL_CMD(status, NULL, "device status", birdsong_status_callback),
    SHELL_CMD_ARG(vcom, NULL, "set vcom interval", vcom_callback, 2, 0),
    SHELL_CMD_ARG(clkspd, NULL, "set hfclk speed", clock_speed_callback, 2, 0),
    SHELL_CMD_ARG(clktest, NULL, "clock test", clktest_callback, 2, 0),
    SHELL_CMD_ARG(glow, NULL, "glow at brightness setting", glow_callback, 2,
                  0),
    SHELL_CMD(fireflies, NULL, "fireflies sync animation",
              glow_fireflies_callback),
    SHELL_CMD(pwroff, NULL, "power off", poweroff_callback),
    SHELL_CMD(reboop, NULL, "reboop", reboop_callback),
    SHELL_CMD(booploader, NULL, "booploader", booploader_callback),
    SHELL_CMD(zephyr, NULL, "return to Zephyr shell", zephyr_shell_callback),
    SHELL_CMD(pm_lock, NULL, "lock/unlock PM states", pm_lock_callback),
    SHELL_CMD(home, NULL, "return to Zephyr shell",
              birdsong_app_shell_callback),
    SHELL_SUBCMD_SET_END);
SHELL_CMD_REGISTER(birdsong_ctrl, &birdsDev, "birdsong hardware devtools",
                   birdsong_devtools_shell_set);

SYS_INIT(birdsong_shell_init, APPLICATION, CONFIG_BIRDSONG_SHELL_INIT_PRI);

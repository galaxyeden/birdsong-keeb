/*
 * Copyright (c) 2025 eden ariel and ember ana
 *
 * SPDX-License-Identifier: EUPL-1.2
 */
// clang-format Language: C

/* device address */
#define LP5814_I2C_ADDR                      0x2c

/* register map */
#define LP5814_CHIP_EN                       0x00
#define LP5814_DEV_CONFIG0                   0x01
#define LP5814_DEV_CONFIG1                   0x02
#define LP5814_DEV_CONFIG2                   0x03
#define LP5814_DEV_CONFIG3                   0x04
#define LP5814_DEV_CONFIG4                   0x05
#define LP5814_ENGINE_CONFIG0                0x06
#define LP5814_ENGINE_CONFIG1                0x07
#define LP5814_ENGINE_CONFIG2                0x08
#define LP5814_ENGINE_CONFIG3                0x09
#define LP5814_ENGINE_CONFIG4                0x0A
#define LP5814_ENGINE_CONFIG5                0x0B
#define LP5814_ENGINE_CONFIG6                0x0C
#define LP5814_SHUTDOWN_CMD                  0x0D
#define LP5814_RESET_CMD                     0x0E
#define LP5814_UPDATE_CMD                    0x0F
#define LP5814_START_CMD                     0x10
#define LP5814_STOP_CMD                      0x11
#define LP5814_PAUSE_CONTINUE                0x12
#define LP5814_FLAG_CLR                      0x13
#define LP5814_OUT0_DC                       0x14
#define LP5814_OUT1_DC                       0x15
#define LP5814_OUT2_DC                       0x16
#define LP5814_OUT3_DC                       0x17
#define LP5814_OUT0_MANUAL_PWM               0x18
#define LP5814_OUT1_MANUAL_PWM               0x19
#define LP5814_OUT2_MANUAL_PWM               0x1a
#define LP5814_OUT3_MANUAL_PWM               0x1b
#define LP5814_PATTERN0_PAUSE_TIME           0x1c
#define LP5814_PATTERN0_REPEAT_TIME          0x1d
#define LP5814_PATTERN0_PWM0                 0x1e
#define LP5814_PATTERN0_PWM1                 0x1f
#define LP5814_PATTERN0_PWM2                 0x20
#define LP5814_PATTERN0_PWM3                 0x21
#define LP5814_PATTERN0_PWM4                 0x22
#define LP5814_PATTERN0_SLOPER_TIME1         0x23
#define LP5814_PATTERN0_SLOPER_TIME2         0x24
#define LP5814_PATTERN1_PAUSE_TIME           0x25
#define LP5814_PATTERN1_REPEAT_TIME          0x26
#define LP5814_PATTERN1_PWM0                 0x27
#define LP5814_PATTERN1_PWM1                 0x28
#define LP5814_PATTERN1_PWM2                 0x29
#define LP5814_PATTERN1_PWM3                 0x2a
#define LP5814_PATTERN1_PWM4                 0x2b
#define LP5814_PATTERN1_SLOPER_TIME1         0x2c
#define LP5814_PATTERN1_SLOPER_TIME2         0x2d
#define LP5814_PATTERN2_PAUSE_TIME           0x2e
#define LP5814_PATTERN2_REPEAT_TIME          0x2f
#define LP5814_PATTERN2_PWM0                 0x30
#define LP5814_PATTERN2_PWM1                 0x31
#define LP5814_PATTERN2_PWM2                 0x32
#define LP5814_PATTERN2_PWM3                 0x33
#define LP5814_PATTERN2_PWM4                 0x34
#define LP5814_PATTERN2_SLOPER_TIME1         0x35
#define LP5814_PATTERN2_SLOPER_TIME2         0x36
#define LP5814_PATTERN3_PAUSE_TIME           0x37
#define LP5814_PATTERN3_REPEAT_TIME          0x38
#define LP5814_PATTERN3_PWM0                 0x39
#define LP5814_PATTERN3_PWM1                 0x3a
#define LP5814_PATTERN3_PWM2                 0x3b
#define LP5814_PATTERN3_PWM3                 0x3c
#define LP5814_PATTERN3_PWM4                 0x3d
#define LP5814_PATTERN3_SLOPER_TIME1         0x3e
#define LP5814_PATTERN3_SLOPER_TIME2         0x3f
#define LP5814_FLAG                          0x40

/* commands */
#define LP5814_RESET_VAL                     0xCC
#define LP5814_CLEAR_FLAGS                   0x03
#define LP5814_SHUTDOWN_VAL                  0x33
#define LP5814_UPDATE_VAL                    0x55
#define LP5814_START_VAL                     0xFF
#define LP5814_STOP_VAL                      0xAA

/* bit masks */
#define LP5814_DEV_CONFIG1_OUT_EN_MASK       GENMASK(3, 0)
#define LP5814_DEV_CONFIG2_FADE_TIME_MASK    GENMASK(7, 4)
#define LP5814_DEV_CONFIG2_FADE_EN_MASK      GENMASK(3, 0)
#define LP5814_DEV_CONFIG3_EXP_PWM_MASK      GENMASK(7, 4)
#define LP5814_DEV_CONFIG3_ANIMATION_MASK    GENMASK(3, 0)
#define LP5814_DEV_CONFIG3_OUT3_ENG_MASK     GENMASK(7, 6)
#define LP5814_DEV_CONFIG3_OUT2_ENG_MASK     GENMASK(5, 4)
#define LP5814_DEV_CONFIG3_OUT1_ENG_MASK     GENMASK(3, 2)
#define LP5814_DEV_CONFIG3_OUT0_ENG_MASK     GENMASK(1, 0)
#define LP5814_ENG_CONFIG0_ORDER3_MASK       GENMASK(7, 6)
#define LP5814_ENG_CONFIG0_ORDER2_MASK       GENMASK(5, 4)
#define LP5814_ENG_CONFIG0_ORDER1_MASK       GENMASK(3, 2)
#define LP5814_ENG_CONFIG0_ORDER0_MASK       GENMASK(1, 0)
#define LP5814_ENG_CONFIG1_ORDER3_MASK       GENMASK(7, 6)
#define LP5814_ENG_CONFIG1_ORDER2_MASK       GENMASK(5, 4)
#define LP5814_ENG_CONFIG1_ORDER1_MASK       GENMASK(3, 2)
#define LP5814_ENG_CONFIG1_ORDER0_MASK       GENMASK(1, 0)
#define LP5814_ENG_CONFIG2_ORDER3_MASK       GENMASK(7, 6)
#define LP5814_ENG_CONFIG2_ORDER2_MASK       GENMASK(5, 4)
#define LP5814_ENG_CONFIG2_ORDER1_MASK       GENMASK(3, 2)
#define LP5814_ENG_CONFIG2_ORDER0_MASK       GENMASK(1, 0)
#define LP5814_ENG_CONFIG3_ORDER3_MASK       GENMASK(7, 6)
#define LP5814_ENG_CONFIG3_ORDER2_MASK       GENMASK(5, 4)
#define LP5814_ENG_CONFIG3_ORDER1_MASK       GENMASK(3, 2)
#define LP5814_ENG_CONFIG3_ORDER0_MASK       GENMASK(1, 0)
#define LP5814_ENG_CONFIG4_E1O3_EN           BIT(7)
#define LP5814_ENG_CONFIG4_E1O2_EN           BIT(6)
#define LP5814_ENG_CONFIG4_E1O1_EN           BIT(5)
#define LP5814_ENG_CONFIG4_E1O0_EN           BIT(4)
#define LP5814_ENG_CONFIG4_E0O3_EN           BIT(3)
#define LP5814_ENG_CONFIG4_E0O2_EN           BIT(2)
#define LP5814_ENG_CONFIG4_E0O1_EN           BIT(1)
#define LP5814_ENG_CONFIG4_E0O0_EN           BIT(0)
#define LP5814_ENG_CONFIG5_E3O3_EN           BIT(7)
#define LP5814_ENG_CONFIG5_E3O2_EN           BIT(6)
#define LP5814_ENG_CONFIG5_E3O1_EN           BIT(5)
#define LP5814_ENG_CONFIG5_E3O0_EN           BIT(4)
#define LP5814_ENG_CONFIG5_E2O3_EN           BIT(3)
#define LP5814_ENG_CONFIG5_E2O2_EN           BIT(2)
#define LP5814_ENG_CONFIG5_E2O1_EN           BIT(1)
#define LP5814_ENG_CONFIG5_E2O0_EN           BIT(0)
#define LP5814_ENG_CONFIG6_ENGINE3_REPT_MASK GENMASK(7, 6)
#define LP5814_ENG_CONFIG6_ENGINE2_REPT_MASK GENMASK(5, 4)
#define LP5814_ENG_CONFIG6_ENGINE1_REPT_MASK GENMASK(3, 2)
#define LP5814_ENG_CONFIG6_ENGINE0_REPT_MASK GENMASK(1, 0)
#define LP5814_PAUSE_BIT                     BIT(0)
#define LP5814_TSD_CLR_BIT                   BIT(1)
#define LP5814_POR_CLR_BIT                   BIT(0)
#define LP5814_PATTERNX_PAUSE_T0_MASK        GENMASK(7, 4)
#define LP5814_PATTERNX_PAUSE_T1_MASK        GENMASK(3, 0)
#define LP5814_PATTERNX_REPEAT_MASK          GENMASK(3, 0)
#define LP5814_PATTERNX_SLOPER_T1_MASK       GENMASK(7, 4)
#define LP5814_PATTERNX_SLOPER_T0_MASK       GENMASK(3, 0)
#define LP5814_PATTERNX_SLOPER_T3_MASK       GENMASK(7, 4)
#define LP5814_PATTERNX_SLOPER_T2_MASK       GENMASK(3, 0)
#define LP5814_FLAG_OUT3_ENGINE_BUSY         BIT(6)
#define LP5814_FLAG_OUT2_ENGINE_BUSY         BIT(5)
#define LP5814_FLAG_OUT1_ENGINE_BUSY         BIT(4)
#define LP5814_FLAG_OUT0_ENGINE_BUSY         BIT(3)
#define LP5814_ENGINE_BUSY                   BIT(2)
#define LP5814_TSD                           BIT(1)
#define LP5814_POR                           BIT(0)

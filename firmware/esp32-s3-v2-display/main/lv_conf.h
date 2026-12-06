#ifndef LV_CONF_H
#define LV_CONF_H

#ifndef __ASSEMBLY__
#include <stdint.h>
#endif

/* ====================
   COLOR SETTINGS
 * ====================*/
#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0

/* ====================
   MEMORY SETTINGS
 * ====================*/
/* 1: Eigenen Allocator nutzen; 0: LVGL-eigenen Heap nutzen */
#define LV_MEM_CUSTOM 0
#if LV_MEM_CUSTOM == 0
    /* Bei großem PSRAM-Puffer ggf. anpassen */
    #define LV_MEM_SIZE (64U * 1024U)
#endif

/* ====================
   HAL SETTINGS
 * ====================*/
#define LV_TICK_CUSTOM 0

/* ====================
   FONT USAGE
 * ====================*/
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_24 1

#define LV_FONT_DEFAULT &lv_font_montserrat_16

/* ====================
   WIDGET USAGE
 * ====================*/
#define LV_USE_ARC        1
#define LV_USE_BAR        1
#define LV_USE_BTN        1
#define LV_USE_BTNMATRIX  1
#define LV_USE_CANVAS     1
#define LV_USE_CHECKBOX   1
#define LV_USE_DROPDOWN   1
#define LV_USE_IMG        1
#define LV_USE_LABEL      1
#define LV_USE_LINE       1
#define LV_USE_ROLLER     1
#define LV_USE_SLIDER     1
#define LV_USE_SWITCH     1
#define LV_USE_TEXTAREA   1
#define LV_USE_TABLE      1

/* ====================
   THEMES & LOGGING
 * ====================*/
#define LV_USE_THEME_DEFAULT 1
#if LV_USE_THEME_DEFAULT
    #define LV_THEME_DEFAULT_DARK 1
    #define LV_THEME_DEFAULT_GROW 0
    #define LV_THEME_DEFAULT_TRANSITION_TIME 80
#endif

#define LV_USE_LOG 1
#if LV_USE_LOG
    #define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
    #define LV_LOG_PRINTF 1
#endif

/* ====================
   COMPILER SETTINGS
 * ====================*/
#define LV_BIG_ENDIAN_SYSTEM 0
#define LV_ATTRIBUTE_TICK_INC
#define LV_ATTRIBUTE_TIMER_HANDLER
#define LV_ATTRIBUTE_FLUSH_READY
#define LV_USE_LARGE_COORD 0

#endif /* LV_CONF_H */
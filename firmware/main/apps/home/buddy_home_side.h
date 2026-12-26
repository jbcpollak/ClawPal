#pragma once
/* Home's left side when Cats is among its shortcuts: it turns between the clock, today's weather and
 * whose turn it is to feed the cats, with the mascot. Built for the wide 800 x 480 screen. */
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

void buddy_home_side_create(lv_obj_t *page);
void buddy_home_side_settings(bool on, bool weather);
/* Turns to the card a shortcut stands for; false when it has none, so its app opens instead. */
bool buddy_home_side_pick(const char *key);
void buddy_home_side_refresh(void);
void buddy_home_side_tick(void);
/* Whether the weather or the feeding covers Home's clock. */
bool buddy_home_side_covers(void);

/* Home's mascot at its full size (buddy_home.c); false when there was no memory for it. */
#define BUDDY_HOME_MASCOT_SIZE 288
bool buddy_home_mascot_image(lv_img_dsc_t *frame, uint8_t **pixels);
void buddy_home_mascot_draw(lv_obj_t *image, lv_img_dsc_t *frame, uint8_t *pixels, const lv_img_dsc_t *source);

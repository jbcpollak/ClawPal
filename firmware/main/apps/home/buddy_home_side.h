#pragma once
/* Home's left side when Cats is among its shortcuts: it takes turns through them, showing whose turn it
 * is to feed the cats, with the mascot, the next school lunch, today's weather and the clock. A bar on
 * the right edge runs down past the shortcuts as their turns pass. Built for the wide 800 x 480 screen. */
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

void buddy_home_side_create(lv_obj_t *page);
/* The shortcuts from the top: their apps' keys and where each starts, and where the last one ends. */
void buddy_home_side_settings(bool on, const char *const *keys, const int *tops, unsigned count, int bottom);
/* Turns to the card a shortcut stands for; false when it has none, so its app opens instead. */
bool buddy_home_side_pick(const char *key);
void buddy_home_side_refresh(void);
void buddy_home_side_tick(void);
/* Whether another card covers Home's clock. */
bool buddy_home_side_covers(void);

/* Home's mascot at its full size (buddy_home.c); false when there was no memory for it. */
#define BUDDY_HOME_MASCOT_SIZE 288
bool buddy_home_mascot_image(lv_img_dsc_t *frame, uint8_t **pixels);
void buddy_home_mascot_draw(lv_obj_t *image, lv_img_dsc_t *frame, uint8_t *pixels, const lv_img_dsc_t *source);

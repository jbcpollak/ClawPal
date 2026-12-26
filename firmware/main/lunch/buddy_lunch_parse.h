#pragma once
/* Reads MySchoolMenus' answers. Kept free of ESP-IDF, so the build host tests it. */
#include <stddef.h>
#include "buddy_lunch.h"

#define BUDDY_LUNCH_RESPONSE_CAPACITY (256 * 1024)

/* A district's schools; false when the answer is not such a list. */
bool buddy_lunch_parse_schools(const char *body, size_t length, buddy_lunch_school_t *schools, unsigned max, unsigned *count);
/* The school's lunch menu, and which of the two months (202701) it has published; 0 when it has none. */
bool buddy_lunch_parse_menus(const char *body, size_t length, const int32_t months[2], uint32_t *menu, bool published[2]);
/* Adds a month's school days to the menu, without what is served every day. */
bool buddy_lunch_parse_month(const char *body, size_t length, buddy_lunch_menu_t *menu);

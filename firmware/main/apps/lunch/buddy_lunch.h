#pragma once
/* The school's lunches: what the display keeps of them, and which one to show. The menus come from
 * MySchoolMenus (lunch/buddy_lunch_fetch.c) for the school chosen on the display. */
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define BUDDY_LUNCH_ITEMS 4u
#define BUDDY_LUNCH_TEXT_BYTES 80u
/* Two months of school days. */
#define BUDDY_LUNCH_DAYS 48u
#define BUDDY_LUNCH_SCHOOLS 64u
#define BUDDY_LUNCH_SCHOOL_BYTES 64u
/* From this hour on, tomorrow's lunch is the one to know. */
#define BUDDY_LUNCH_OVER_HOUR 14

typedef struct {
    int32_t date;   /* 20270105 */
    uint8_t count;
    bool off;       /* no school; items[0] says why */
    bool usual;     /* nothing but what is served every day */
    char items[BUDDY_LUNCH_ITEMS][BUDDY_LUNCH_TEXT_BYTES];
} buddy_lunch_day_t;

typedef struct {
    unsigned count;
    buddy_lunch_day_t days[BUDDY_LUNCH_DAYS]; /* by date */
} buddy_lunch_menu_t;

typedef struct { uint32_t id; char name[BUDDY_LUNCH_SCHOOL_BYTES]; } buddy_lunch_school_t;
/* The chosen school, and its district's number at myschoolmenus.com. */
typedef struct { uint32_t district; buddy_lunch_school_t school; } buddy_lunch_place_t;

typedef struct {
    const buddy_lunch_day_t *day; /* the next lunch, or NULL */
    int days_ahead;               /* 0 today, 1 tomorrow */
    const char *closed;           /* why there is none on the day asked about, or NULL */
} buddy_lunch_pick_t;

int32_t buddy_lunch_date(const struct tm *local);
/* Noon on that date, `days` later. */
struct tm buddy_lunch_day_tm(int32_t date, int days);
buddy_lunch_pick_t buddy_lunch_pick(const buddy_lunch_day_t *days, unsigned count, const struct tm *now);

/* ---- The menus and the chosen school (lunch/buddy_lunch_fetch.c) ---- */
/* NOT_FOUND: the service answered, but has no such district. FAILED: no usable answer. */
typedef enum { BUDDY_LUNCH_WAITING, BUDDY_LUNCH_READY, BUDDY_LUNCH_FAILED, BUDDY_LUNCH_NOT_FOUND } buddy_lunch_state_t;
/* False until a school is chosen. */
bool buddy_lunch_place(buddy_lunch_place_t *place);
bool buddy_lunch_choose(const buddy_lunch_place_t *place);
/* Looks up a district's schools; buddy_lunch_schools has them once it says READY. */
void buddy_lunch_find_schools(uint32_t district);
buddy_lunch_state_t buddy_lunch_schools(buddy_lunch_school_t *schools, unsigned max, unsigned *count);
/* Goes up whenever anything above or below may answer differently. */
uint32_t buddy_lunch_revision(void);
/* The days from `date` on; FAILED only while there is no menu at all. */
buddy_lunch_state_t buddy_lunch_days(int32_t date, buddy_lunch_day_t *days, unsigned max, unsigned *count);

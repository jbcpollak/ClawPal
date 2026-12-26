#pragma once
/* Who feeds the cats: four people, three feedings a day, and what has been done today. The turns
 * either repeat every week from a grid, or go round feeding by feeding without end (21 feedings a
 * week and four people, so each week starts one person on). Plain data and rules with no display or storage in them, so
 * tests/firmware_host/apps/cats.c checks them on a PC. settings/buddy_cats_store.c keeps the record on the display. */
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define BUDDY_CATS_PEOPLE 4
#define BUDDY_CATS_FEEDINGS 3 /* morning, afternoon, evening */
#define BUDDY_CATS_NAME_BYTES 16
#define BUDDY_CATS_NAME_CHARS 12
#define BUDDY_CATS_VERSION 1

typedef enum { BUDDY_CATS_WEEKLY, BUDDY_CATS_CONTINUOUS } buddy_cats_mode_t;

typedef struct {
    uint8_t version, mode;                /* buddy_cats_mode_t */
    uint8_t shift;                        /* continuous: moves whose turn it is, 0 to 3 */
    char names[BUDDY_CATS_PEOPLE][BUDDY_CATS_NAME_BYTES];
    uint8_t who[7][BUDDY_CATS_FEEDINGS]; /* weekly: a person per tm_wday (0 is Sunday) and feeding */
    int32_t day;                          /* the local date `fed_at` belongs to, as yyyymmdd */
    int16_t fed_at[BUDDY_CATS_FEEDINGS];  /* minute of that day, or -1 while not fed */
} buddy_cats_t;

/* Person 1 to 4, taking turns feeding by feeding from Sunday morning. */
void buddy_cats_defaults(buddy_cats_t *cats);
/* Whether a stored record can be used. */
bool buddy_cats_valid(const buddy_cats_t *cats);
/* The person whose turn a feeding is on that date, in the mode chosen. */
unsigned buddy_cats_person(const buddy_cats_t *cats, unsigned feeding, const struct tm *date);
/* The minute a feeding was done on `now`'s date, or -1. Yesterday's marks don't count. */
int buddy_cats_fed_at(const buddy_cats_t *cats, unsigned feeding, const struct tm *now);
/* Marks a feeding done now, or takes the mark back. */
void buddy_cats_toggle(buddy_cats_t *cats, unsigned feeding, const struct tm *now);
/* The feeding this part of the day calls for: morning from 6:00, afternoon from 12:00, evening from 16:00
 * to 20:00. A late evening feeding can still be marked until midnight; before 6:00 the morning's is early. */
#define BUDDY_CATS_MORNING_HOUR 6
#define BUDDY_CATS_AFTERNOON_HOUR 12
#define BUDDY_CATS_EVENING_HOUR 16
unsigned buddy_cats_now(const struct tm *now);
/* Whose turn comes after this time of day's feeding, done or not; in the evening, tomorrow morning's. */
unsigned buddy_cats_up_next(const buddy_cats_t *cats, const struct tm *now);
/* Gives a feeding to the next person: that weekday's alone, or in continuous mode by moving every turn. */
void buddy_cats_rotate(buddy_cats_t *cats, unsigned weekday, unsigned feeding);
/* Names from a comma-separated list, in turn order (the setup script writes one); extra ones are ignored. */
void buddy_cats_name_list(buddy_cats_t *cats, const char *list);
/* Renames a person, trimming spaces; false (and unchanged) for an empty or too long name. */
bool buddy_cats_rename(buddy_cats_t *cats, unsigned person, const char *name);

/* The saved record (settings/buddy_cats_store.c); false when there is none or it can't be written. */
bool buddy_cats_load(buddy_cats_t *cats);
bool buddy_cats_save(const buddy_cats_t *cats);

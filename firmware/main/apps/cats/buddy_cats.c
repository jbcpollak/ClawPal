#include "buddy_cats.h"
#include <stdio.h>
#include <string.h>

static int32_t date_of(const struct tm *now)
{
    return (now->tm_year + 1900) * 10000 + (now->tm_mon + 1) * 100 + now->tm_mday;
}

/* Days since 1970-01-01 on the calendar, so daylight saving never skips or repeats a turn. */
static int32_t day_number(const struct tm *date)
{
    int32_t y = date->tm_year + 1900, m = date->tm_mon + 1;
    if (m <= 2) { --y; m += 12; }
    return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + date->tm_mday - 719469;
}

unsigned buddy_cats_person(const buddy_cats_t *cats, unsigned feeding, const struct tm *date)
{
    if (feeding >= BUDDY_CATS_FEEDINGS || date->tm_wday < 0 || date->tm_wday > 6) return 0;
    if (cats->mode == BUDDY_CATS_CONTINUOUS)
        return (unsigned)(day_number(date) * BUDDY_CATS_FEEDINGS + (int32_t)feeding + cats->shift) % BUDDY_CATS_PEOPLE;
    return cats->who[date->tm_wday][feeding];
}

void buddy_cats_defaults(buddy_cats_t *cats)
{
    memset(cats, 0, sizeof(*cats));
    cats->version = BUDDY_CATS_VERSION;
    for (unsigned i = 0; i < BUDDY_CATS_PEOPLE; ++i) snprintf(cats->names[i], sizeof(cats->names[i]), "Person %u", i + 1);
    for (unsigned day = 0; day < 7; ++day)
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i)
            cats->who[day][i] = (uint8_t)((day * BUDDY_CATS_FEEDINGS + i) % BUDDY_CATS_PEOPLE);
    for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) cats->fed_at[i] = -1;
}

bool buddy_cats_valid(const buddy_cats_t *cats)
{
    if (cats->version != BUDDY_CATS_VERSION || cats->mode > BUDDY_CATS_CONTINUOUS || cats->shift >= BUDDY_CATS_PEOPLE) return false;
    for (unsigned i = 0; i < BUDDY_CATS_PEOPLE; ++i)
        if (!cats->names[i][0] || !memchr(cats->names[i], '\0', sizeof(cats->names[i]))) return false;
    for (unsigned day = 0; day < 7; ++day)
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i)
            if (cats->who[day][i] >= BUDDY_CATS_PEOPLE) return false;
    for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i)
        if (cats->fed_at[i] < -1 || cats->fed_at[i] >= 24 * 60) return false;
    return true;
}

int buddy_cats_fed_at(const buddy_cats_t *cats, unsigned feeding, const struct tm *now)
{
    return feeding < BUDDY_CATS_FEEDINGS && cats->day == date_of(now) ? cats->fed_at[feeding] : -1;
}

void buddy_cats_toggle(buddy_cats_t *cats, unsigned feeding, const struct tm *now)
{
    if (feeding >= BUDDY_CATS_FEEDINGS) return;
    if (cats->day != date_of(now)) {
        cats->day = date_of(now);
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) cats->fed_at[i] = -1;
    }
    cats->fed_at[feeding] = cats->fed_at[feeding] < 0 ? (int16_t)(now->tm_hour * 60 + now->tm_min) : -1;
}

unsigned buddy_cats_now(const struct tm *now)
{
    return now->tm_hour < BUDDY_CATS_AFTERNOON_HOUR ? 0 : now->tm_hour < BUDDY_CATS_EVENING_HOUR ? 1 : 2;
}

unsigned buddy_cats_up_next(const buddy_cats_t *cats, const struct tm *now)
{
    unsigned next = buddy_cats_now(now) + 1;
    if (next < BUDDY_CATS_FEEDINGS) return buddy_cats_person(cats, next, now);
    struct tm tomorrow = *now;
    tomorrow.tm_mday += 1; tomorrow.tm_hour = 12; tomorrow.tm_isdst = -1;
    mktime(&tomorrow);
    return buddy_cats_person(cats, 0, &tomorrow);
}

void buddy_cats_rotate(buddy_cats_t *cats, unsigned weekday, unsigned feeding)
{
    if (weekday >= 7 || feeding >= BUDDY_CATS_FEEDINGS) return;
    if (cats->mode == BUDDY_CATS_CONTINUOUS) cats->shift = (uint8_t)((cats->shift + 1) % BUDDY_CATS_PEOPLE);
    else cats->who[weekday][feeding] = (uint8_t)((cats->who[weekday][feeding] + 1) % BUDDY_CATS_PEOPLE);
}

bool buddy_cats_rename(buddy_cats_t *cats, unsigned person, const char *name)
{
    if (person >= BUDDY_CATS_PEOPLE || !name) return false;
    while (*name == ' ') ++name;
    size_t length = strlen(name);
    while (length && name[length - 1] == ' ') --length;
    if (!length || length >= BUDDY_CATS_NAME_BYTES) return false;
    memset(cats->names[person], 0, sizeof(cats->names[person]));
    memcpy(cats->names[person], name, length);
    return true;
}

void buddy_cats_name_list(buddy_cats_t *cats, const char *list)
{
    for (unsigned i = 0; i < BUDDY_CATS_PEOPLE && list; ++i) {
        char name[BUDDY_CATS_NAME_BYTES * 2];
        const char *end = strchr(list, ',');
        size_t length = end ? (size_t)(end - list) : strlen(list);
        if (length < sizeof(name)) {
            memcpy(name, list, length);
            name[length] = '\0';
            buddy_cats_rename(cats, i, name);
        }
        list = end ? end + 1 : NULL;
    }
}

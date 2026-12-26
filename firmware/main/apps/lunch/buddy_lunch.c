#include "buddy_lunch.h"
#include <stddef.h>

int32_t buddy_lunch_date(const struct tm *local) { return (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday; }

struct tm buddy_lunch_day_tm(int32_t date, int days)
{
    struct tm day = {.tm_year = date / 10000 - 1900, .tm_mon = date / 100 % 100 - 1, .tm_mday = date % 100 + days, .tm_hour = 12, .tm_isdst = -1};
    mktime(&day);
    return day;
}

buddy_lunch_pick_t buddy_lunch_pick(const buddy_lunch_day_t *days, unsigned count, const struct tm *now)
{
    buddy_lunch_pick_t pick = {0};
    const int32_t today = buddy_lunch_date(now);
    int32_t wanted = today;
    if (now->tm_hour >= BUDDY_LUNCH_OVER_HOUR) {
        struct tm tomorrow = buddy_lunch_day_tm(today, 1);
        wanted = buddy_lunch_date(&tomorrow);
    }
    for (unsigned i = 0; i < count && !pick.day; ++i) {
        if (days[i].date < wanted) continue;
        if (days[i].off) { if (days[i].date == wanted) pick.closed = days[i].items[0]; }
        else if (days[i].count) pick.day = &days[i];
    }
    if (pick.day) {
        struct tm from = buddy_lunch_day_tm(today, 0), to = buddy_lunch_day_tm(pick.day->date, 0);
        /* Half a day over, so a clock change between them does not lose one. */
        pick.days_ahead = (int)((mktime(&to) - mktime(&from) + 43200) / 86400);
    }
    return pick;
}

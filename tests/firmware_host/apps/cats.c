/* Whose turn it is to feed the cats, and today's marks (apps/cats/buddy_cats.c). */
#include "buddy_cats.h"

static struct tm cats_date(int year, int month, int day, int hour, int minute)
{
    struct tm date = {.tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day, .tm_hour = hour, .tm_min = minute, .tm_isdst = -1};
    mktime(&date);
    return date;
}

static void cats_checks(void)
{
    buddy_cats_t cats;
    buddy_cats_defaults(&cats);
    check(buddy_cats_valid(&cats) && strcmp(cats.names[3], "Person 4") == 0, "cats: defaults");

    struct tm now = cats_date(2026, 10, 12, 7, 10); /* a Monday */
    check(now.tm_wday == 1 && buddy_cats_fed_at(&cats, 0, &now) == -1, "cats: nothing fed yet");
    buddy_cats_toggle(&cats, 0, &now);
    check(buddy_cats_fed_at(&cats, 0, &now) == 430, "cats: a tap marks the feeding");
    buddy_cats_toggle(&cats, 0, &now);
    check(buddy_cats_fed_at(&cats, 0, &now) == -1, "cats: another tap undoes it");
    for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) buddy_cats_toggle(&cats, i, &now);
    check(buddy_cats_fed_at(&cats, 0, &now) >= 0 && buddy_cats_fed_at(&cats, 1, &now) >= 0 && buddy_cats_fed_at(&cats, 2, &now) >= 0, "cats: all fed");
    struct tm next = cats_date(2026, 10, 13, 0, 0);
    check(buddy_cats_fed_at(&cats, 0, &next) == -1, "cats: midnight starts afresh");
    buddy_cats_toggle(&cats, 1, &next);
    check(buddy_cats_fed_at(&cats, 0, &next) == -1 && buddy_cats_fed_at(&cats, 1, &next) == 0 && buddy_cats_valid(&cats), "cats: old marks go");

    struct tm noon = cats_date(2026, 10, 13, 12, 0), four = cats_date(2026, 10, 13, 16, 0), before_four = cats_date(2026, 10, 13, 15, 59), late = cats_date(2026, 10, 13, 23, 59);
    check(buddy_cats_now(&next) == 0 && buddy_cats_now(&now) == 0 && buddy_cats_now(&noon) == 1 && buddy_cats_now(&before_four) == 1 && buddy_cats_now(&four) == 2 && buddy_cats_now(&late) == 2, "cats: the feeding for the time of day");

    /* Monday the 12th's turns are 3, 0, 1 and Tuesday's start with 2. */
    buddy_cats_t turns_of; buddy_cats_defaults(&turns_of);
    struct tm evening = cats_date(2026, 10, 12, 18, 0);
    check(buddy_cats_up_next(&turns_of, &now) == 0 && buddy_cats_up_next(&turns_of, &evening) == 2, "cats: up next follows this time of day, then tomorrow morning");
    buddy_cats_toggle(&turns_of, 0, &now); buddy_cats_toggle(&turns_of, 2, &evening);
    check(buddy_cats_up_next(&turns_of, &now) == 0 && buddy_cats_up_next(&turns_of, &evening) == 2, "cats: marking a feeding leaves up next alone");

    /* Weekly: one cell changes, and the same weekday repeats. */
    struct tm week = cats_date(2026, 10, 19, 12, 0);
    unsigned before = buddy_cats_person(&cats, 0, &now), other = buddy_cats_person(&cats, 1, &now);
    buddy_cats_rotate(&cats, 1, 0);
    check(buddy_cats_person(&cats, 0, &now) == (before + 1) % 4 && buddy_cats_person(&cats, 1, &now) == other, "cats: weekly edits one feeding");
    check(buddy_cats_person(&cats, 0, &week) == buddy_cats_person(&cats, 0, &now), "cats: weekly repeats");

    /* Continuous: always the next person, over months, leap days and years, and fair over four weeks. */
    cats.mode = BUDDY_CATS_CONTINUOUS;
    struct tm date = cats_date(2027, 12, 20, 12, 0);
    unsigned last = (buddy_cats_person(&cats, 0, &date) + 3) % 4, turns[4] = {0};
    bool in_turn = true;
    for (unsigned day = 0; day < 28 * 4; ++day) {
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) {
            unsigned person = buddy_cats_person(&cats, i, &date);
            in_turn = in_turn && person == (last + 1) % 4;
            last = person;
            if (day < 28) ++turns[person];
        }
        date.tm_mday += 1; date.tm_hour = 12; date.tm_isdst = -1;
        mktime(&date);
    }
    check(in_turn && turns[0] == 21 && turns[1] == 21 && turns[2] == 21 && turns[3] == 21, "cats: continuous takes turns fairly");
    before = buddy_cats_person(&cats, 2, &now);
    buddy_cats_rotate(&cats, 5, 1);
    check(buddy_cats_person(&cats, 2, &now) == (before + 1) % 4, "cats: continuous edits move every turn");

    check(buddy_cats_rename(&cats, 0, "  Ada ") && strcmp(cats.names[0], "Ada") == 0, "cats: names are trimmed");
    check(!buddy_cats_rename(&cats, 0, "   ") && !buddy_cats_rename(&cats, 0, "A name far too long to keep") && strcmp(cats.names[0], "Ada") == 0, "cats: bad names are refused");
    buddy_cats_name_list(&cats, "Bo, Cy,,Di,Extra");
    check(!strcmp(cats.names[0], "Bo") && !strcmp(cats.names[1], "Cy") && !strcmp(cats.names[3], "Di"), "cats: a list of names");

    buddy_cats_t bad = cats;
    bad.who[6][2] = 4; check(!buddy_cats_valid(&bad), "cats: unknown person refused");
    bad = cats; memset(bad.names[2], 'x', sizeof(bad.names[2])); check(!buddy_cats_valid(&bad), "cats: unterminated name refused");
    bad = cats; bad.fed_at[0] = 1440; check(!buddy_cats_valid(&bad), "cats: impossible time refused");
    bad = cats; bad.version = 9; check(!buddy_cats_valid(&bad), "cats: other versions refused");
}

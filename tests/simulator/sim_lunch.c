/* A stand-in for the lunch menus' fetcher (firmware/main/lunch/buddy_lunch_fetch.c): an invented district
 * whose school serves from the first day asked about on. */
#include "buddy_lunch.h"
#include "sim_scene.h"
#include <stdio.h>
#include <string.h>

static buddy_lunch_place_t saved;
static uint32_t revision, asked;
static int32_t first;
static bool failed;

void sim_lunch(bool available) { failed = !available; ++revision; }
bool buddy_lunch_place(buddy_lunch_place_t *place) { *place = saved; return saved.school.id != 0; }
bool buddy_lunch_choose(const buddy_lunch_place_t *place) { saved = *place; ++revision; return true; }
void buddy_lunch_find_schools(uint32_t district) { asked = district; ++revision; }
uint32_t buddy_lunch_revision(void) { return revision; }

buddy_lunch_state_t buddy_lunch_schools(buddy_lunch_school_t *schools, unsigned max, unsigned *count)
{
    static const char *const names[] = {"Harbor Lane School", "Maple Hill Lower School", "Maple Hill Upper School", "North Field School",
        "Orchard Street School", "Riverbend Middle School", "Stone Bridge High School", "Sunny Slope Preschool", "West Pond School"};
    *count = 0;
    if (!asked) return BUDDY_LUNCH_WAITING;
    if (failed) return BUDDY_LUNCH_FAILED;
    if (asked != 42) return BUDDY_LUNCH_NOT_FOUND;
    for (unsigned i = 0; i < 9 && i < max; ++i, ++*count) {
        schools[i].id = i + 1;
        snprintf(schools[i].name, sizeof(schools[i].name), "%s", names[i]);
    }
    return BUDDY_LUNCH_READY;
}

buddy_lunch_state_t buddy_lunch_days(int32_t date, buddy_lunch_day_t *days, unsigned max, unsigned *count)
{
    static const struct { int day; bool off, usual; const char *items[BUDDY_LUNCH_ITEMS]; } menu[] = {
        {0, false, false, {"Hamburger", "Veggie Burger", "Cheeseburger"}},
        {1, false, false, {"Sunbutter & Grape Jelly Sandwich, Cucumbers, and Apple PowerPak"}},
        {2, false, true, {"Grilled Cheese", "Four Cheese Pizza", "Chicken Caesar Salad", "Vegetable and Chickpea Salad"}},
        {3, true, false, {"No School - Winter Break"}}, {4, true, false, {"No School - Winter Break"}},
        {12, false, false, {"Cinnamon Glazed French Toast Sticks"}}, {13, false, false, {"Macaroni & Cheese"}}};
    *count = 0;
    if (failed) return BUDDY_LUNCH_FAILED;
    if (!first) first = date;
    for (unsigned i = 0; i < sizeof(menu) / sizeof(menu[0]) && *count < max; ++i) {
        struct tm when = buddy_lunch_day_tm(first, menu[i].day);
        buddy_lunch_day_t *day = &days[*count];
        memset(day, 0, sizeof(*day));
        day->date = buddy_lunch_date(&when);
        if (day->date < date) continue;
        day->off = menu[i].off; day->usual = menu[i].usual;
        while (day->count < BUDDY_LUNCH_ITEMS && menu[i].items[day->count]) { strcpy(day->items[day->count], menu[i].items[day->count]); ++day->count; }
        ++*count;
    }
    return BUDDY_LUNCH_READY;
}

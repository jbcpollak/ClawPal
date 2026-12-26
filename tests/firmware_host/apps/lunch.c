/* The school's lunches: MySchoolMenus' answers (lunch/buddy_lunch_parse.c) and which day to show. */
#include "buddy_lunch_parse.h"

/* A day as the service sends it: its menu is JSON inside a string. */
static void lunch_day(char *out, size_t size, const char *date, const char *special, bool off)
{
    size_t used = strlen(out);
    snprintf(out + used, size - used, "%s{\"id\":7,\"day\":\"%s\",\"setting\":\"{\\\"current_display\\\":[", used > 9 ? "," : "", date);
    if (!off) {
        static const char *const lines[][2] = {{"category", "Lunch Entree"}, {"recipe", "Grilled Cheese"}, {"recipe", "Pizza"}, {"recipe", NULL}, {"category", "Fruit"}, {"recipe", "Apple"}};
        for (unsigned i = 0, any = 0; i < 6; ++i) {
            const char *name = lines[i][1] ? lines[i][1] : special;
            if (!name) continue;
            used = strlen(out);
            snprintf(out + used, size - used, "%s{\\\"name\\\":\\\"%s\\\",\\\"type\\\":\\\"%s\\\"}", any++ ? "," : "", name, lines[i][0]);
        }
    }
    used = strlen(out);
    snprintf(out + used, size - used, "],\\\"days_off\\\":%s}\",\"setting_original\":\"{\"}", off ? "{\\\"status\\\":1,\\\"description\\\":\\\"No School\\\"}" : "[]");
}

static void lunch_checks(void)
{
    static char body[8192];
    static buddy_lunch_menu_t menu;
    static buddy_lunch_school_t schools[3];
    unsigned count;
    const char *list = "{\"data\":[{\"id\":5,\"name\":\"North  School \"},{\"id\":0,\"name\":\"None\"},{\"id\":6,\"name\":\"Caf\\u00e9 \\ud83c\\udf55 School\"},{\"id\":8,\"name\":\"C\"},{\"id\":9,\"name\":\"D\"}]}";
    check(buddy_lunch_parse_schools(list, strlen(list), schools, 3, &count) && count == 3 && schools[0].id == 5 && !strcmp(schools[0].name, "North School") &&
          !strcmp(schools[1].name, "Caf\xc3\xa9 School"), "lunch: schools, without what the fonts cannot draw");
    check(!buddy_lunch_parse_schools("{\"message\":\"\"}", 14, schools, 3, &count) && !buddy_lunch_parse_schools(list, 40, schools, 3, &count) &&
          !buddy_lunch_parse_schools("", 0, schools, 3, &count), "lunch: other answers refused");

    const int32_t months[2] = {202612, 202701};
    uint32_t id;
    bool published[2];
    const char *menus = "{\"data\":[{\"id\":1,\"meal_type_id\":1,\"published_months\":[\"2026-12-01\",\"2027-01-01\"]},{\"id\":2,\"meal_type_id\":2,\"published_months\":[\"2026-05-01\"]},"
                        "{\"id\":3,\"meal_type_id\":2,\"published_months\":[\"2026-11-01\",\"2026-12-01\"]}]}";
    check(buddy_lunch_parse_menus(menus, strlen(menus), months, &id, published) && id == 3 && published[0] && !published[1], "lunch: this year's lunch, not breakfast");
    check(buddy_lunch_parse_menus("{\"data\":[]}", 11, months, &id, published) && id == 0, "lunch: a school without menus");

    strcpy(body, "{\"data\":[");
    lunch_day(body, sizeof(body), "2027-01-04", "French Toast", false);
    lunch_day(body, sizeof(body), "2027-01-05", "Mac \\\\\\\"n\\\\\\\" Cheese", false);
    lunch_day(body, sizeof(body), "2027-01-08", NULL, false);
    lunch_day(body, sizeof(body), "2027-01-11", "Dumplings", false);
    lunch_day(body, sizeof(body), "2027-01-01", NULL, true);
    strcat(body, "]}");
    memset(&menu, 0, sizeof(menu));
    check(buddy_lunch_parse_month(body, strlen(body), &menu) && menu.count == 5 && menu.days[0].date == 20270101, "lunch: a month, in order");
    check(menu.days[0].off && !strcmp(menu.days[0].items[0], "No School"), "lunch: a day off and why");
    check(menu.days[1].count == 1 && !menu.days[1].usual && !strcmp(menu.days[1].items[0], "French Toast"), "lunch: everyday dishes left out");
    check(!strcmp(menu.days[2].items[0], "Mac \"n\" Cheese"), "lunch: quotes inside a dish");
    check(menu.days[3].usual && menu.days[3].count == 2 && !strcmp(menu.days[3].items[1], "Pizza"), "lunch: only everyday dishes that day");
    check(buddy_lunch_parse_month(body, strlen(body), &menu) && menu.count == 5, "lunch: a month read again");
    bool whole = false;
    for (size_t cut = 0; cut + 2 < strlen(body); ++cut) {
        char *copy = malloc(cut + 1); memcpy(copy, body, cut);
        static buddy_lunch_menu_t partial; memset(&partial, 0, sizeof(partial));
        whole = whole || buddy_lunch_parse_month(copy, cut, &partial);
        free(copy);
    }
    check(!whole, "lunch: cut short anywhere, refused");
    char deep[200] = "{\"data\":["; memset(deep + 9, '[', 100); 
    check(!buddy_lunch_parse_month(deep, 109, &menu), "lunch: deep nesting refused");

    struct tm now = {.tm_year = 127, .tm_mon = 0, .tm_mday = 4, .tm_hour = 13, .tm_min = 59, .tm_isdst = -1};
    buddy_lunch_pick_t pick = buddy_lunch_pick(menu.days, menu.count, &now);
    check(pick.day == &menu.days[1] && pick.days_ahead == 0 && !pick.closed, "lunch: today's until two");
    now.tm_hour = 14; pick = buddy_lunch_pick(menu.days, menu.count, &now);
    check(pick.day == &menu.days[2] && pick.days_ahead == 1, "lunch: then tomorrow's");
    now.tm_mday = 8; pick = buddy_lunch_pick(menu.days, menu.count, &now);
    check(pick.day == &menu.days[4] && pick.days_ahead == 3, "lunch: over the weekend");
    now.tm_mday = 1; now.tm_hour = 9; pick = buddy_lunch_pick(menu.days, menu.count, &now);
    check(pick.day == &menu.days[1] && pick.days_ahead == 3 && pick.closed && !strcmp(pick.closed, "No School"), "lunch: a holiday says why and what comes next");
    now.tm_mday = 31; pick = buddy_lunch_pick(menu.days, menu.count, &now);
    check(!pick.day, "lunch: past the last menu");
}

/* Home with Cats among its shortcuts: the left side takes turns through them as the bar on the right runs
 * down past each, a tap on the feeding feeds the cat, another only pets it, and Undo takes the mark back. */
#include "sim_scene.h"
#include "buddy_lunch.h"
#include "buddy_settings.h"
#include "buddy_theme_data.h"
#include <stdio.h>
#include <string.h>

/* What is left of the bar on the right edge, and the shortcut's row a title belongs to. */
static lv_obj_t *bar(void)
{
    lv_obj_t *found = NULL;
    lv_obj_t *stack[512] = {lv_scr_act()};
    for (unsigned n = 1; n;) {
        lv_obj_t *obj = stack[--n];
        if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) continue;
        if (obj->coords.x1 == 786 && lv_obj_get_width(obj) == 4 && (!found || obj->coords.y1 >= found->coords.y1)) found = obj;
        for (uint32_t i = 0; i < lv_obj_get_child_cnt(obj) && n < 512; ++i) stack[n++] = lv_obj_get_child(obj, i);
    }
    return found;
}
static bool bar_at(int from, int to) { lv_obj_t *left = bar(); return left && left->coords.y1 >= from && left->coords.y1 <= to && left->coords.y2 == 411; }

int sim_scene_cats_home(void)
{
    static const char *const shortcuts[] = {"cats", "lunch", "weather", "clock"};
    static const buddy_lunch_place_t place = {42, {3, "Maple Hill Upper School"}};
    char thanks[64];
    sim_allow_mascot();
    buddy_lunch_choose(&place);
    if (!sim_open("home")) return 1;
    sim_set_home(shortcuts, 4);
    /* Four rows, 89 apart from 67, the last ending at 411: the bar starts full and each turn ends at the next row. */
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || !bar_at(67, 70) || sim_shows(BT(BT_TIMER))) return 2;
    sim_live(4900);
    if (!bar_at(107, 116)) return 26;
    sim_save("cats-home-bar");
    sim_live(4600);
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || !bar_at(147, 155)) return 27;
    sim_live(1000);
    if (!sim_shows(BT(BT_LUNCH_TODAY)) || !sim_shows_part("Cheeseburger") || sim_shows(BT(BT_CATS_HUNGRY)) || !bar_at(156, 164)) return 28;
    sim_save("cats-home-lunch");
    sim_live(10000);
    if (!sim_shows_part(BT(BT_PRECIPITATION)) || sim_shows(BT(BT_LUNCH_TODAY)) || !bar_at(245, 253)) return 4;
    sim_save("cats-home-weather");
    sim_live(10000);
    if (sim_shows_part(BT(BT_PRECIPITATION)) || sim_shows(BT(BT_CATS_HUNGRY)) || !bar_at(334, 342)) return 3;
    sim_save("cats-home-clock");
    sim_live(9000);
    if (!bar_at(400, 411)) return 29;
    sim_live(1000);
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || !sim_shows(BT(BT_CATS_MORNING)) || sim_shows(BT(BT_CATS_UNDO)) || !bar_at(67, 74)) return 5;
    if (!sim_shows("Up Next: Person 1")) return 25;
    sim_save("cats-home-due");
    sim_tap(BT(BT_CATS_HUNGRY));
    sim_live(700);
    snprintf(thanks, sizeof(thanks), BT(BT_CATS_THANKS), "Person 4");
    if (!sim_shows(thanks) || !sim_shows(BT(BT_CATS_UNDO))) return 6;
    if (!sim_shows("Up Next: Person 1")) return 24;
    sim_save("cats-home-thanks");
    /* A pat, not an undo. */
    sim_live(600);
    sim_tap(BT(BT_CATS_MORNING));
    sim_live(6500);
    if (sim_shows(thanks) || !sim_shows(BT(BT_CATS_UNDO)) || sim_shows(BT(BT_CATS_HUNGRY))) return 7;
    sim_save("cats-home-fed");
    sim_tap(BT(BT_CATS_UNDO));
    sim_live(1000);
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || sim_shows(BT(BT_CATS_UNDO))) return 8;
    /* 5:24: asleep, and a tap marks nothing. 15:59 and 16:00: the afternoon ends. */
    sim_shift_clock(-5 * 3600);
    if (!sim_shows_part("06:00") || sim_shows(BT(BT_CATS_HUNGRY))) return 16;
    sim_save("cats-home-night");
    sim_tap(BT(BT_CATS_MORNING)); sim_live(1000);
    if (!sim_shows_part("06:00") || sim_shows(BT(BT_CATS_UNDO))) return 17;
    sim_shift_clock(10 * 3600);
    if (!sim_shows(BT(BT_CATS_AFTERNOON)) || !sim_shows(BT(BT_CATS_HUNGRY))) return 18;
    sim_shift_clock(3600);
    /* The card names this evening's person, the shortcut tomorrow morning's. */
    if (!sim_shows(BT(BT_CATS_EVENING)) || !sim_shows("Up Next: Person 3") || !sim_shows("Person 2")) return 19;
    sim_save("cats-home-evening");
    sim_shift_clock(-6 * 3600);
    /* The shortcuts only turn to their cards, and so does a tap on a card: neither opens an app. */
    sim_tap(BT(BT_WEATHER)); sim_live(300);
    if (!sim_shows_part(BT(BT_PRECIPITATION)) || sim_shows(BT(BT_CATS_HUNGRY)) || !bar_at(245, 248) || buddy_ui_get_state().active_app != BUDDY_APP_HOME) return 22;
    /* A touched card stays twice as long, and the bar with it. */
    sim_live(9700);
    if (!sim_shows_part(BT(BT_PRECIPITATION)) || !bar_at(285, 294)) return 9;
    sim_tap("Warsaw"); sim_live(300);
    if (sim_shows_part(BT(BT_PRECIPITATION)) || !bar_at(334, 337) || buddy_ui_get_state().active_app != BUDDY_APP_HOME) return 15;
    sim_tap(BT(BT_APP_CATS_NAME)); sim_live(900);
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || buddy_ui_get_state().active_app != BUDDY_APP_HOME) return 21;
    sim_tap(BT(BT_APP_LUNCH_NAME)); sim_live(300);
    if (!sim_shows(BT(BT_LUNCH_TODAY)) || buddy_ui_get_state().active_app != BUDDY_APP_HOME) return 20;
    /* From two o'clock, tomorrow's lunch; the next days bring a long name, everyday dishes and a holiday. */
    sim_shift_clock(4 * 3600);
    if (!sim_shows(BT(BT_LUNCH_TOMORROW)) || !sim_shows_part("Sunbutter")) return 30;
    sim_save("cats-home-lunch-tomorrow");
    sim_shift_clock(24 * 3600);
    if (!sim_shows(BT(BT_LUNCH_USUAL)) || !sim_shows_part("Four Cheese Pizza")) return 31;
    sim_save("cats-home-lunch-usual");
    sim_shift_clock(24 * 3600);
    if (!sim_shows("No School - Winter Break") || !sim_shows_part("French Toast")) return 32;
    sim_save("cats-home-lunch-holiday");
    sim_shift_clock(-52 * 3600);
    sim_lunch(false); sim_live(600);
    if (!sim_shows(BT(BT_LUNCH_UNAVAILABLE)) || sim_shows_part("Cheeseburger")) return 33;
    sim_lunch(true);
    sim_tap(BT(BT_WEATHER)); sim_live(300);
    sim_weather(false);
    if (!sim_shows(BT(BT_WEATHER_UNAVAILABLE)) || sim_shows_part(BT(BT_PRECIPITATION))) return 23;
    sim_save("cats-home-no-weather");
    sim_weather(true);
    sim_open_menu();
    if (!sim_shows(BT(BT_TIMER))) return 10;
    sim_save("cats-home-apps");

    /* The look is chosen on the display, and nothing else in the settings changes. */
    if (!sim_open("cats")) return 11;
    sim_save("cats-app");
    sim_tap_overlay(BT(BT_CATS_SCHEDULE)); sim_live(600);
    sim_save("cats-schedule");
    sim_tap(BT(BT_CATS_LOOK)); sim_live(600);
    if (!sim_shows(BT(BT_CATS_LOOK_HINT))) return 12;
    sim_save("cats-looks");
    buddy_settings_t before = buddy_settings_get();
    bool crab = before.theme == BUDDY_THEME_CRAB;
    sim_tap(BT(crab ? BT_CATS_LOOK_PLAIN : BT_CATS_LOOK_MASCOT)); sim_live(600);
    if (!sim_shows(BT(BT_CATS_LOOK_RESTARTING))) return 13;
    before.theme = crab ? BUDDY_THEME_STUDIO : BUDDY_THEME_CRAB;
    buddy_settings_t after = buddy_settings_get();
    if (memcmp(&before, &after, sizeof(before)) != 0) return 14;
    /* Bright all day; after sunset it dims, and the first tap only brightens it; at night it goes dark. */
    if (!sim_open("home")) return 34;
    sim_tap(BT(BT_APP_CATS_NAME));
    sim_dim_by_sun(false, false); sim_live(70000);
    if (buddy_ui_get_state().screen_dimmed || buddy_ui_get_state().screen_off) return 35;
    sim_dim_by_sun(true, false); sim_live(1000);
    if (!buddy_ui_get_state().screen_dimmed) return 36;
    sim_save("cats-home-evening-dim");
    bool lunch = sim_shows(BT(BT_LUNCH_TODAY)), hungry = sim_shows(BT(BT_CATS_HUNGRY));
    sim_touch(220, 220);
    if (buddy_ui_get_state().screen_dimmed || sim_shows(BT(BT_CATS_UNDO)) || lunch != sim_shows(BT(BT_LUNCH_TODAY)) || hungry != sim_shows(BT(BT_CATS_HUNGRY))) return 37;
    sim_live(55000);
    if (buddy_ui_get_state().screen_dimmed) return 38;
    sim_live(6000);
    if (!buddy_ui_get_state().screen_dimmed) return 39;
    sim_dim_by_sun(false, true); sim_live(1000);
    if (!buddy_ui_get_state().screen_off) return 40;
    sim_touch(220, 220);
    if (buddy_ui_get_state().screen_off) return 41;
    printf("PASS %dx480: Home's cards take turns with the bar; fed, petted and undone; look chosen\n", sim_width());
    return 0;
}

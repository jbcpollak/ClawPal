/* Home with Cats among its shortcuts: the left side turns from the clock to the weather to the feeding,
 * a tap there feeds the cat, another only pets it, and Undo takes the mark back. */
#include "sim_scene.h"
#include "buddy_settings.h"
#include "buddy_theme_data.h"
#include <stdio.h>
#include <string.h>

int sim_scene_cats_home(void)
{
    static const char *const shortcuts[] = {"cats", "weather", "clock"};
    char thanks[64];
    sim_allow_mascot();
    sim_set_home(shortcuts, 3);
    if (!sim_open("home")) return 1;
    if (sim_shows(BT(BT_CATS_HUNGRY)) || sim_shows("Warsaw")) return 2;
    if (!sim_shows(BT(BT_APP_CATS_NAME)) || sim_shows(BT(BT_TIMER))) return 3;
    sim_save("cats-home-clock");
    sim_live(9500);
    if (!sim_shows_part(BT(BT_PRECIPITATION))) return 4;
    sim_save("cats-home-weather");
    sim_live(10000);
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || !sim_shows(BT(BT_CATS_MORNING)) || sim_shows(BT(BT_CATS_UNDO))) return 5;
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
    /* Left alone it goes round again; the weather comes after the clock. */
    sim_live(20000);
    if (sim_shows(BT(BT_CATS_HUNGRY)) || sim_shows_part(BT(BT_PRECIPITATION))) return 9;
    sim_live(9500);
    /* The weather card opens the forecast; the shortcuts only turn to their cards. */
    sim_tap("Warsaw");
    sim_live(1400);
    if (buddy_ui_get_state().active_app != BUDDY_APP_WEATHER) return 15;
    if (!sim_open("home")) return 20;
    sim_tap(BT(BT_APP_CATS_NAME)); sim_live(900);
    if (!sim_shows(BT(BT_CATS_HUNGRY)) || buddy_ui_get_state().active_app != BUDDY_APP_HOME) return 21;
    sim_tap(BT(BT_WEATHER)); sim_live(300);
    if (!sim_shows_part(BT(BT_PRECIPITATION)) || sim_shows(BT(BT_CATS_HUNGRY)) || buddy_ui_get_state().active_app != BUDDY_APP_HOME) return 22;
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
    printf("PASS %dx480: Home turns between clock, weather and feeding; fed, petted and undone; look chosen\n", sim_width());
    return 0;
}

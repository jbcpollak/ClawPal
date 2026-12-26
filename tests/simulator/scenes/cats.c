/* The Cats app: marking a feeding and undoing it, both kinds of schedule, and renaming a person. */
#include "sim_scene.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *textarea(lv_obj_t *obj)
{
    if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return NULL;
    if (lv_obj_check_type(obj, &lv_textarea_class)) return obj;
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(obj); ++i) {
        lv_obj_t *found = textarea(lv_obj_get_child(obj, i));
        if (found) return found;
    }
    return NULL;
}

int sim_scene_cats(void)
{
    char text[96];
    if (!sim_open("cats")) return 1;
    if (!sim_shows(BT(BT_CATS_MORNING)) || sim_shows(BT(BT_CATS_TAP_TO_UNDO))) return 2;
    sim_save("cats-today");
    sim_tap(BT(BT_CATS_MORNING));
    sim_live(1000);
    if (!sim_shows(BT(BT_CATS_TAP_TO_UNDO))) return 3;
    sim_save("cats-fed");
    sim_tap(BT(BT_CATS_MORNING));
    sim_live(1000);
    if (sim_shows(BT(BT_CATS_TAP_TO_UNDO))) return 4;
    sim_tap(BT(BT_CATS_MORNING)); sim_live(200);
    sim_tap(BT(BT_CATS_AFTERNOON)); sim_live(200);
    sim_set_clock_24h(false);
    sim_live(1000);
    sim_save("cats-12h");
    sim_set_clock_24h(true);

    sim_tap_overlay(BT(BT_CATS_SCHEDULE));
    sim_live(600);
    if (!sim_shows(BT(BT_CATS_WEEKLY_HINT))) return 5;
    sim_save("cats-weekly");
    sim_tap("Person 2");  /* the names come first on the page */
    sim_live(600);
    snprintf(text, sizeof(text), BT(BT_CATS_RENAME), "Person 2");
    lv_obj_t *field = textarea(lv_scr_act());
    if (!sim_shows(text) || !field) return 6;
    lv_textarea_set_text(field, "Whiskerton W");
    sim_live(200);
    sim_save("cats-rename");
    sim_tap(BT(BT_CATS_SAVE));
    sim_live(600);
    if (!sim_shows("Whiskerton W") || sim_shows("Person 2")) return 7;
    sim_tap(BT(BT_CATS_CONTINUOUS));
    sim_live(400);
    if (!sim_shows(BT(BT_CATS_CONTINUOUS_HINT))) return 8;
    sim_save("cats-continuous");
    sim_tap_overlay(BT(BT_CATS_DONE));
    sim_live(600);
    if (!sim_shows(BT(BT_CATS_TAP_TO_UNDO))) return 9;
    sim_save("cats-after-edit");
    if (!sim_open("home")) return 10;
    sim_open_menu();
    sim_scroll();
    sim_live(600);
    if (!sim_shows(BT(BT_APP_CATS_SHORT))) return 11;
    sim_save("cats-apps-tile");
    printf("PASS %dx480: cats fed and undone, weekly and continuous schedules, renaming\n", sim_width());
    return 0;
}

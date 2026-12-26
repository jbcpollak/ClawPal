/* The Lunch Menu app against sim_lunch.c's invented district: a wrong and a right number, choosing the
 * school, which puts it on Home under Cat Schedule, and the days ahead. */
#include "sim_scene.h"
#include "buddy_lunch.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *find(lv_obj_t *obj, const lv_obj_class_t *cls)
{
    if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return NULL;
    if (lv_obj_check_type(obj, cls)) return obj;
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(obj); ++i) {
        lv_obj_t *found = find(lv_obj_get_child(obj, i), cls);
        if (found) return found;
    }
    return NULL;
}

/* Presses the keypad's keys by their places: 1 to 9, then backspace, 0 and OK. */
static void press(unsigned key)
{
    lv_obj_t *pad = find(lv_scr_act(), &lv_keyboard_class);
    lv_btnmatrix_set_selected_btn(pad, (uint16_t)key);
    lv_event_send(pad, LV_EVENT_VALUE_CHANGED, NULL);
    sim_live(100);
}

int sim_scene_lunch(void)
{
    static const char *const shortcuts[] = {"cats", "weather", "clock"};
    static const char *const with_lunch[] = {"cats", "lunch", "weather", "clock"};
    /* Home offers the choice before there is a school. */
    sim_allow_mascot();
    if (!sim_open("home")) return 11;
    sim_set_home(with_lunch, 4);
    sim_tap(BT(BT_APP_LUNCH_NAME)); sim_live(300);
    if (!sim_shows(BT(BT_LUNCH_TAP_TO_CHOOSE)) || !sim_shows(BT(BT_LUNCH_NO_SCHOOL))) return 12;
    sim_save("lunch-home-unset");
    sim_tap(BT(BT_LUNCH_TAP_TO_CHOOSE)); sim_live(1400);
    if (!find(lv_scr_act(), &lv_keyboard_class) || !sim_shows(BT(BT_WIFI_CANCEL))) return 13;
    sim_set_home(shortcuts, 3);
    if (!sim_open("home") || !sim_open("lunch")) return 1;
    if (!sim_shows(BT(BT_LUNCH_CHOOSE))) return 2;
    sim_save("lunch-no-school");
    sim_tap(BT(BT_LUNCH_CHOOSE)); sim_live(600);
    if (!find(lv_scr_act(), &lv_keyboard_class) || !sim_shows(BT(BT_WIFI_CANCEL))) return 3;
    press(3); press(4); press(9); /* 4, 5, backspace */
    if (strcmp(lv_textarea_get_text(find(lv_scr_act(), &lv_textarea_class)), "4")) return 4;
    sim_save("lunch-district");
    sim_tap(BT(BT_LUNCH_FIND)); sim_live(600);
    char text[96];
    snprintf(text, sizeof(text), BT(BT_LUNCH_NOT_FOUND), "4");
    if (!sim_shows(text)) return 5;
    sim_save("lunch-not-found");
    /* The button goes back to the number, which is still there. */
    sim_tap(BT(BT_LUNCH_CHANGE_NUMBER)); sim_live(600);
    press(1); press(11); /* 4, 2, OK */
    sim_live(600);
    if (!sim_shows("Maple Hill Upper School")) return 6;
    sim_save("lunch-schools");
    sim_tap("Maple Hill Upper School"); sim_live(1000);
    buddy_lunch_place_t place;
    if (!buddy_lunch_place(&place) || place.district != 42 || place.school.id != 3) return 7;
    if (!sim_shows(BT(BT_LUNCH_SCHOOL)) || !sim_shows_part("Cheeseburger") || !sim_shows("No School - Winter Break") || !sim_shows_part("French Toast")) return 8;
    sim_save("lunch-menu");
    buddy_settings_t settings = buddy_settings_get();
    if (settings.home_count != 4 || strcmp(settings.home_order[0], "cats") || strcmp(settings.home_order[1], "lunch") ||
        strcmp(settings.home_order[2], "weather") || strcmp(settings.home_order[3], "clock")) return 9;
    sim_lunch(false); sim_live(600);
    if (!sim_shows(BT(BT_LUNCH_UNAVAILABLE))) return 10;
    sim_save("lunch-unavailable");
    printf("PASS %dx480: lunch: school found by its district's number, menu shown and put on Home\n", sim_width());
    return 0;
}

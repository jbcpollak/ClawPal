/* Lunch Menu: the school's next lunches, fetched by the display itself, so it needs no PC. The footer's
 * School button finds the school: the district's number at myschoolmenus.com, then its name in a list.
 * Built for the wide 800 x 480 screen. */
#include "buddy_app.h"
#include "buddy_home.h"
#include "buddy_language_fonts.h"
#include "buddy_lunch.h"
#include "buddy_lunch_app.h"
#include "buddy_theme.h"
#include "buddy_ui_kit.h"
#include "buddy_wifi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APP_ID 14
#define C_TEXT   BUDDY_COLOR_TEXT
#define C_MUTED  BUDDY_COLOR_MUTED
#define C_ACCENT BUDDY_COLOR_ACCENT
#define ROWS 5
/* Far enough to see past the longest holidays. */
#define AHEAD 16
#define SCHOOL_H 52

typedef enum { VIEW_MENU, VIEW_DISTRICT, VIEW_SCHOOLS } view_t;

static struct {
    lv_obj_t *page;
    view_t view;
    uint32_t revision;
    bool shown;
    /* The menu */
    lv_obj_t *menu, *school, *lines[ROWS], *dates[ROWS], *dishes[ROWS], *note, *choose;
    /* The district's number, then its schools */
    lv_obj_t *district, *field, *keypad, *schools, *title, *list, *rows[BUDDY_LUNCH_SCHOOLS], *names[BUDDY_LUNCH_SCHOOLS], *schools_note, *again;
    buddy_lunch_school_t found[BUDDY_LUNCH_SCHOOLS];
    unsigned found_count;
    uint32_t number;
    /* Too large for the UI task's stack */
    buddy_lunch_day_t days[AHEAD];
} lu;

static bool local_now(struct tm *local)
{
    time_t now = (time_t)kit_wall_clock();
    if (!now) return false;
    localtime_r(&now, local);
    return true;
}

static void date_text(char *text, size_t size, int32_t date)
{
    struct tm day = buddy_lunch_day_tm(date, 0);
    buddy_date(text, size, &day, true);
}

/* Why there is no menu to show, or NULL when there may be one. */
static const char *missing(struct tm *now, buddy_lunch_day_t *days, unsigned *count)
{
    buddy_lunch_place_t place;
    *count = 0;
    if (!buddy_lunch_place(&place)) return BT(BT_LUNCH_NO_SCHOOL);
    if (!local_now(now)) return BT(BT_WAITING_FOR_TIME);
    buddy_lunch_state_t state = buddy_lunch_days(buddy_lunch_date(now), days, AHEAD, count);
    if (state == BUDDY_LUNCH_READY) return *count ? NULL : BT(BT_LUNCH_NONE);
    return BT(!buddy_wifi_connected() ? BT_WAITING_FOR_WI_FI : state == BUDDY_LUNCH_FAILED ? BT_LUNCH_UNAVAILABLE : BT_LUNCH_LOADING);
}

void buddy_lunch_card(buddy_lunch_card_t *card)
{
    struct tm now;
    unsigned count;
    memset(card, 0, sizeof(*card));
    snprintf(card->heading, sizeof(card->heading), "%s", BT(BT_APP_LUNCH_NAME));
    const char *why = missing(&now, lu.days, &count);
    buddy_lunch_place_t place;
    card->unset = !buddy_lunch_place(&place);
    if (why) { snprintf(card->note, sizeof(card->note), "%s", card->unset ? BT(BT_LUNCH_TAP_TO_CHOOSE) : why); return; }
    buddy_lunch_pick_t pick = buddy_lunch_pick(lu.days, count, &now);
    snprintf(card->note, sizeof(card->note), "%s", pick.closed ? pick.closed : !pick.day ? BT(BT_LUNCH_NONE) : pick.day->usual ? BT(BT_LUNCH_USUAL) : "");
    if (!pick.day) return;
    card->ready = true;
    if (pick.days_ahead < 2) snprintf(card->heading, sizeof(card->heading), "%s", BT(pick.days_ahead ? BT_LUNCH_TOMORROW : BT_LUNCH_TODAY));
    else {
        char date[64];
        date_text(date, sizeof(date), pick.day->date);
        snprintf(card->heading, sizeof(card->heading), BT(BT_LUNCH_ON), date);
    }
    for (unsigned i = 0; i < pick.day->count; ++i) {
        size_t used = strlen(card->items);
        snprintf(card->items + used, sizeof(card->items) - used, "%s%s", i ? "\n" : "", pick.day->items[i]);
    }
}

/* ---- The menu ---- */
static void refresh_menu(void)
{
    struct tm now;
    unsigned count, row = 0;
    char text[400];
    buddy_lunch_place_t place;
    bool chosen = buddy_lunch_place(&place);
    const char *why = missing(&now, lu.days, &count);
    kit_set_label(lu.school, chosen ? place.school.name : BT(BT_APP_LUNCH_NAME));
    /* Without a school the button says it all. */
    kit_set_label(lu.note, why && chosen ? why : "");
    kit_visible(lu.choose, !chosen);
    const buddy_lunch_day_t *last = NULL;
    for (unsigned i = 0; !why && i < count && row < ROWS; ++i) {
        const buddy_lunch_day_t *day = &lu.days[i];
        if (!day->count) continue;
        /* A holiday takes one row, however long. */
        bool again = last && last->off && day->off && !strcmp(last->items[0], day->items[0]);
        last = day;
        if (again) continue;
        date_text(text, sizeof(text), day->date);
        kit_set_label(lu.dates[row], text);
        text[0] = '\0';
        for (unsigned n = 0; n < day->count; ++n) {
            size_t used = strlen(text);
            snprintf(text + used, sizeof(text) - used, "%s%s", n ? "  \xc2\xb7  " : "", day->items[n]);
        }
        kit_set_label(lu.dishes[row], text);
        lv_obj_set_style_text_color(lu.dishes[row], kit_color(day->off || day->usual ? C_MUTED : C_TEXT), 0);
        lv_obj_set_style_text_color(lu.dates[row], kit_color(day->date == buddy_lunch_date(&now) ? C_ACCENT : C_MUTED), 0);
        ++row;
    }
    for (unsigned i = 0; i < ROWS; ++i) kit_visible(lu.lines[i], i < row);
}

/* ---- Choosing the school ---- */
static void school_clicked(lv_event_t *event);
static void refresh_schools(void)
{
    buddy_lunch_state_t state = buddy_lunch_schools(lu.found, BUDDY_LUNCH_SCHOOLS, &lu.found_count);
    for (unsigned i = 0; i < BUDDY_LUNCH_SCHOOLS; ++i) {
        bool shown = state == BUDDY_LUNCH_READY && i < lu.found_count;
        if (shown && !lu.rows[i]) {
            lv_obj_t *row = lu.rows[i] = kit_box(lu.list, 0, (int)i * SCHOOL_H, 744, SCHOOL_H - 4);
            lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_radius(row, buddy_theme_round(8), 0);
            lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
            lv_obj_set_style_bg_color(row, kit_color(BUDDY_COLOR_SURFACE), 0);
            lv_obj_set_style_bg_color(row, kit_color(BUDDY_COLOR_PRESSED), LV_STATE_PRESSED);
            lu.names[i] = kit_text(row, "", 16, 12, 700, &buddy_language_font_20, C_TEXT);
            lv_obj_add_event_cb(row, school_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        }
        if (shown) kit_set_label(lu.names[i], lu.found[i].name);
        if (lu.rows[i]) kit_visible(lu.rows[i], shown);
    }
    char number[12], text[160] = "";
    snprintf(number, sizeof(number), "%lu", (unsigned long)lu.number);
    if (state == BUDDY_LUNCH_NOT_FOUND) snprintf(text, sizeof(text), BT(BT_LUNCH_NOT_FOUND), number);
    else if (state != BUDDY_LUNCH_READY) snprintf(text, sizeof(text), "%s", BT(!buddy_wifi_connected() ? BT_WAITING_FOR_WI_FI : state == BUDDY_LUNCH_FAILED ? BT_LUNCH_NO_ANSWER : BT_LUNCH_LOOKING));
    kit_set_label(lu.schools_note, text);
    kit_visible(lu.again, state == BUDDY_LUNCH_NOT_FOUND || state == BUDDY_LUNCH_FAILED);
}

static void show_view(view_t view)
{
    lu.view = view;
    kit_visible(lu.menu, view == VIEW_MENU);
    kit_visible(lu.district, view == VIEW_DISTRICT);
    kit_visible(lu.schools, view == VIEW_SCHOOLS);
    if (view == VIEW_MENU) refresh_menu();
    else if (view == VIEW_SCHOOLS) refresh_schools();
    if (lu.shown) buddy_ui_refresh_status();
}

static void open_district(void)
{
    buddy_lunch_place_t place;
    char number[12] = "";
    if (buddy_lunch_place(&place)) snprintf(number, sizeof(number), "%lu", (unsigned long)place.district);
    lv_textarea_set_text(lu.field, number);
    lv_obj_add_state(lu.field, LV_STATE_FOCUSED);
    show_view(VIEW_DISTRICT);
}
void buddy_lunch_setup(void) { open_district(); buddy_ui_select_app((buddy_app_t)APP_ID); }
static void choose_clicked(lv_event_t *event) { (void)event; buddy_lunch_setup(); }
/* The number typed stays, to be put right. */
static void again_clicked(lv_event_t *event) { (void)event; show_view(VIEW_DISTRICT); buddy_ui_select_app((buddy_app_t)APP_ID); }

static void find_clicked(lv_event_t *event)
{
    (void)event;
    lu.number = (uint32_t)strtoul(lv_textarea_get_text(lu.field), NULL, 10);
    if (!lu.number) return;
    buddy_lunch_find_schools(lu.number);
    lv_obj_scroll_to_y(lu.list, 0, LV_ANIM_OFF);
    show_view(VIEW_SCHOOLS);
}

/* The lunch joins Home's shortcuts under Cat Schedule, where Home's left side takes turns. */
static void put_on_home(void)
{
    buddy_settings_t settings = buddy_settings_get();
    if (buddy_settings_lunch_on_home(&settings)) buddy_settings_save(&settings);
}

static void school_clicked(lv_event_t *event)
{
    unsigned i = (unsigned)(uintptr_t)lv_event_get_user_data(event);
    if (i >= lu.found_count) return;
    buddy_lunch_place_t place = {.district = lu.number, .school = lu.found[i]};
    if (!buddy_lunch_choose(&place)) { kit_set_label(lu.schools_note, BT(BT_CATS_NOT_SAVED)); return; }
    put_on_home();
    show_view(VIEW_MENU);
    /* The footer's button says School again. */
    buddy_ui_select_app((buddy_app_t)APP_ID);
}

/* ---- Building the page ---- */
static void create_menu(void)
{
    lv_obj_t *caption;
    lu.menu = kit_box(lu.page, 0, 0, 800, 436);
    lu.school = kit_text(lu.menu, "", 28, 18, 744, &buddy_language_font_24, C_TEXT);
    for (unsigned i = 0; i < ROWS; ++i) {
        int y = 66 + (int)i * 73;
        lv_obj_t *line = lu.lines[i] = kit_box(lu.menu, 28, y, 744, 73);
        kit_rule(line, 0, 0, 744, 1);
        lu.dates[i] = kit_text(line, "", 0, 12, 160, &buddy_language_font_20, C_MUTED);
        lu.dishes[i] = kit_text(line, "", 172, 12, 572, &buddy_language_font_20, C_TEXT);
        /* Two lines, then dots. */
        lv_obj_set_style_text_line_space(lu.dishes[i], 0, 0);
        lv_obj_set_height(lu.dishes[i], 2 * lv_font_get_line_height(&buddy_language_font_20));
    }
    lu.note = kit_text(lu.menu, "", 28, 170, 744, &buddy_language_font_20, C_MUTED);
    lv_obj_set_style_text_align(lu.note, LV_TEXT_ALIGN_CENTER, 0);
    lu.choose = kit_action_button(lu.menu, BT(BT_LUNCH_CHOOSE), 260, 226, 280, 56, &caption);
    kit_prompt_primary(lu.choose, caption, C_ACCENT);
    lv_obj_add_event_cb(lu.choose, choose_clicked, LV_EVENT_CLICKED, NULL);
}

static void create_district(void)
{
    static const char *const digits[] = {"1", "2", "3", "\n", "4", "5", "6", "\n", "7", "8", "9", "\n", LV_SYMBOL_BACKSPACE, "0", LV_SYMBOL_OK, ""};
    static const lv_btnmatrix_ctrl_t widths[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, LV_BTNMATRIX_CTRL_CHECKED | 1, 1, LV_KEYBOARD_CTRL_BTN_FLAGS | 1};
    lv_obj_t *caption;
    lu.district = kit_box(lu.page, 0, 0, 800, 436);
    kit_text(lu.district, BT(BT_LUNCH_DISTRICT), 28, 22, 744, &buddy_language_font_24, C_TEXT);
    lv_obj_t *hint = kit_text(lu.district, BT(BT_LUNCH_DISTRICT_HINT), 28, 150, 330, &buddy_language_font_20, C_MUTED);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lu.field = lv_textarea_create(lu.district);
    lv_textarea_set_one_line(lu.field, true);
    lv_textarea_set_max_length(lu.field, 7);
    lv_textarea_set_accepted_chars(lu.field, "0123456789");
    lv_obj_set_pos(lu.field, 28, 76);
    lv_obj_set_size(lu.field, 180, 50);
    kit_field_style(lu.field);
    lv_obj_t *find = kit_action_button(lu.district, BT(BT_LUNCH_FIND), 220, 76, 138, 50, &caption);
    kit_prompt_primary(find, caption, C_ACCENT);
    lv_obj_add_event_cb(find, find_clicked, LV_EVENT_CLICKED, NULL);
    lu.keypad = kit_keyboard(lu.district, 392, 68, 388, 360);
    lv_keyboard_set_map(lu.keypad, LV_KEYBOARD_MODE_NUMBER, (const char **)digits, widths);
    lv_keyboard_set_mode(lu.keypad, LV_KEYBOARD_MODE_NUMBER);
    lv_keyboard_set_textarea(lu.keypad, lu.field);
    lv_obj_add_event_cb(lu.keypad, find_clicked, LV_EVENT_READY, NULL);
}

static lv_obj_t *create(lv_obj_t *screen)
{
    lu.page = kit_box(screen, 0, 0, 800, 436);
    create_menu();
    create_district();
    lu.schools = kit_box(lu.page, 0, 0, 800, 436);
    lu.title = kit_text(lu.schools, BT(BT_LUNCH_CHOOSE), 28, 18, 744, &buddy_language_font_24, C_TEXT);
    lu.schools_note = kit_text(lu.schools, "", 28, 170, 744, &buddy_language_font_20, C_MUTED);
    lv_obj_set_style_text_align(lu.schools_note, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *caption;
    lu.again = kit_action_button(lu.schools, BT(BT_LUNCH_CHANGE_NUMBER), 240, 226, 320, 56, &caption);
    kit_prompt_primary(lu.again, caption, C_ACCENT);
    lv_obj_add_event_cb(lu.again, again_clicked, LV_EVENT_CLICKED, NULL);
    lu.list = kit_box(lu.schools, 28, 62, 752, 370);
    kit_scrollable(lu.list);
    /* The empty list must not cover the button. */
    lv_obj_move_foreground(lu.again);
    show_view(VIEW_MENU);
    kit_visible(lu.page, false);
    return lu.page;
}

static void theme(void) { buddy_theme_heading(lu.school); buddy_theme_heading(lu.title); }

static void show(bool shown)
{
    kit_visible(lu.page, shown);
    bool left = lu.shown && !shown;
    lu.shown = shown;
    if (left && lu.view != VIEW_MENU) show_view(VIEW_MENU);
}

static void refresh(void)
{
    if (lu.view == VIEW_MENU) refresh_menu();
    else if (lu.view == VIEW_SCHOOLS) refresh_schools();
}
static void settings(const buddy_settings_t *settings, bool enabled) { (void)settings; (void)enabled; refresh(); }

/* The menus arrive on their own time. */
static void tick(void)
{
    uint32_t revision = buddy_lunch_revision();
    if (revision == lu.revision) return;
    lu.revision = revision;
    refresh();
    buddy_home_refresh();
    buddy_ui_refresh_status();
}

/* The next lunch, for the Apps tile and Home's row: its day when that is not today. */
static const char *status(char *buffer, size_t size, bool home)
{
    (void)home;
    struct tm now;
    unsigned count;
    const char *why = missing(&now, lu.days, &count);
    if (why) return why;
    buddy_lunch_pick_t pick = buddy_lunch_pick(lu.days, count, &now);
    if (!pick.day) return BT(BT_LUNCH_NONE);
    struct tm day = buddy_lunch_day_tm(pick.day->date, 0);
    static const buddy_text_key_t months[] = {BT_MONTH_0, BT_MONTH_1, BT_MONTH_2, BT_MONTH_3, BT_MONTH_4, BT_MONTH_5, BT_MONTH_6,
        BT_MONTH_7, BT_MONTH_8, BT_MONTH_9, BT_MONTH_10, BT_MONTH_11};
    char when[32] = "";
    if (pick.days_ahead > 6) { snprintf(when, sizeof(when), BT(BT_DAY_MONTH), day.tm_mday, BT(months[day.tm_mon])); strcat(when, ": "); }
    else if (pick.days_ahead) snprintf(when, sizeof(when), "%s: ", buddy_weekday(day.tm_wday));
    snprintf(buffer, size, "%s%s", when, pick.day->usual ? BT(BT_LUNCH_USUAL) : pick.day->items[0]);
    return buffer;
}

static unsigned footer(char *buffer, size_t size, bool chip)
{
    (void)chip;
    buddy_lunch_place_t place;
    if (lu.view == VIEW_MENU && buddy_lunch_place(&place)) snprintf(buffer, size, "%s", BT(BT_LUNCH_SOURCE));
    return 0;
}

static const char *footer_button(bool *on)
{
    *on = lu.view != VIEW_MENU;
    return BT(lu.view == VIEW_MENU ? BT_LUNCH_SCHOOL : BT_WIFI_CANCEL);
}
static void footer_clicked(void)
{
    if (lu.view == VIEW_MENU) open_district();
    else show_view(VIEW_MENU);
}

/* A fork and a knife. */
static void icon(buddy_icon_pen_t *pen)
{
    static const int lines[][4] = {
        {22, 14, 22, 36}, {34, 14, 34, 86}, {46, 14, 46, 36}, {22, 36, 34, 46}, {46, 36, 34, 46},
        {70, 14, 70, 86}, {70, 14, 82, 28}, {82, 28, 82, 54}, {82, 54, 70, 54}};
    for (unsigned i = 0; i < sizeof(lines) / sizeof(lines[0]); ++i) buddy_icon_line(pen, lines[i][0], lines[i][1], lines[i][2], lines[i][3]);
}

const buddy_app_def_t buddy_lunch_app = {
    .id = APP_ID, .key = "lunch",
    .name = BT_APP_LUNCH_NAME, .short_name = BT_APP_LUNCH_SHORT, .description = BT_APP_LUNCH_DESCRIPTION,
    .sizes = BUDDY_APP_SIZE_WIDE, .flags = BUDDY_APP_OFFLINE,
    .icon = icon,
    .create = create, .theme = theme, .show = show,
    .time_changed = refresh, .settings = settings, .tick = tick,
    .status = status, .footer = footer, .footer_button = footer_button, .footer_clicked = footer_clicked,
};

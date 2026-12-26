/* Cats: the time, the weather and whose turn it is to feed the cats. Everything on it comes from the
 * display itself, so it needs no PC: the clock and weather use the display's Wi-Fi, and the schedule
 * and today's marks are in its flash. Tap a feeding to mark it done, tap again to undo. The footer's
 * Schedule button opens the editor: names, and turns that repeat weekly or go round without end.
 * Built for the wide 800 x 480 screen. */
#include "buddy_app.h"
#include "buddy_cats.h"
#include "buddy_cats_app.h"
#include "buddy_language_fonts.h"
#include "buddy_theme.h"
#include "buddy_ui_kit.h"
#include "buddy_weather.h"
#include "buddy_weather_page.h"
#include "buddy_weather_units.h"
#include <stdio.h>
#include <string.h>

#define APP_ID 13
#define C_TEXT   BUDDY_COLOR_TEXT
#define C_MUTED  BUDDY_COLOR_MUTED
#define C_ACCENT BUDDY_COLOR_ACCENT
/* A second tap this soon is the same finger bouncing, not an undo. */
#define BOUNCE_MS 800U

typedef enum { VIEW_TODAY, VIEW_SCHEDULE, VIEW_NAME, VIEW_LOOK } view_t;
/* What a feeding's card is painted as. */
typedef enum { CARD_UNPAINTED, CARD_NO_TIME, CARD_LATER, CARD_NEXT, CARD_FED } card_state_t;

static const buddy_text_key_t feeding_names[BUDDY_CATS_FEEDINGS] = {BT_CATS_MORNING, BT_CATS_AFTERNOON, BT_CATS_EVENING};

static struct {
    buddy_cats_t cats;
    bool unsaved, save_failed, shown;
    view_t view;
    lv_obj_t *page;
    /* Today */
    lv_obj_t *today, *time, *date, *mark, *temperature, *conditions, *tomorrow;
    lv_obj_t *cards[BUDDY_CATS_FEEDINGS], *slots[BUDDY_CATS_FEEDINGS], *names[BUDDY_CATS_FEEDINGS],
        *states[BUDDY_CATS_FEEDINGS], *hints[BUDDY_CATS_FEEDINGS];
    card_state_t painted[BUDDY_CATS_FEEDINGS];
    uint32_t tapped[BUDDY_CATS_FEEDINGS];
    bool ever_tapped[BUDDY_CATS_FEEDINGS];
    bool weather_available, weather_day;
    uint8_t weather_code;
    /* The schedule */
    lv_obj_t *schedule, *people[BUDDY_CATS_PEOPLE], *modes[2], *mode_names[2], *hint, *days[7];
    lv_obj_t *cells[7][BUDDY_CATS_FEEDINGS];
    /* Renaming */
    lv_obj_t *rename, *rename_title, *field, *keyboard;
    unsigned person;
    /* The look: the display restarts into another one. */
    lv_obj_t *looks, *look_cards[BUDDY_THEME_COUNT], *look_note;
} ca;

/* The local time, or false until the display knows it. */
static bool local_now(struct tm *local)
{
    time_t now = (time_t)kit_wall_clock();
    if (!now) return false;
    localtime_r(&now, local);
    return true;
}

/* The same clock on another date; noon keeps daylight saving from moving the day. */
static struct tm days_later(const struct tm *from, int days)
{
    struct tm date = *from;
    date.tm_mday += days;
    date.tm_hour = 12;
    date.tm_isdst = -1;
    mktime(&date);
    return date;
}

static void save(void)
{
    ca.save_failed = !buddy_cats_save(&ca.cats);
    ca.unsaved = ca.save_failed;
    buddy_ui_refresh_footer();
}

/* ---- Today ---- */
static void paint_card(unsigned i, card_state_t state)
{
    if (ca.painted[i] == state) return;
    ca.painted[i] = state;
    bool fed = state == CARD_FED;
    lv_obj_t *card = ca.cards[i];
    uint32_t ink = fed ? BUDDY_COLOR_BG : C_TEXT, quiet = fed ? BUDDY_COLOR_BG : C_MUTED;
    lv_obj_set_style_bg_color(card, kit_color(fed ? C_ACCENT : BUDDY_COLOR_SURFACE), 0);
    lv_obj_set_style_bg_color(card, fed ? lv_color_darken(kit_color(C_ACCENT), LV_OPA_30) : kit_color(BUDDY_COLOR_PRESSED), LV_STATE_PRESSED);
    /* The padding makes up for the thinner border, so the text stays put as the border changes. */
    lv_obj_set_style_border_width(card, state == CARD_NEXT ? 3 : 1, 0);
    lv_obj_set_style_pad_all(card, state == CARD_NEXT ? 0 : 2, 0);
    lv_obj_set_style_border_color(card, kit_color(fed || state == CARD_NEXT ? C_ACCENT : BUDDY_COLOR_RULE), 0);
    lv_obj_set_style_text_color(ca.slots[i], kit_color(quiet), 0);
    lv_obj_set_style_text_color(ca.names[i], kit_color(ink), 0);
    lv_obj_set_style_text_color(ca.states[i], kit_color(fed ? ink : state == CARD_NEXT ? C_ACCENT : C_MUTED), 0);
    lv_obj_set_style_text_color(ca.hints[i], kit_color(quiet), 0);
    if (state == CARD_NO_TIME) lv_obj_clear_flag(card, LV_OBJ_FLAG_CLICKABLE);
    else lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
    kit_visible(ca.hints[i], fed);
}

static void hour_text(char *text, size_t size, const char *format, const struct tm *now, int minute)
{
    struct tm at = *now;
    char hour[40];
    at.tm_hour = minute / 60; at.tm_min = minute % 60;
    kit_hour_text(hour, sizeof(hour), &at);
    snprintf(text, size, format, hour[0] == '0' && !buddy_ui_env()->settings->use_24h ? hour + 1 : hour);
}

static void refresh_today(void)
{
    struct tm now;
    bool known = local_now(&now);
    int next = known ? (int)buddy_cats_now(&now) : -1;
    char text[160];
    for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) {
        int minute = known ? buddy_cats_fed_at(&ca.cats, i, &now) : -1;
        kit_set_label(ca.names[i], known ? ca.cats.names[buddy_cats_person(&ca.cats, i, &now)] : "--");
        if (minute >= 0) hour_text(text, sizeof(text), BT(BT_CATS_FED_AT), &now, minute);
        else snprintf(text, sizeof(text), "%s", known ? BT(BT_CATS_TAP_WHEN_FED) : "");
        kit_set_label(ca.states[i], text);
        paint_card(i, !known ? CARD_NO_TIME : minute >= 0 ? CARD_FED : (int)i == next ? CARD_NEXT : CARD_LATER);
    }
    if (known) {
        struct tm date = days_later(&now, 1);
        const char *who[BUDDY_CATS_FEEDINGS];
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) who[i] = ca.cats.names[buddy_cats_person(&ca.cats, i, &date)];
        snprintf(text, sizeof(text), BT(BT_CATS_TOMORROW), who[0], who[1], who[2]);
        kit_set_label(ca.tomorrow, text);
    } else kit_set_label(ca.tomorrow, BT(BT_CATS_WAITING));
}

/* ---- For Home's left side (buddy_cats_app.h) ---- */
bool buddy_cats_due(buddy_cats_due_t *due)
{
    struct tm now;
    memset(due, 0, sizeof(*due));
    if (!ca.page || !local_now(&now)) return false;
    due->feeding = buddy_cats_now(&now);
    due->feeding_name = BT(feeding_names[due->feeding]);
    due->person = ca.cats.names[buddy_cats_person(&ca.cats, due->feeding, &now)];
    int minute = buddy_cats_fed_at(&ca.cats, due->feeding, &now);
    due->fed = minute >= 0;
    due->early = !due->fed && now.tm_hour < BUDDY_CATS_MORNING_HOUR;
    if (due->fed) hour_text(due->text, sizeof(due->text), BT(BT_CATS_FED_AT), &now, minute);
    else if (due->early) hour_text(due->text, sizeof(due->text), BT(BT_CATS_NEXT_AT), &now, BUDDY_CATS_MORNING_HOUR * 60);
    return true;
}

void buddy_cats_mark(unsigned feeding, bool fed)
{
    struct tm now;
    if (!local_now(&now) || (buddy_cats_fed_at(&ca.cats, feeding, &now) >= 0) == fed) return;
    buddy_cats_toggle(&ca.cats, feeding, &now);
    refresh_today();
    save();
    buddy_ui_refresh_status();
}

static void card_clicked(lv_event_t *event)
{
    unsigned i = (unsigned)(uintptr_t)lv_event_get_user_data(event);
    struct tm now;
    if (!local_now(&now) || (ca.ever_tapped[i] && lv_tick_elaps(ca.tapped[i]) < BOUNCE_MS)) return;
    ca.ever_tapped[i] = true;
    ca.tapped[i] = lv_tick_get();
    buddy_cats_toggle(&ca.cats, i, &now);
    refresh_today();
    save();
    buddy_ui_refresh_status();
}

/* ---- The schedule ---- */
static void refresh_schedule(void)
{
    bool weekly = ca.cats.mode == BUDDY_CATS_WEEKLY;
    for (unsigned i = 0; i < BUDDY_CATS_PEOPLE; ++i) kit_set_label(ca.people[i], ca.cats.names[i]);
    for (unsigned i = 0; i < 2; ++i) {
        bool chosen = i == ca.cats.mode;
        lv_obj_set_style_bg_color(ca.modes[i], kit_color(chosen ? C_ACCENT : BUDDY_COLOR_PRESSED), 0);
        lv_obj_set_style_text_color(ca.mode_names[i], kit_color(chosen ? BUDDY_COLOR_BG : C_TEXT), 0);
    }
    kit_set_label(ca.hint, BT(weekly ? BT_CATS_WEEKLY_HINT : BT_CATS_CONTINUOUS_HINT));
    /* Weekly shows Sunday to Saturday; taking turns has no fixed week, so it shows the next seven days. */
    struct tm now;
    bool known = local_now(&now);
    for (unsigned day = 0; day < 7; ++day) {
        struct tm date = {.tm_wday = (int)day};
        if (!weekly && known) date = days_later(&now, (int)day);
        kit_set_label(ca.days[day], weekly || known ? buddy_weekday(date.tm_wday) : "--");
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i)
            kit_set_label(ca.cells[day][i], weekly || known ? ca.cats.names[buddy_cats_person(&ca.cats, i, &date)] : "--");
    }
}

static void show_view(view_t view)
{
    ca.view = view;
    kit_visible(ca.today, view == VIEW_TODAY);
    kit_visible(ca.schedule, view == VIEW_SCHEDULE);
    kit_visible(ca.rename, view == VIEW_NAME);
    kit_visible(ca.looks, view == VIEW_LOOK);
    if (view == VIEW_TODAY) refresh_today();
    else if (view == VIEW_SCHEDULE) refresh_schedule();
}

/* Grid taps come in bursts, so they are written to flash once, on leaving the schedule. */
static void close_schedule(void)
{
    show_view(VIEW_TODAY);
    if (ca.unsaved) save();
    buddy_ui_refresh_status();
}

static void cell_clicked(lv_event_t *event)
{
    unsigned index = (unsigned)(uintptr_t)lv_event_get_user_data(event);
    buddy_cats_rotate(&ca.cats, index / BUDDY_CATS_FEEDINGS, index % BUDDY_CATS_FEEDINGS);
    ca.unsaved = true;
    refresh_schedule();
}

static void mode_clicked(lv_event_t *event)
{
    ca.cats.mode = (uint8_t)(uintptr_t)lv_event_get_user_data(event);
    ca.unsaved = true;
    refresh_schedule();
}

/* ---- Renaming ---- */
static void person_clicked(lv_event_t *event)
{
    ca.person = (unsigned)(uintptr_t)lv_event_get_user_data(event);
    char text[96];
    snprintf(text, sizeof(text), BT(BT_CATS_RENAME), ca.cats.names[ca.person]);
    kit_set_label(ca.rename_title, text);
    lv_textarea_set_text(ca.field, ca.cats.names[ca.person]);
    lv_obj_add_state(ca.field, LV_STATE_FOCUSED);
    lv_keyboard_set_mode(ca.keyboard, LV_KEYBOARD_MODE_TEXT_UPPER);
    show_view(VIEW_NAME);
}

static void name_saved(lv_event_t *event)
{
    (void)event;
    if (!buddy_cats_rename(&ca.cats, ca.person, lv_textarea_get_text(ca.field))) return;
    ca.unsaved = true;
    show_view(VIEW_SCHEDULE);
}

static void name_cancelled(lv_event_t *event) { (void)event; show_view(VIEW_SCHEDULE); }

/* ---- The look ---- */
static void look_opened(lv_event_t *event)
{
    (void)event;
    kit_set_label(ca.look_note, BT(BT_CATS_LOOK_HINT));
    show_view(VIEW_LOOK);
}

/* Only the look changes; the main loop restarts the display into it. */
static void look_clicked(lv_event_t *event)
{
    uint8_t look = (uint8_t)(uintptr_t)lv_event_get_user_data(event);
    buddy_settings_t settings = buddy_settings_get();
    if (settings.theme == look) { show_view(VIEW_SCHEDULE); return; }
    settings.theme = look;
    if (ca.unsaved) save();
    kit_set_label(ca.look_note, BT(buddy_settings_save(&settings) == ESP_OK ? BT_CATS_LOOK_RESTARTING : BT_CATS_NOT_SAVED));
}

/* ---- Building the page ---- */
static void create_today(void)
{
    ca.today = kit_box(ca.page, 0, 0, 800, 436);
    ca.time = kit_text(ca.today, "--:--", 28, 10, 360, &buddy_language_font_48, C_TEXT);
    ca.date = kit_text(ca.today, "", 28, 72, 400, &buddy_language_font_20, C_MUTED);
    ca.temperature = kit_text(ca.today, "", 440, 14, 262, &buddy_language_font_32, C_TEXT);
    ca.conditions = kit_text(ca.today, "", 440, 72, 332, &buddy_language_font_20, C_MUTED);
    lv_obj_set_style_text_align(ca.temperature, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_align(ca.conditions, LV_TEXT_ALIGN_RIGHT, 0);
    ca.mark = kit_box(ca.today, 716, 8, 56, 56);
    lv_obj_add_event_cb(ca.mark, buddy_weather_page_draw_mark, LV_EVENT_DRAW_MAIN, NULL);
    for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) {
        lv_obj_t *card = ca.cards[i] = kit_box(ca.today, 28 + (int)i * 252, 118, 240, 238);
        lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(card, buddy_theme_round(16), 0);
        lv_obj_add_event_cb(card, card_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
        ca.slots[i] = kit_text(card, BT(feeding_names[i]), 12, 22, 210, &buddy_language_font_20, C_MUTED);
        ca.names[i] = kit_text(card, "--", 12, 76, 210, &buddy_language_font_32, C_TEXT);
        ca.states[i] = kit_text(card, "", 12, 148, 210, &buddy_language_font_20, C_MUTED);
        ca.hints[i] = kit_text(card, BT(BT_CATS_TAP_TO_UNDO), 12, 190, 210, &buddy_language_font_16, C_MUTED);
        lv_obj_t *lines[] = {ca.slots[i], ca.names[i], ca.states[i], ca.hints[i]};
        for (unsigned n = 0; n < 4; ++n) lv_obj_set_style_text_align(lines[n], LV_TEXT_ALIGN_CENTER, 0);
    }
    ca.tomorrow = kit_text(ca.today, "", 28, 380, 744, &buddy_language_font_20, C_MUTED);
    lv_obj_set_style_text_align(ca.tomorrow, LV_TEXT_ALIGN_CENTER, 0);
}

static void create_schedule(void)
{
    static const buddy_text_key_t mode_keys[] = {BT_CATS_WEEKLY, BT_CATS_CONTINUOUS};
    ca.schedule = kit_box(ca.page, 0, 0, 800, 436);
    for (unsigned i = 0; i < BUDDY_CATS_PEOPLE; ++i) {
        lv_obj_t *button = kit_action_button(ca.schedule, "", 28 + (int)i * 157, 12, 149, 48, &ca.people[i]);
        lv_obj_set_width(ca.people[i], 143);
        lv_obj_set_style_text_font(ca.people[i], &buddy_language_font_16, 0);
        lv_obj_add_event_cb(button, person_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
    }
    lv_obj_t *look_caption;
    lv_obj_add_event_cb(kit_action_button(ca.schedule, BT(BT_CATS_LOOK), 656, 12, 116, 48, &look_caption), look_opened, LV_EVENT_CLICKED, NULL);
    ca.hint = kit_text(ca.schedule, "", 28, 82, 330, &buddy_language_font_16, C_MUTED);
    for (unsigned i = 0; i < 2; ++i) {
        ca.modes[i] = kit_action_button(ca.schedule, BT(mode_keys[i]), 372 + (int)i * 204, 70, 196, 42, &ca.mode_names[i]);
        lv_obj_set_style_text_font(ca.mode_names[i], &buddy_language_font_16, 0);
        lv_obj_add_event_cb(ca.modes[i], mode_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
    }
    for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i)
        kit_text(ca.schedule, BT(feeding_names[i]), 28, 178 + (int)i * 94, 94, &buddy_language_font_16, C_MUTED);
    for (unsigned day = 0; day < 7; ++day) {
        int x = 128 + (int)day * 92;
        ca.days[day] = kit_text(ca.schedule, "", x, 122, 88, &buddy_language_font_16, C_MUTED);
        lv_obj_set_style_text_align(ca.days[day], LV_TEXT_ALIGN_CENTER, 0);
        for (unsigned i = 0; i < BUDDY_CATS_FEEDINGS; ++i) {
            lv_obj_t *cell = kit_action_button(ca.schedule, "", x, 146 + (int)i * 94, 88, 88, &ca.cells[day][i]);
            lv_obj_set_style_text_font(ca.cells[day][i], &buddy_language_font_16, 0);
            lv_obj_set_width(ca.cells[day][i], 82);
            lv_obj_add_event_cb(cell, cell_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)(day * BUDDY_CATS_FEEDINGS + i));
        }
    }
}

static void create_rename(void)
{
    lv_obj_t *caption;
    ca.rename = kit_box(ca.page, 0, 0, 800, 436);
    ca.rename_title = kit_text(ca.rename, "", 28, 22, 744, &buddy_language_font_24, C_TEXT);
    ca.field = lv_textarea_create(ca.rename);
    lv_textarea_set_one_line(ca.field, true);
    lv_textarea_set_max_length(ca.field, BUDDY_CATS_NAME_CHARS);
    lv_obj_set_pos(ca.field, 28, 76);
    lv_obj_set_size(ca.field, 400, 50);
    kit_field_style(ca.field);
    lv_obj_t *cancel = kit_action_button(ca.rename, BT(BT_WIFI_CANCEL), 440, 76, 160, 50, &caption);
    lv_obj_add_event_cb(cancel, name_cancelled, LV_EVENT_CLICKED, NULL);
    lv_obj_t *ok = kit_action_button(ca.rename, BT(BT_CATS_SAVE), 612, 76, 160, 50, &caption);
    kit_prompt_primary(ok, caption, C_ACCENT);
    lv_obj_add_event_cb(ok, name_saved, LV_EVENT_CLICKED, NULL);
    ca.keyboard = kit_keyboard(ca.rename, 0, 176, 800, 260);
    lv_keyboard_set_textarea(ca.keyboard, ca.field);
    lv_obj_add_event_cb(ca.keyboard, name_saved, LV_EVENT_READY, NULL);
}

static void create_looks(void)
{
    static const buddy_text_key_t names[BUDDY_THEME_COUNT] = {
        [BUDDY_THEME_CRAB] = BT_CATS_LOOK_MASCOT, [BUDDY_THEME_STUDIO] = BT_CATS_LOOK_PLAIN,
        [BUDDY_THEME_CRABV2] = BT_CATS_LOOK_MASCOT_FRAMED, [BUDDY_THEME_CRASTUDIO] = BT_CATS_LOOK_PLAIN_FRAMED};
    ca.looks = kit_box(ca.page, 0, 0, 800, 436);
    for (unsigned i = 0; i < BUDDY_THEME_COUNT; ++i) {
        lv_obj_t *name;
        ca.look_cards[i] = kit_action_button(ca.looks, BT(names[i]), 28 + (int)(i % 2) * 380, 76 + (int)(i / 2) * 176, 364, 160, &name);
        /* A taste of each look's own colours. */
        lv_obj_set_style_bg_color(ca.look_cards[i], kit_color(buddy_themes[i].surface), 0);
        lv_obj_set_style_text_color(name, kit_color(buddy_themes[i].text), 0);
        lv_obj_set_style_border_width(ca.look_cards[i], buddy_themes[i].cased ? 8 : 2, 0);
        lv_obj_set_style_border_color(ca.look_cards[i], kit_color(buddy_themes[i].accent), 0);
        lv_obj_set_style_radius(ca.look_cards[i], buddy_themes[i].square ? 0 : 16, 0);
        lv_obj_add_event_cb(ca.look_cards[i], look_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
    }
    ca.look_note = kit_text(ca.looks, "", 28, 26, 744, &buddy_language_font_20, C_TEXT);
}

static lv_obj_t *create(lv_obj_t *screen)
{
    if (!buddy_cats_load(&ca.cats)) buddy_cats_defaults(&ca.cats);
    ca.page = kit_box(screen, 0, 0, 800, 436);
    create_today();
    create_schedule();
    create_rename();
    create_looks();
    show_view(VIEW_TODAY);
    kit_visible(ca.page, false);
    return ca.page;
}

static void theme(void)
{
    buddy_theme_heading(ca.rename_title);
}

static void show(bool shown)
{
    kit_visible(ca.page, shown);
    if (!shown && ca.shown && ca.view != VIEW_TODAY) close_schedule();
    ca.shown = shown;
}

static void time_changed(void)
{
    const buddy_app_env_t *env = buddy_ui_env();
    kit_set_label(ca.time, env->time_text);
    kit_set_label(ca.date, env->date_text);
    if (ca.view == VIEW_TODAY) refresh_today();
}

static void weather_changed(const buddy_weather_t *weather)
{
    char temperature[24] = "";
    const char *conditions;
    if (weather->available) {
        buddy_weather_format_temperature(temperature, sizeof(temperature), weather->temperature_c, buddy_ui_env()->settings->weather_fahrenheit);
        const char *description = buddy_weather_description(weather->code, weather->is_day);
        conditions = description ? description : BT(BT_WEATHER);
    } else conditions = weather->failed || weather->age_s ? BT(BT_WEATHER_UNAVAILABLE) : BT(BT_WEATHER_LOADING);
    kit_set_label(ca.temperature, temperature);
    kit_set_label(ca.conditions, conditions);
    kit_visible(ca.mark, weather->available);
    if (ca.weather_available != weather->available || ca.weather_code != weather->code || ca.weather_day != weather->is_day)
        lv_obj_invalidate(ca.mark);
    ca.weather_available = weather->available; ca.weather_code = weather->code; ca.weather_day = weather->is_day;
}

static void settings(const buddy_settings_t *settings, bool enabled)
{
    (void)settings; (void)enabled;
    refresh_today();
}

/* Whose turn comes after the current feeding, for the Apps tile and Home's row. */
static const char *status(char *buffer, size_t size, bool home)
{
    (void)home;
    struct tm now;
    if (!local_now(&now)) snprintf(buffer, size, "--");
    else snprintf(buffer, size, BT(BT_CATS_UP_NEXT), ca.cats.names[buddy_cats_up_next(&ca.cats, &now)]);
    return buffer;
}

static unsigned footer(char *buffer, size_t size, bool chip)
{
    (void)chip;
    if (ca.save_failed) { snprintf(buffer, size, "%s", BT(BT_CATS_NOT_SAVED)); return BUDDY_FOOTER_WARNING; }
    if (ca.view == VIEW_TODAY && buddy_ui_env()->weather->available) snprintf(buffer, size, "%s", BT(BT_WEATHER_BY_OPEN_METEO));
    return 0;
}

static const char *footer_button(bool *on)
{
    *on = ca.view != VIEW_TODAY;
    return BT(ca.view == VIEW_TODAY ? BT_CATS_SCHEDULE : BT_CATS_DONE);
}

static void footer_clicked(void)
{
    if (ca.view == VIEW_TODAY) show_view(VIEW_SCHEDULE);
    else close_schedule();
}

/* A cat's face: ears, head, eyes and whiskers. */
static void icon(buddy_icon_pen_t *pen)
{
    static const int lines[][4] = {
        {18, 14, 36, 28}, {36, 28, 64, 28}, {64, 28, 82, 14}, {82, 14, 84, 58}, {84, 58, 66, 82}, {66, 82, 34, 82},
        {34, 82, 16, 58}, {16, 58, 18, 14}, {46, 62, 54, 62}, {50, 62, 50, 70}, {4, 60, 26, 64}, {96, 60, 74, 64}};
    for (unsigned i = 0; i < sizeof(lines) / sizeof(lines[0]); ++i) buddy_icon_line(pen, lines[i][0], lines[i][1], lines[i][2], lines[i][3]);
    pen->rect.bg_opa = LV_OPA_COVER; pen->rect.bg_color = pen->line.color;
    buddy_icon_box(pen, 32, 44, 8, 10, LV_RADIUS_CIRCLE);
    buddy_icon_box(pen, 60, 44, 8, 10, LV_RADIUS_CIRCLE);
}

const buddy_app_def_t buddy_cats_app = {
    .id = APP_ID, .key = "cats",
    .name = BT_APP_CATS_NAME, .short_name = BT_APP_CATS_SHORT, .description = BT_APP_CATS_DESCRIPTION,
    .sizes = BUDDY_APP_SIZE_WIDE, .flags = BUDDY_APP_OFFLINE,
    .icon = icon,
    .create = create, .theme = theme, .show = show,
    .time_changed = time_changed, .weather_changed = weather_changed, .settings = settings,
    .status = status, .footer = footer, .footer_button = footer_button, .footer_clicked = footer_clicked,
};

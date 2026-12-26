#include "buddy_home_side.h"
#include "buddy_app.h"
#include "buddy_app_icons.h"
#include "buddy_cats_app.h"
#include "buddy_clock_font.h"
#include "buddy_home.h"
#include "buddy_language_fonts.h"
#include "buddy_lunch_app.h"
#include "buddy_theme.h"
#include "buddy_ui_kit.h"
#include "buddy_weather.h"
#include "buddy_weather_icon.h"
#include "buddy_weather_units.h"
#include "buddy_wifi.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SIDE_W 440
#define TEXT_X 28
#define TEXT_W 392
#define TURN_MS 10000U
/* Someone who touched it gets time to read it before it turns again. */
#define TOUCHED_MS 20000U
#define CHEER_MS 4800U
/* A second tap this soon is the same finger bouncing. */
#define BOUNCE_MS 800U
#define CAT_Y 94
#define HOURS 5
/* On the far right, inside a cased look's frame. */
#define BAR_X 786
#define BAR_W 4
#define BAR_MS 100U
#define HOUR_STEP 3
/* The middle of the clock, which the weather shares. */
#define MIDDLE_Y 213

typedef enum { SIDE_CLOCK, SIDE_WEATHER, SIDE_CATS, SIDE_LUNCH, SIDE_COUNT } side_t;

static struct {
    lv_obj_t *behind, *weather, *cats, *lunch, *track, *left;
    bool on;
    /* The turns, in the shortcuts' order: each lasts while the bar runs from its shortcut's top to the next. */
    struct { side_t side; int top; } turns[SIDE_COUNT];
    unsigned count, now;
    int bottom;
    uint32_t turned, stay;
    /* Today's weather */
    lv_obj_t *sky, *city, *mark, *temperature, *unit, *conditions, *range, *rain;
    lv_obj_t *times[HOURS], *marks[HOURS], *degrees[HOURS];
    buddy_weather_hour_t hours[HOURS];
    /* The feeding */
    lv_obj_t *feeding, *person, *cat, *caption, *hint, *undo;
    lv_img_dsc_t frame;
    uint8_t *pixels;
    buddy_mascot_state_t mood;
    uint32_t mood_since, tapped;
    bool ever_tapped, cheering, known, fed;
    /* The lunch */
    lv_obj_t *plate, *meal, *dishes, *aside;
    bool no_school;
} side;

static side_t showing(void) { return side.on && side.count ? side.turns[side.now].side : SIDE_CLOCK; }
bool buddy_home_side_covers(void) { return showing() != SIDE_CLOCK; }

/* What is left of the round: full as the first turn starts, empty as the last one ends. */
static void draw_bar(void)
{
    if (!side.on || !side.count) return;
    uint32_t passed = lv_tick_elaps(side.turned);
    if (passed > side.stay) passed = side.stay;
    int from = side.turns[side.now].top, to = side.now + 1 < side.count ? side.turns[side.now + 1].top : side.bottom;
    int y = from + (int)((int64_t)(to - from) * passed / side.stay);
    if (lv_obj_get_style_y(side.left, 0) == y) return;
    lv_obj_set_y(side.left, y);
    lv_obj_set_height(side.left, side.bottom - y);
}

static void show_turn(unsigned turn, uint32_t stay)
{
    side.now = turn;
    side.turned = lv_tick_get();
    side.stay = stay;
    side_t now = showing();
    kit_visible(side.behind, side.on);
    kit_visible(side.track, side.on);
    kit_visible(side.left, side.on);
    kit_visible(side.weather, now == SIDE_WEATHER);
    kit_visible(side.cats, now == SIDE_CATS);
    kit_visible(side.lunch, now == SIDE_LUNCH);
    draw_bar();
}

static void turn(uint32_t stay) { show_turn(side.count ? (side.now + 1) % side.count : 0, stay); }
static void turn_clicked(lv_event_t *event) { (void)event; turn(TOUCHED_MS); buddy_home_side_refresh(); }

static side_t side_of(const char *key)
{
    return !strcmp(key, "cats") ? SIDE_CATS : !strcmp(key, "lunch") ? SIDE_LUNCH : !strcmp(key, "weather") ? SIDE_WEATHER :
           !strcmp(key, "clock") ? SIDE_CLOCK : SIDE_COUNT;
}
static bool show_card(side_t card)
{
    for (unsigned i = 0; side.on && i < side.count; ++i) if (side.turns[i].side == card) { show_turn(i, TOUCHED_MS); return true; }
    return false;
}

bool buddy_home_side_pick(const char *key)
{
    if (!show_card(side_of(key))) return false;
    buddy_home_side_refresh();
    return true;
}

/* ---- Today's weather ---- */
static void draw_mark(lv_event_t *event)
{
    const buddy_weather_hour_t *hour = lv_event_get_user_data(event);
    const buddy_weather_t *weather = buddy_ui_env()->weather;
    if (!weather->available) return;
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target(event), &area);
    buddy_weather_icon_draw(lv_event_get_draw_ctx(event), area.x1, area.y1, hour ? 1 : 3, hour ? hour->code : weather->code,
                            hour ? hour->is_day : weather->is_day, BUDDY_COLOR_BG);
}

static void short_degrees(char *text, size_t size, float celsius)
{
    if (!isfinite(celsius)) { snprintf(text, size, "--"); return; }
    snprintf(text, size, "%d\xc2\xb0", (int)lroundf(buddy_weather_temperature(celsius, buddy_ui_env()->settings->weather_fahrenheit)));
}

/* Stacks what there is to show and centres it on the clock's middle. */
static int stack(lv_obj_t *obj, int y, int height)
{
    bool shown = lv_label_get_text(obj)[0] != '\0';
    kit_visible(obj, shown);
    if (shown) lv_obj_set_y(obj, y);
    return shown ? y + height : y;
}
static void place_weather(bool ready, bool hours)
{
    int y = stack(side.city, 0, 48);
    kit_visible(side.mark, ready); kit_visible(side.temperature, ready); kit_visible(side.unit, ready);
    if (ready) {
        lv_obj_set_y(side.mark, y + 4); lv_obj_set_y(side.temperature, y - 4); lv_obj_set_y(side.unit, y + 4);
        y += 102;
    }
    y = stack(side.conditions, y, 36);
    y = stack(side.range, y, 30);
    y = stack(side.rain, y, 30);
    if (hours) {
        y += 24;
        for (unsigned i = 0; i < HOURS; ++i) {
            lv_obj_set_y(side.times[i], y); lv_obj_set_y(side.marks[i], y + 32); lv_obj_set_y(side.degrees[i], y + 72);
        }
        y += 96;
    }
    lv_obj_set_y(side.sky, MIDDLE_Y - y / 2);
}

static void refresh_weather(void)
{
    const buddy_app_env_t *env = buddy_ui_env();
    const buddy_weather_t *weather = env->weather;
    const bool ready = weather->available;
    char text[96] = "", high[24], low[24];
    kit_set_label(side.city, buddy_weather_city());
    if (ready && isfinite(weather->temperature_c))
        snprintf(text, sizeof(text), "%d", (int)lroundf(buddy_weather_temperature(weather->temperature_c, env->settings->weather_fahrenheit)));
    else snprintf(text, sizeof(text), "--");
    kit_set_label(side.temperature, text);
    kit_set_label(side.unit, ready ? buddy_weather_unit(env->settings->weather_fahrenheit) : "");
    lv_obj_update_layout(side.temperature);
    lv_obj_set_x(side.unit, lv_obj_get_x(side.temperature) + lv_obj_get_width(side.temperature) + 6);
    const char *conditions = ready ? buddy_weather_description(weather->code, weather->is_day) : NULL;
    kit_set_label(side.conditions, conditions ? conditions : ready ? BT(BT_WEATHER) :
        BT(!buddy_wifi_connected() ? BT_WAITING_FOR_WI_FI : weather->failed ? BT_WEATHER_UNAVAILABLE : BT_WEATHER_LOADING));
    lv_obj_invalidate(side.mark);

    const int64_t now = kit_wall_clock();
    const int64_t today = (now + weather->region_utc_offset) / 86400;
    const buddy_weather_day_t *day = NULL;
    for (unsigned i = 0; ready && now && i < weather->daily_count; ++i)
        if ((weather->days[i].timestamp + weather->region_utc_offset) / 86400 == today) { day = &weather->days[i]; break; }
    text[0] = '\0';
    if (day) {
        short_degrees(high, sizeof(high), day->high_c);
        short_degrees(low, sizeof(low), day->low_c);
        snprintf(text, sizeof(text), BT(BT_HIGH_S_LOW_S), high, low);
    }
    kit_set_label(side.range, text);
    text[0] = '\0';
    if (day && isfinite(day->precipitation_probability))
        snprintf(text, sizeof(text), "%s %.0f%%", BT(BT_PRECIPITATION), day->precipitation_probability);
    kit_set_label(side.rain, text);

    /* The rest of the day, every three hours. */
    unsigned next = 0;
    bool hours = false;
    while (ready && next < weather->hourly_count && weather->hours[next].timestamp <= now) ++next;
    for (unsigned i = 0; i < HOURS; ++i, next += HOUR_STEP) {
        bool shown = ready && now && next < weather->hourly_count;
        kit_visible(side.times[i], shown); kit_visible(side.marks[i], shown); kit_visible(side.degrees[i], shown);
        if (!shown) continue;
        hours = true;
        side.hours[i] = weather->hours[next];
        time_t stamp = (time_t)side.hours[i].timestamp;
        struct tm local;
        localtime_r(&stamp, &local);
        if (env->settings->use_24h) snprintf(text, sizeof(text), "%02d:%02d", local.tm_hour, local.tm_min);
        else snprintf(text, sizeof(text), "%d %s", (local.tm_hour + 11) % 12 + 1, BT(local.tm_hour < 12 ? BT_AM : BT_PM));
        kit_set_label(side.times[i], text);
        short_degrees(text, sizeof(text), side.hours[i].temperature_c);
        kit_set_label(side.degrees[i], text);
        lv_obj_invalidate(side.marks[i]);
    }
    place_weather(ready, hours);
}

/* ---- The feeding ---- */
static void set_mood(buddy_mascot_state_t mood)
{
    if (side.mood == mood) return;
    side.mood = mood;
    side.mood_since = lv_tick_get();
}

static void refresh_cats(void)
{
    buddy_cats_due_t due;
    char text[96];
    side.known = buddy_cats_due(&due);
    side.fed = side.known && due.fed;
    if (!side.fed) side.cheering = false;
    kit_set_label(side.feeding, side.known ? due.feeding_name : "");
    kit_set_label(side.person, side.known ? due.person : "--");
    lv_obj_set_style_text_color(side.caption, kit_color(side.fed ? BUDDY_COLOR_ACCENT : BUDDY_COLOR_TEXT), 0);
    if (side.cheering) snprintf(text, sizeof(text), BT(BT_CATS_THANKS), due.person);
    else snprintf(text, sizeof(text), "%s", !side.known ? BT(BT_CATS_WAITING) : side.fed || due.early ? due.text : BT(BT_CATS_HUNGRY));
    kit_set_label(side.caption, text);
    kit_visible(side.hint, side.known && !side.fed && !due.early);
    kit_visible(side.undo, side.fed);
    set_mood(side.cheering ? BUDDY_MASCOT_HAPPY : side.fed || due.early ? BUDDY_MASCOT_SLEEPING : side.known ? BUDDY_MASCOT_THINKING : BUDDY_MASCOT_IDLE);
}

static void move_cat(void *object, int32_t y) { lv_obj_set_y(object, (lv_coord_t)y); }
static void cheer(void)
{
    side.cheering = true;
    side.mood = BUDDY_MASCOT_HAPPY;
    side.mood_since = lv_tick_get();
    lv_anim_del(side.cat, move_cat);
    lv_anim_t hop;
    lv_anim_init(&hop);
    lv_anim_set_var(&hop, side.cat);
    lv_anim_set_exec_cb(&hop, move_cat);
    lv_anim_set_values(&hop, CAT_Y, CAT_Y - 14);
    lv_anim_set_time(&hop, 160);
    lv_anim_set_playback_time(&hop, 240);
    lv_anim_set_repeat_count(&hop, 2);
    lv_anim_set_path_cb(&hop, lv_anim_path_ease_out);
    lv_anim_start(&hop);
}

static bool bounced(void)
{
    if (side.ever_tapped && lv_tick_elaps(side.tapped) < BOUNCE_MS) return true;
    side.ever_tapped = true;
    side.tapped = lv_tick_get();
    show_card(SIDE_CATS);
    return false;
}

/* Feeds the cat. Once it is fed, a tap only pets it: Undo is its own button. */
static void cats_clicked(lv_event_t *event)
{
    (void)event;
    buddy_cats_due_t due;
    /* At night the cat sleeps on: a pat must not mark a breakfast nobody gave. */
    if (bounced() || !buddy_cats_due(&due) || due.early) return;
    buddy_cats_mark(due.feeding, true);
    cheer();
    buddy_home_refresh();
}
static void undo_clicked(lv_event_t *event)
{
    (void)event;
    buddy_cats_due_t due;
    if (bounced() || !buddy_cats_due(&due)) return;
    buddy_cats_mark(due.feeding, false);
    buddy_home_refresh();
}

/* ---- The next school lunch ---- */
static void refresh_lunch(void)
{
    buddy_lunch_card_t card;
    buddy_lunch_card(&card);
    side.no_school = card.unset;
    kit_set_label(side.meal, card.heading);
    kit_set_label(side.dishes, card.items);
    kit_set_label(side.aside, card.note);
    kit_visible(side.dishes, card.ready);
    kit_visible(side.aside, card.note[0] != '\0');
    /* As large as a long menu allows. */
    static const lv_font_t *const fonts[] = {&buddy_language_font_32, &buddy_language_font_24, &buddy_language_font_20};
    int height = 0;
    for (unsigned i = 0; card.ready && i < 3; ++i) {
        lv_point_t size;
        lv_txt_get_size(&size, card.items, fonts[i], 0, 10, TEXT_W, LV_TEXT_FLAG_NONE);
        lv_obj_set_style_text_font(side.dishes, fonts[i], 0);
        height = size.y;
        if (height <= 210) break;
    }
    /* Stacked and centred like the weather. */
    int note = card.note[0] ? 60 : 0, y = MIDDLE_Y - (72 + 48 + height + (height ? 12 : 0) + note) / 2;
    if (y < 12) y = 12;
    lv_obj_set_y(side.plate, y);
    lv_obj_set_y(side.meal, y + 72);
    lv_obj_set_y(side.dishes, y + 120);
    lv_obj_set_y(side.aside, y + 120 + height + (height ? 12 : 0));
}

/* Until a school is chosen, a tap goes to choose it. */
static void lunch_clicked(lv_event_t *event)
{
    if (side.no_school) buddy_lunch_setup();
    else turn_clicked(event);
}

/* ---- */
static lv_obj_t *panel(lv_obj_t *page, lv_event_cb_t clicked)
{
    lv_obj_t *box = kit_box(page, 0, 0, SIDE_W, 436);
    lv_obj_set_style_bg_color(box, kit_color(BUDDY_COLOR_BG), 0);
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(box, clicked, LV_EVENT_CLICKED, NULL);
    return box;
}
static lv_obj_t *centred(lv_obj_t *parent, int y, const lv_font_t *font, uint32_t ink)
{
    lv_obj_t *label = kit_text(parent, "", TEXT_X, y, TEXT_W, font, ink);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    return label;
}

/* Often enough that the bar runs smoothly; the card turns as it reaches the next shortcut. */
static void run_bar(lv_timer_t *timer)
{
    (void)timer;
    if (!side.on) return;
    /* While another app is open, the card waits and then gets its whole turn. */
    if (!lv_obj_is_visible(side.track)) { side.turned = lv_tick_get(); return; }
    if (lv_tick_elaps(side.turned) >= side.stay) {
        turn(TURN_MS);
        buddy_home_side_refresh();
    } else draw_bar();
}

void buddy_home_side_create(lv_obj_t *page)
{
    /* Under the clock, so a tap on it turns the side while its mascot can still be petted. */
    side.behind = panel(page, turn_clicked);
    lv_obj_move_background(side.behind);

    side.weather = panel(page, turn_clicked);
    lv_obj_set_style_bg_opa(side.weather, LV_OPA_COVER, 0);
    side.sky = kit_box(side.weather, 0, 26, SIDE_W, 400);
    side.city = centred(side.sky, 0, &buddy_language_font_24, BUDDY_COLOR_MUTED);
    side.mark = kit_box(side.sky, 74, 78, 84, 84);
    lv_obj_add_event_cb(side.mark, draw_mark, LV_EVENT_DRAW_MAIN, NULL);
    side.temperature = kit_text(side.sky, "--", 182, 70, 100, &buddy_clock_font, BUDDY_COLOR_TEXT);
    lv_label_set_long_mode(side.temperature, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(side.temperature, LV_SIZE_CONTENT);
    buddy_theme_numerals(side.temperature);
    side.unit = kit_text(side.sky, "", 300, 78, 60, &buddy_language_font_32, BUDDY_COLOR_MUTED);
    side.conditions = centred(side.sky, 176, &buddy_language_font_24, BUDDY_COLOR_TEXT);
    side.range = centred(side.sky, 212, &buddy_language_font_20, BUDDY_COLOR_MUTED);
    side.rain = centred(side.sky, 242, &buddy_language_font_20, BUDDY_COLOR_MUTED);
    for (unsigned i = 0; i < HOURS; ++i) {
        int x = TEXT_X + (int)i * 79;
        side.times[i] = kit_text(side.sky, "", x, 296, 76, &buddy_language_font_16, BUDDY_COLOR_MUTED);
        side.marks[i] = kit_box(side.sky, x + 24, 328, 28, 28);
        lv_obj_add_event_cb(side.marks[i], draw_mark, LV_EVENT_DRAW_MAIN, &side.hours[i]);
        side.degrees[i] = kit_text(side.sky, "", x, 368, 76, &buddy_language_font_20, BUDDY_COLOR_TEXT);
        lv_obj_set_style_text_align(side.times[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_align(side.degrees[i], LV_TEXT_ALIGN_CENTER, 0);
    }

    side.cats = panel(page, cats_clicked);
    lv_obj_set_style_bg_opa(side.cats, LV_OPA_COVER, 0);
    side.cat = lv_img_create(side.cats);
    lv_obj_set_pos(side.cat, TEXT_X + (TEXT_W - BUDDY_HOME_MASCOT_SIZE) / 2, CAT_Y);
    lv_img_set_antialias(side.cat, false);
    lv_obj_clear_flag(side.cat, LV_OBJ_FLAG_CLICKABLE);
    buddy_home_mascot_image(&side.frame, &side.pixels);
    side.feeding = centred(side.cats, 24, &buddy_language_font_24, BUDDY_COLOR_MUTED);
    side.person = centred(side.cats, 54, &buddy_language_font_48, BUDDY_COLOR_TEXT);
    /* One line: a long name ends in dots rather than running into the cat. */
    lv_obj_set_height(side.person, lv_font_get_line_height(&buddy_language_font_48));
    side.caption = centred(side.cats, 358, &buddy_language_font_20, BUDDY_COLOR_TEXT);
    side.hint = centred(side.cats, 394, &buddy_language_font_16, BUDDY_COLOR_MUTED);
    kit_set_label(side.hint, BT(BT_CATS_TAP_WHEN_FED));
    /* In the corner beside the feeding's name, away from the cat people tap. */
    lv_obj_t *caption;
    side.undo = kit_action_button(side.cats, BT(BT_CATS_UNDO), 20, 16, 136, 34, &caption);
    lv_obj_set_style_text_font(caption, &buddy_language_font_16, 0);
    lv_obj_set_ext_click_area(side.undo, 8);
    lv_obj_add_event_cb(side.undo, undo_clicked, LV_EVENT_CLICKED, NULL);

    side.lunch = panel(page, lunch_clicked);
    lv_obj_set_style_bg_opa(side.lunch, LV_OPA_COVER, 0);
    side.plate = kit_box(side.lunch, (SIDE_W - 56) / 2, 0, 56, 56);
    const buddy_app_def_t *lunch = buddy_apps_find_key("lunch");
    if (lunch) buddy_app_icon_create(side.plate, (buddy_app_t)lunch->id, 0, 0, 56);
    side.meal = centred(side.lunch, 0, &buddy_language_font_24, BUDDY_COLOR_MUTED);
    side.dishes = centred(side.lunch, 0, &buddy_language_font_32, BUDDY_COLOR_TEXT);
    lv_label_set_long_mode(side.dishes, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_line_space(side.dishes, 10, 0);
    side.aside = centred(side.lunch, 0, &buddy_language_font_20, BUDDY_COLOR_MUTED);
    lv_label_set_long_mode(side.aside, LV_LABEL_LONG_WRAP);

    side.track = kit_box(page, BAR_X, 0, BAR_W, 10);
    side.left = kit_box(page, BAR_X, 0, BAR_W, 10);
    lv_obj_t *bars[] = {side.track, side.left};
    for (unsigned i = 0; i < 2; ++i) {
        lv_obj_set_style_bg_opa(bars[i], LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(bars[i], kit_color(i ? BUDDY_COLOR_ACCENT : BUDDY_COLOR_RULE), 0);
        lv_obj_set_style_radius(bars[i], buddy_theme_round(2), 0);
        kit_visible(bars[i], false);
    }
    side.mood = BUDDY_MASCOT_IDLE;
    lv_timer_create(run_bar, BAR_MS, NULL);
}

void buddy_home_side_settings(bool on, const char *const *keys, const int *tops, unsigned count, int bottom)
{
    if (!side.cats) return;
    bool same = side.on == on && side.bottom == bottom;
    unsigned turns = 0;
    bool clock = false;
    /* A clock that is no shortcut still gets its turn, at the end. */
    for (unsigned i = 0; i <= count && turns < SIDE_COUNT; ++i) {
        side_t card = i < count ? side_of(keys[i]) : clock ? SIDE_COUNT : SIDE_CLOCK;
        if (card == SIDE_COUNT) continue;
        clock = clock || card == SIDE_CLOCK;
        int top = i < count ? tops[i] : bottom;
        same = same && turns < side.count && side.turns[turns].side == card && side.turns[turns].top == top;
        side.turns[turns].side = card;
        side.turns[turns++].top = top;
    }
    if (same && turns == side.count) return;
    side.on = on;
    side.count = turns;
    side.bottom = bottom;
    lv_obj_set_y(side.track, turns ? side.turns[0].top : 0);
    lv_obj_set_height(side.track, turns ? bottom - side.turns[0].top : 0);
    show_turn(0, TURN_MS);
}

void buddy_home_side_refresh(void)
{
    if (!side.on) return;
    refresh_weather();
    refresh_cats();
    refresh_lunch();
}

void buddy_home_side_tick(void)
{
    if (!side.on) return;
    if (side.cheering && lv_tick_elaps(side.mood_since) >= CHEER_MS) {
        side.cheering = false;
        refresh_cats();
    }
    if (showing() != SIDE_CATS) return;
    unsigned frame = (lv_tick_elaps(side.mood_since) / BUDDY_MASCOT_FRAME_MS) % BUDDY_MASCOT_FRAME_COUNT;
    buddy_home_mascot_draw(side.cat, &side.frame, side.pixels, &buddy_mascot_frames[side.mood][frame]);
}

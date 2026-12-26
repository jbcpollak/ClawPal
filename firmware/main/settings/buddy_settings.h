#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "esp_err.h"
#include "cJSON.h"

/* 10 adds the cased looks, Crab v2 and Crastudio; 11 adds the Printer app (bit 10), which older
 * settings gain as they load; 12 lets the cased looks leave off the case's frame; 13 adds the Pins
 * app (bit 11), which older settings gain as they load. 14 names apps by their keys instead of bits
 * and numbers: `apps_off` lists the apps switched off, so an app this display or the PC app adds
 * later is on without another schema. Older settings, including those saved by earlier firmware,
 * still parse, with every choice kept. */
#define BUDDY_SETTINGS_SCHEMA 14
/* Home dims to its darkest after this long untouched (`home_dim_seconds`, 0 never). The key is optional in
 * schema 14: a record without it, from earlier firmware or a PC app that doesn't know it, gets this default. */
#define BUDDY_HOME_DIM_DEFAULT_SECONDS 300
#define BUDDY_HOME_DIM_MIN_SECONDS 15
#define BUDDY_HOME_DIM_MAX_SECONDS 3600
#define BUDDY_HOME_SLOTS 5
/* An app's key: 1 to 15 characters of a-z, 0-9 and _ (buddy_app_def_t.key). */
#define BUDDY_APP_KEY_BYTES 16
/* The switched-off apps' keys, comma separated. */
#define BUDDY_APPS_OFF_BYTES 160
typedef struct {
    uint32_t revision;
    /* Every app not listed here is on, Home always; "timer,printer". Keys the display does not
     * know (an app it does not have yet) are kept, so they round-trip. */
    char apps_off[BUDDY_APPS_OFF_BYTES];
    uint8_t home_count;
    char home_order[BUDDY_HOME_SLOTS][BUDDY_APP_KEY_BYTES];
    /* The app shown while the PC is away; Home when that app is off or cannot be shown offline. */
    char offline_app[BUDDY_APP_KEY_BYTES];
    bool use_24h, weather_enabled, weather_fahrenheit;
    uint8_t dim_behavior, dim_brightness, night_start, night_end;
    uint8_t theme, accent; /* buddy_theme_id_t and buddy_accent_id_t */
    uint16_t dim_after_seconds;
    uint16_t home_dim_seconds; /* Home alone, untouched this long, dims to the darkest; 0 never */
    bool night_enabled;
    /* Optional in schema 14, off without them: only dim between sunset and sunrise where the weather is
     * for, a dimmed screen's first tap then only brightening it; and minutes past night_end's hour. */
    bool dim_by_sun;
    uint8_t night_end_minute;
    bool show_version; /* Home's footer names the firmware version */
    bool hide_frame; /* cased looks leave off the case: the frame around the screen and the rail along the bottom */
    char language[16];
    char city[64], timezone[128];
    double latitude, longitude;
} buddy_settings_t;

esp_err_t buddy_settings_init(void);
buddy_settings_t buddy_settings_get(void);
bool buddy_settings_parse(const cJSON *json, buddy_settings_t *out);
cJSON *buddy_settings_json(const buddy_settings_t *settings);
esp_err_t buddy_settings_save(const buddy_settings_t *settings);
/* The UI is built once per boot, so a different look needs a restart. */
bool buddy_settings_restart_needed(const buddy_settings_t *settings);

/* Displays set up for the cats before Home showed the feeding opened the Cats app by themselves; now Home
 * is their screen. Changes nothing unless the settings are exactly that setup's. */
void buddy_settings_cats_on_home(buddy_settings_t *settings);
/* Moves a cats display that still has the hours it was first set up with to dimming by the sun and going dark from
 * midnight to 6:30, and puts the lunch among its shortcuts. Changes nothing on any other. */
void buddy_settings_cats_by_sun(buddy_settings_t *settings);

/* Whether a comma-separated key list holds `key`. */
static inline bool buddy_settings_list_has(const char *list, const char *key)
{
    size_t length = strlen(key);
    for (const char *p = list; length && *p; ) {
        const char *end = strchr(p, ',');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        if (n == length && strncmp(p, key, n) == 0) return true;
        if (!end) break;
        p = end + 1;
    }
    return false;
}
/* Whether the user left this app switched on; Home always is. */
static inline bool buddy_settings_app_on(const buddy_settings_t *settings, const char *key)
{
    return key && (strcmp(key, "home") == 0 || !buddy_settings_list_has(settings->apps_off, key));
}
/* Puts Lunch Menu under Cat Schedule among Home's shortcuts, if there is room; false when nothing changed. */
static inline bool buddy_settings_lunch_on_home(buddy_settings_t *settings)
{
    unsigned at = BUDDY_HOME_SLOTS;
    for (unsigned i = 0; i < settings->home_count; ++i) {
        if (!strcmp(settings->home_order[i], "lunch")) return false;
        if (!strcmp(settings->home_order[i], "cats")) at = i + 1;
    }
    if (at == BUDDY_HOME_SLOTS || settings->home_count >= BUDDY_HOME_SLOTS || !buddy_settings_app_on(settings, "lunch")) return false;
    memmove(settings->home_order[at + 1], settings->home_order[at], (settings->home_count - at) * sizeof(settings->home_order[0]));
    memset(settings->home_order[at], 0, sizeof(settings->home_order[at]));
    strcpy(settings->home_order[at], "lunch");
    ++settings->home_count;
    return true;
}

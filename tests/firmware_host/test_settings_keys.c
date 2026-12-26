/* Settings schema 14: apps by key. Included from test_parsers.c after its settings helpers.
 * Every schema from 2 to 13 must keep each choice exactly, or a flash resets someone's settings. */

static const char *const legacy_app_keys[] = { "pc_monitor", "clock", "music", "timer", "codex", "home", "weather",
    "claude", "shortcuts", "audio", "printer", "pins" };

/* The bits each schema could name, and the apps it gains switched on because they came later. */
static int schema_mask(int schema)
{
    return schema == 2 ? 63 : schema < 6 ? 127 : schema < 8 ? 255 : schema < 9 ? 511 : schema < 11 ? 1023 : schema < 13 ? 2047 : 4095;
}

static int schema_gains(int schema)
{
    return (schema == 2 ? 64 : 0) | (schema < 6 ? 128 : 0) | (schema < 8 ? 256 : 0) | (schema < 9 ? 512 : 0) |
           (schema < 11 ? 1024 : 0) | (schema < 13 ? 2048 : 0);
}

/* A schema 2-13 payload with Home's shortcuts and the offline app by number. */
static bool legacy_settings(int schema, int apps, const int *order, unsigned count, int offline, buddy_settings_t *out)
{
    char numbers[64] = "";
    for (unsigned i = 0; i < count; ++i) snprintf(numbers + strlen(numbers), sizeof(numbers) - strlen(numbers), "%s%d", i ? "," : "", order[i]);
    const char *look = schema >= 12 ? ",\"theme\":\"crab\",\"accent\":\"champagne\",\"show_version\":false,\"hide_frame\":false" :
                       schema >= 9 ? ",\"theme\":\"crab\",\"accent\":\"champagne\",\"show_version\":false" :
                       schema >= 7 ? ",\"theme\":\"crab\",\"accent\":\"champagne\"" : "";
    char screen[256] = "", json[1600];
    if (schema >= 3) snprintf(screen, sizeof(screen), ",\"dim_behavior\":1,\"dim_after_seconds\":60,\"dim_brightness\":40,"
        "\"night_enabled\":true,\"night_start\":1,\"night_end\":10,\"offline_app\":%d", offline);
    snprintf(json, sizeof(json),
        "{\"schema\":%d,\"enabled_apps\":%d,\"home_order\":[%s],\"use_24h\":true,\"weather_enabled\":true,"
        "\"city\":\"Warsaw\",\"latitude\":52.2,\"longitude\":21.0,\"timezone\":\"UTC0\"%s%s%s%s}",
        schema, apps, numbers, schema >= 4 ? ",\"language\":\"pl\"" : "", schema >= 5 ? ",\"weather_fahrenheit\":true" : "", look, screen);
    cJSON *root = cJSON_Parse(json);
    buddy_settings_t value;
    bool valid = root && buddy_settings_parse(root, out ? out : &value);
    cJSON_Delete(root);
    return valid;
}

/* A schema 14 payload; the three app fields are given as JSON. */
static bool key_settings(const char *apps_off, const char *home_order, const char *offline, buddy_settings_t *out)
{
    char json[1600];
    snprintf(json, sizeof(json),
        "{\"schema\":14,\"apps_off\":%s,\"home_order\":%s,\"offline_app\":%s,\"use_24h\":true,\"weather_enabled\":true,"
        "\"city\":\"Warsaw\",\"latitude\":52.2,\"longitude\":21.0,\"timezone\":\"UTC0\",\"language\":\"en\","
        "\"weather_fahrenheit\":false,\"dim_behavior\":1,\"dim_after_seconds\":60,\"dim_brightness\":40,"
        "\"theme\":\"crab\",\"accent\":\"champagne\",\"show_version\":false,\"hide_frame\":false,"
        "\"night_enabled\":true,\"night_start\":1,\"night_end\":10}", apps_off, home_order, offline);
    cJSON *root = cJSON_Parse(json);
    buddy_settings_t value;
    bool valid = root && buddy_settings_parse(root, out ? out : &value);
    cJSON_Delete(root);
    return valid;
}

/* A schema 14 payload with Home's dimming given as JSON (NULL leaves the key out). */
static bool home_dim_settings(const char *seconds, buddy_settings_t *out)
{
    char field[64] = "", json[1600];
    if (seconds) snprintf(field, sizeof(field), "\"home_dim_seconds\":%s,", seconds);
    snprintf(json, sizeof(json),
        "{\"schema\":14,\"apps_off\":[],\"home_order\":[],\"offline_app\":\"clock\",\"use_24h\":true,\"weather_enabled\":true,"
        "\"city\":\"Warsaw\",\"latitude\":52.2,\"longitude\":21.0,\"timezone\":\"UTC0\",\"language\":\"en\","
        "\"weather_fahrenheit\":false,\"dim_behavior\":1,\"dim_after_seconds\":60,\"dim_brightness\":40,%s"
        "\"theme\":\"crab\",\"accent\":\"champagne\",\"show_version\":false,\"hide_frame\":false,"
        "\"night_enabled\":true,\"night_start\":1,\"night_end\":10}", field);
    cJSON *root = cJSON_Parse(json);
    buddy_settings_t value;
    bool valid = root && buddy_settings_parse(root, out ? out : &value);
    cJSON_Delete(root);
    return valid;
}

/* The parsed choices equal what the old bits and numbers said. */
static bool keeps_choices(const buddy_settings_t *s, int enabled, const int *order, unsigned count, int offline)
{
    for (unsigned app = 0; app < 12; ++app)
        if (buddy_settings_app_on(s, legacy_app_keys[app]) != ((enabled & (1 << app)) != 0)) return false;
    if (s->home_count != count) return false;
    for (unsigned i = 0; i < count; ++i) if (strcmp(s->home_order[i], legacy_app_keys[order[i]])) return false;
    return strcmp(s->offline_app, legacy_app_keys[offline]) == 0;
}

/* Saved again (always as schema 14) and read back, nothing changes. */
static bool round_trips(const buddy_settings_t *s)
{
    cJSON *json = buddy_settings_json(s);
    const cJSON *schema = cJSON_GetObjectItemCaseSensitive(json, "schema");
    buddy_settings_t again;
    bool same = json && cJSON_IsNumber(schema) && schema->valueint == 14 && !cJSON_GetObjectItemCaseSensitive(json, "enabled_apps") &&
        buddy_settings_parse(json, &again) && !strcmp(again.apps_off, s->apps_off) && again.home_count == s->home_count &&
        !strcmp(again.offline_app, s->offline_app) && !strcmp(again.language, s->language) &&
        again.weather_fahrenheit == s->weather_fahrenheit && again.theme == s->theme &&
        again.home_dim_seconds == s->home_dim_seconds && again.dim_by_sun == s->dim_by_sun && again.night_end_minute == s->night_end_minute;
    for (unsigned i = 0; same && i < s->home_count; ++i) same = !strcmp(again.home_order[i], s->home_order[i]);
    cJSON_Delete(json);
    return same;
}

/* A display set up for the cats before Home showed the feeding moves to Home; any other is left alone. */
static void cats_on_home_checks(void)
{
    buddy_settings_t cats = {.home_count = 5, .home_order = {"cats", "weather", "clock", "timer", "wifi"}, .offline_app = "cats", .home_dim_seconds = 300};
    buddy_settings_t other = cats, before;
    strcpy(other.home_order[4], "pins");
    before = other;
    buddy_settings_cats_on_home(&other);
    check(memcmp(&other, &before, sizeof(other)) == 0, "other Home shortcuts are left alone");
    buddy_settings_cats_on_home(&cats);
    check(cats.home_count == 3 && !strcmp(cats.offline_app, "home") && cats.home_dim_seconds == 0 && !strcmp(cats.home_order[2], "clock"), "the cats' first setup moves to Home");
    cJSON *json = buddy_settings_json(&cats);
    check(json && !strcmp(cJSON_GetStringValue(cJSON_GetObjectItem(json, "offline_app")), "home"), "Home is a setting the display can keep");
    cJSON_Delete(json);
}

/* The first hours a cats display had give way to the sun's; hours anyone chose stay. */
static void cats_by_sun_checks(void)
{
    buddy_settings_t cats = {.home_count = 3, .home_order = {"cats", "weather", "clock"}, .offline_app = "home", .dim_behavior = 1, .dim_after_seconds = 300,
        .dim_brightness = 40, .night_enabled = true, .night_start = 23, .night_end = 5, .city = "Weather", .timezone = "UTC0", .language = "en"};
    buddy_settings_t chosen = cats, before;
    chosen.night_end = 7; before = chosen;
    buddy_settings_cats_by_sun(&chosen);
    check(memcmp(&chosen, &before, sizeof(before)) == 0, "chosen night hours are left alone");
    buddy_settings_cats_by_sun(&cats);
    check(cats.dim_by_sun && cats.dim_after_seconds == 60 && cats.night_start == 0 && cats.night_end == 6 && cats.night_end_minute == 30, "a cats display dims by the sun, dark from midnight to 6:30");
    check(cats.home_count == 4 && !strcmp(cats.home_order[1], "lunch") && !strcmp(cats.home_order[2], "weather") && !strcmp(cats.home_order[3], "clock"), "the lunch joins its shortcuts");
    check(round_trips(&cats), "dimming by the sun is kept");
    before = cats; buddy_settings_cats_by_sun(&cats);
    check(memcmp(&cats, &before, sizeof(before)) == 0 && !buddy_settings_lunch_on_home(&cats), "moving again changes nothing");

    /* New York's sunrise and sunset that day are 7:18 and 16:33 (UTC-5). */
    const int64_t day = 1798174800; /* 2026-12-25 00:00 there */
    check(!buddy_sun_up(40.71, -74.01, day + 7 * 3600 + 14 * 60) && buddy_sun_up(40.71, -74.01, day + 7 * 3600 + 22 * 60) &&
          buddy_sun_up(40.71, -74.01, day + 16 * 3600 + 29 * 60) && !buddy_sun_up(40.71, -74.01, day + 16 * 3600 + 37 * 60), "sunrise and sunset in winter");
    /* 21 June 2026 (UTC-4): 5:25 and 20:31. */
    const int64_t june = 1782014400;
    check(!buddy_sun_up(40.71, -74.01, june + 5 * 3600 + 21 * 60) && buddy_sun_up(40.71, -74.01, june + 5 * 3600 + 29 * 60) &&
          buddy_sun_up(40.71, -74.01, june + 20 * 3600 + 27 * 60) && !buddy_sun_up(40.71, -74.01, june + 20 * 3600 + 35 * 60), "and in summer");
    check(buddy_sun_up(78.2, 15.6, june) && !buddy_sun_up(78.2, 15.6, day), "midnight sun and polar night");
}

static void key_settings_checks(void)
{
    cats_on_home_checks();
    cats_by_sun_checks();
    buddy_settings_t parsed;
    /* Every old schema, with every app it could name switched off one at a time, and all on. */
    bool all = true, trips = true;
    unsigned cases = 0;
    for (int schema = 2; schema <= 13; ++schema) {
        const int mask = schema_mask(schema), order[] = { 0, 4 }, offline = schema < 3 || schema % 2 ? 1 : schema < 6 ? 6 : 7;
        for (int off = -1; off < 12; ++off) {
            if (off == 5 || (off >= 0 && !(mask & (1 << off)))) continue;
            int apps = off < 0 ? mask : mask & ~(1 << off);
            /* Home's shortcuts must be switched on; keep the default pair unless one is off. */
            const int *home = order; unsigned count = (off == 0 || off == 4) ? 0 : 2;
            ++cases;
            bool ok = legacy_settings(schema, apps, home, count, offline, &parsed) &&
                keeps_choices(&parsed, apps | schema_gains(schema), home, count, schema >= 3 ? offline : 1);
            if (!ok) printf("  schema %d apps %d did not keep its choices\n", schema, apps);
            all = all && ok;
            trips = trips && ok && round_trips(&parsed);
        }
    }
    check(all && cases > 100, "every schema from 2 to 13 keeps each app's switch, Home's shortcuts and the offline app");
    check(trips, "old settings saved again as schema 14 read back unchanged");
    {
        const int order[] = { 11, 10, 9, 8, 7 };
        check(legacy_settings(13, 4095 & ~8, order, 5, 7, &parsed) && keeps_choices(&parsed, 4095 & ~8, order, 5, 7) && round_trips(&parsed),
              "schema 13 with five shortcuts and the Timer off keeps them all");
        check(!strcmp(parsed.apps_off, "timer") && !strcmp(parsed.language, "pl") && parsed.weather_fahrenheit,
              "schema 13 lists only the app switched off and keeps the rest of its choices");
    }
    check(legacy_settings(2, 63, (const int[]){ 0, 4 }, 2, 1, &parsed) && parsed.home_count == 2 && !strcmp(parsed.offline_app, "clock"),
          "schema 2 settings keep their shortcuts and show the Clock while the PC is away");
    check(!legacy_settings(13, 4095, (const int[]){ 0, 0 }, 2, 1, NULL), "old settings cannot repeat a shortcut");
    check(!legacy_settings(13, 4095 & ~8, (const int[]){ 3 }, 1, 1, NULL), "old settings cannot put a switched-off app on Home");

    /* Schema 14 itself. */
    check(key_settings("[]", "[\"pc_monitor\",\"codex\",\"claude\",\"music\",\"clock\"]", "\"clock\"", &parsed) && !parsed.apps_off[0] &&
          parsed.home_count == 5 && !strcmp(parsed.home_order[4], "clock") && round_trips(&parsed), "schema 14 settings parse and round-trip");
    check(key_settings("[\"timer\",\"printer\"]", "[\"pins\"]", "\"weather\"", &parsed) && !buddy_settings_app_on(&parsed, "timer") &&
          !buddy_settings_app_on(&parsed, "printer") && buddy_settings_app_on(&parsed, "pins") && !strcmp(parsed.offline_app, "weather"),
          "schema 14 switches apps off by key");
    check(buddy_settings_app_on(&parsed, "notes") && buddy_settings_app_on(&parsed, "home"),
          "an app the settings have never seen is on, and Home always is");
    check(buddy_settings_app_on(&parsed, "time") && buddy_settings_app_on(&parsed, "printers") && !buddy_settings_app_on(&parsed, "timer"), "keys match whole names only");
    check(key_settings("[\"future_app\"]", "[]", "\"clock\"", &parsed) && !buddy_settings_app_on(&parsed, "future_app") && round_trips(&parsed),
          "keys of apps this display does not have are kept");
    check(key_settings("[]", "[\"future_app\"]", "\"future_app\"", &parsed) && !strcmp(parsed.home_order[0], "future_app"),
          "Home and the offline app may name an app this display does not have yet");
    check(!key_settings("[\"home\"]", "[]", "\"clock\"", NULL), "Home cannot be switched off");
    check(!key_settings("[\"Timer\"]", "[]", "\"clock\"", NULL), "keys are lower case");
    check(!key_settings("[\"pc-monitor\"]", "[]", "\"clock\"", NULL), "keys use letters, digits and underscores only");
    check(!key_settings("[\"a_very_long_app_key\"]", "[]", "\"clock\"", NULL), "keys are at most 15 characters");
    check(!key_settings("[\"\"]", "[]", "\"clock\"", NULL), "an empty key is rejected");
    check(!key_settings("[\"timer\",\"timer\"]", "[]", "\"clock\"", NULL), "an app is switched off once");
    check(!key_settings("[1]", "[]", "\"clock\"", NULL), "apps are named, not numbered");
    check(!key_settings("[]", "[0,4]", "\"clock\"", NULL), "Home's shortcuts are named too");
    check(!key_settings("[]", "[]", "1", NULL), "the offline app is named too");
    check(!key_settings("\"timer\"", "[]", "\"clock\"", NULL), "switched-off apps are a list");
    check(!key_settings("[\"timer\"]", "[\"timer\"]", "\"clock\"", NULL), "a switched-off app cannot sit on Home");
    check(!key_settings("[]", "[\"clock\",\"clock\"]", "\"clock\"", NULL), "a shortcut appears once");
    check(!key_settings("[]", "[\"home\"]", "\"clock\"", NULL), "Home is not its own shortcut");
    check(!key_settings("[]", "[\"a\",\"b\",\"c\",\"d\",\"e\",\"f\"]", "\"clock\"", NULL), "Home has five shortcuts at most");
    {
        char many[512] = "[";
        for (int i = 0; i < 24; ++i) snprintf(many + strlen(many), sizeof(many) - strlen(many), "%s\"app_number_%02d\"", i ? "," : "", i);
        strcat(many, "]");
        check(!key_settings(many, "[]", "\"clock\"", NULL), "more switched-off apps than the display can keep are rejected, not cut");
    }
    /* Home's dimming: optional, five minutes when left out, 0 for never. */
    check(home_dim_settings(NULL, &parsed) && parsed.home_dim_seconds == 300 && round_trips(&parsed),
          "settings without home_dim_seconds dim Home after five minutes");
    check(legacy_settings(13, 4095, (const int[]){ 0 }, 1, 1, &parsed) && parsed.home_dim_seconds == 300,
          "settings saved by older firmware dim Home after five minutes");
    check(home_dim_settings("0", &parsed) && parsed.home_dim_seconds == 0 && round_trips(&parsed), "0 never dims Home");
    check(home_dim_settings("600", &parsed) && parsed.home_dim_seconds == 600 && round_trips(&parsed), "Home's delay is kept");
    check(home_dim_settings("15", NULL) && home_dim_settings("3600", NULL), "Home's delay runs from 15 seconds to an hour");
    check(!home_dim_settings("14", NULL) && !home_dim_settings("3601", NULL) && !home_dim_settings("-1", NULL) &&
          !home_dim_settings("60.5", NULL) && !home_dim_settings("\"300\"", NULL) && !home_dim_settings("null", NULL),
          "a delay out of range or not a whole number is rejected");
    {
        /* A schema 14 payload without its app fields is not mistaken for an old one. */
        cJSON *json = cJSON_Parse("{\"schema\":14,\"enabled_apps\":4095,\"home_order\":[0],\"use_24h\":true,\"weather_enabled\":true,"
            "\"city\":\"W\",\"latitude\":1,\"longitude\":2,\"timezone\":\"UTC0\",\"language\":\"en\",\"weather_fahrenheit\":false,"
            "\"dim_behavior\":1,\"dim_after_seconds\":60,\"dim_brightness\":40,\"theme\":\"crab\",\"accent\":\"champagne\",\"show_version\":false,"
            "\"hide_frame\":false,\"night_enabled\":true,\"night_start\":1,\"night_end\":10,\"offline_app\":1}");
        check(json && !buddy_settings_parse(json, &parsed), "schema 14 needs apps_off and named shortcuts");
        cJSON_Delete(json);
    }
}

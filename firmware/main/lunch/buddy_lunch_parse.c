#include "buddy_lunch_parse.h"
#include "cJSON.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A month is far more JSON than the display's internal memory could hold as a tree, so the answer's
 * list is walked and only one entry at a time is parsed. */
#define ENTRY_DEPTH 12u
#define RAW_ITEMS 16u
#define MONTH_DAYS 31u

typedef struct {
    int32_t date;
    bool off;
    unsigned count;
    char items[RAW_ITEMS][BUDDY_LUNCH_TEXT_BYTES];
} raw_day_t;

/* The end of the object or list that starts at `at`; NULL when it is cut short or nested too deep. */
static const char *span(const char *at, const char *end)
{
    unsigned depth = 0;
    bool quoted = false;
    for (; at < end; ++at) {
        if (quoted) {
            if (*at == '\\') ++at;
            else if (*at == '"') quoted = false;
        } else if (*at == '"') quoted = true;
        else if (*at == '{' || *at == '[') { if (++depth > ENTRY_DEPTH) return NULL; }
        else if (*at == '}' || *at == ']') { if (--depth == 0) return at + 1; }
    }
    return NULL;
}

static const char *space(const char *at, const char *end) { while (at < end && isspace((unsigned char)*at)) ++at; return at; }

/* The first entry of {"data":[...]}, or NULL. */
static const char *entries(const char *body, const char *end)
{
    static const char key[] = "\"data\"";
    const char *at = space(body, end);
    if (at == end || *at++ != '{') return NULL;
    at = space(at, end);
    if ((size_t)(end - at) < sizeof(key) || memcmp(at, key, sizeof(key) - 1)) return NULL;
    at = space(at + sizeof(key) - 1, end);
    if (at == end || *at++ != ':') return NULL;
    at = space(at, end);
    return at < end && *at == '[' ? at + 1 : NULL;
}

/* Parses the entry at *at and moves past it. NULL at the list's end, or with *bad on a broken one. */
static cJSON *next_entry(const char **at, const char *end, bool *bad)
{
    const char *from = space(*at, end);
    if (from < end && *from == ',') from = space(from + 1, end);
    if (from < end && *from == ']') return NULL;
    const char *to = from < end && *from == '{' ? span(from, end) : NULL;
    cJSON *entry = to ? cJSON_ParseWithLength(from, (size_t)(to - from)) : NULL;
    if (!entry) { *bad = true; return NULL; }
    *at = to;
    return entry;
}

static const char *string_of(const cJSON *object, const char *key)
{
    const cJSON *value = cJSON_GetObjectItemCaseSensitive(object, key);
    return cJSON_IsString(value) ? value->valuestring : "";
}
static uint32_t id_of(const cJSON *object)
{
    const cJSON *value = cJSON_GetObjectItemCaseSensitive(object, "id");
    return cJSON_IsNumber(value) && value->valuedouble >= 1 && value->valuedouble <= 2147483647.0 ? (uint32_t)value->valuedouble : 0;
}

/* Copies text the display's fonts can draw (Latin letters and curly quotes), with single spaces, whole characters only. */
static void clean(char *out, size_t size, const char *text)
{
    size_t used = 0;
    const unsigned char *in = (const unsigned char *)text;
    while (*in) {
        unsigned length = *in < 0x80 ? 1 : *in >= 0xC2 && *in < 0xE0 ? 2 : *in >= 0xE0 && *in < 0xF0 ? 3 : *in >= 0xF0 && *in < 0xF5 ? 4 : 1;
        for (unsigned i = 1; i < length; ++i) if ((in[i] & 0xC0) != 0x80) { length = i; break; }
        bool blank = *in <= ' ' || (length == 2 && in[0] == 0xC2 && in[1] == 0xA0);
        /* U+00A1 to U+017F, and the dashes and quotes of U+2013 to U+201D. */
        bool drawn = (length == 1 && *in > ' ' && *in < 0x7F) || (length == 2 && (in[0] > 0xC2 || in[1] > 0xA0) && in[0] < 0xC6) ||
                     (length == 3 && in[0] == 0xE2 && in[1] == 0x80 && (in[2] == 0x93 || in[2] == 0x94 || in[2] == 0x98 || in[2] == 0x99 || in[2] == 0x9C || in[2] == 0x9D));
        if (blank && used && out[used - 1] != ' ' && used + 1 < size) out[used++] = ' ';
        else if (drawn) {
            if (used + length >= size) break;
            memcpy(out + used, in, length);
            used += length;
        }
        in += length;
    }
    while (used && out[used - 1] == ' ') --used;
    out[used] = '\0';
}

bool buddy_lunch_parse_schools(const char *body, size_t length, buddy_lunch_school_t *schools, unsigned max, unsigned *count)
{
    const char *end = body + length, *at = entries(body, end);
    bool bad = !at;
    cJSON *entry;
    *count = 0;
    while (!bad && *count < max && (entry = next_entry(&at, end, &bad))) {
        buddy_lunch_school_t *school = &schools[*count];
        school->id = id_of(entry);
        clean(school->name, sizeof(school->name), string_of(entry, "name"));
        if (school->id && school->name[0]) ++*count;
        cJSON_Delete(entry);
    }
    return !bad;
}

bool buddy_lunch_parse_menus(const char *body, size_t length, const int32_t months[2], uint32_t *menu, bool published[2])
{
    const char *end = body + length, *at = entries(body, end);
    bool bad = !at;
    int best = 0;
    cJSON *entry;
    *menu = 0; published[0] = published[1] = false;
    while (!bad && (entry = next_entry(&at, end, &bad))) {
        const cJSON *type = cJSON_GetObjectItemCaseSensitive(entry, "meal_type_id"), *month;
        bool has[2] = {false, false};
        cJSON_ArrayForEach(month, cJSON_GetObjectItemCaseSensitive(entry, "published_months")) {
            int year, number;
            if (!cJSON_IsString(month) || sscanf(month->valuestring, "%4d-%2d", &year, &number) != 2) continue;
            for (unsigned i = 0; i < 2; ++i) has[i] = has[i] || year * 100 + number == months[i];
        }
        /* 2 is lunch. A school may keep last year's menu listed, so the one with this month wins. */
        int score = cJSON_IsNumber(type) && type->valuedouble == 2 ? 1 + 2 * has[0] + has[1] : 0;
        if (score > best && id_of(entry)) { best = score; *menu = id_of(entry); published[0] = has[0]; published[1] = has[1]; }
        cJSON_Delete(entry);
    }
    return !bad;
}

static bool says_entree(const char *name)
{
    char lower[BUDDY_LUNCH_TEXT_BYTES];
    size_t i = 0;
    for (; name[i] && i + 1 < sizeof(lower); ++i) lower[i] = (char)tolower((unsigned char)name[i]);
    lower[i] = '\0';
    return strstr(lower, "entree") || strstr(lower, "entr\xc3\xa9" "e");
}

static bool has_item(const raw_day_t *day, const char *name)
{
    for (unsigned i = 0; i < day->count; ++i) if (!strcmp(day->items[i], name)) return true;
    return false;
}

/* The dishes under "Entree", or under the first heading of a menu without one. */
static void read_dishes(const cJSON *shown, raw_day_t *day)
{
    const cJSON *item;
    bool any = false, wanted = true;
    unsigned heading = 0;
    cJSON_ArrayForEach(item, shown) any = any || (!strcmp(string_of(item, "type"), "category") && says_entree(string_of(item, "name")));
    if (any) wanted = false;
    cJSON_ArrayForEach(item, shown) {
        const char *type = string_of(item, "type"), *name = string_of(item, "name");
        if (!strcmp(type, "category")) wanted = any ? says_entree(name) : ++heading == 1;
        else if (wanted && !strcmp(type, "recipe") && day->count < RAW_ITEMS) {
            clean(day->items[day->count], sizeof(day->items[0]), name);
            if (day->items[day->count][0] && !has_item(day, day->items[day->count])) ++day->count;
        }
    }
}

static bool read_day(const cJSON *entry, raw_day_t *day)
{
    int year, month, date;
    memset(day, 0, sizeof(*day));
    if (sscanf(string_of(entry, "day"), "%4d-%2d-%2d", &year, &month, &date) != 3 || year < 2000 || month < 1 || month > 12 || date < 1 || date > 31) return false;
    day->date = year * 10000 + month * 100 + date;
    /* The day's menu is JSON inside a string. */
    const cJSON *setting = cJSON_GetObjectItemCaseSensitive(entry, "setting");
    cJSON *inner = NULL;
    if (cJSON_IsString(setting)) {
        const char *text = setting->valuestring, *end = text + strlen(text), *start = space(text, end);
        const char *to = start < end && *start == '{' ? span(start, end) : NULL;
        setting = inner = to ? cJSON_ParseWithLength(start, (size_t)(to - start)) : NULL;
    }
    if (!cJSON_IsObject(setting)) { cJSON_Delete(inner); return false; }
    const cJSON *off = cJSON_GetObjectItemCaseSensitive(setting, "days_off"), *status = cJSON_GetObjectItemCaseSensitive(off, "status");
    if (cJSON_IsObject(off) && (cJSON_IsTrue(status) || (cJSON_IsNumber(status) && status->valuedouble != 0))) {
        day->off = true;
        day->count = 1;
        clean(day->items[0], sizeof(day->items[0]), string_of(off, "description"));
    } else read_dishes(cJSON_GetObjectItemCaseSensitive(setting, "current_display"), day);
    cJSON_Delete(inner);
    return true;
}

/* Keeps the days in order; a day already there is replaced. */
static buddy_lunch_day_t *place_for(buddy_lunch_menu_t *menu, int32_t date)
{
    unsigned at = 0;
    while (at < menu->count && menu->days[at].date < date) ++at;
    if (at < menu->count && menu->days[at].date == date) return &menu->days[at];
    if (menu->count == BUDDY_LUNCH_DAYS) return NULL;
    memmove(&menu->days[at + 1], &menu->days[at], (menu->count - at) * sizeof(menu->days[0]));
    ++menu->count;
    return &menu->days[at];
}

bool buddy_lunch_parse_month(const char *body, size_t length, buddy_lunch_menu_t *menu)
{
    const char *end = body + length, *at = entries(body, end);
    raw_day_t *days = at ? malloc(MONTH_DAYS * sizeof(*days)) : NULL;
    if (!days) return false;
    bool bad = false;
    unsigned count = 0, serving = 0;
    cJSON *entry;
    while (count < MONTH_DAYS && (entry = next_entry(&at, end, &bad))) {
        if (read_day(entry, &days[count])) {
            serving += !days[count].off && days[count].count;
            ++count;
        }
        cJSON_Delete(entry);
    }
    for (unsigned i = 0; !bad && i < count; ++i) {
        const raw_day_t *raw = &days[i];
        buddy_lunch_day_t *day = place_for(menu, raw->date);
        if (!day) break;
        memset(day, 0, sizeof(*day));
        day->date = raw->date;
        day->off = raw->off;
        /* First without what more than half the days serve; when that leaves nothing, with it. */
        for (int usual = 0; usual < 2 && !day->count; ++usual) {
            day->usual = usual;
            for (unsigned n = 0; n < raw->count && day->count < BUDDY_LUNCH_ITEMS; ++n) {
                unsigned times = 0;
                for (unsigned other = 0; !raw->off && !usual && other < count; ++other) times += !days[other].off && has_item(&days[other], raw->items[n]);
                if (serving >= 4 && times * 2 > serving) continue;
                strcpy(day->items[day->count++], raw->items[n]);
            }
        }
        if (day->off || !day->count) day->usual = false;
    }
    free(days);
    return !bad;
}

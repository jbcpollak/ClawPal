/* Keeps this month's lunches, and the next one's towards the month's end, for the school chosen on
 * the display. MySchoolMenus has no documented interface; these are the addresses its own page reads. */
#include "buddy_lunch_fetch.h"
#include "buddy_lunch_parse.h"
#include "buddy_settings.h"
#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HOST "https://menus.healthepro.com/api/organizations/"
#define REFRESH_US (6LL * 60 * 60 * 1000000)
/* A failed fetch is tried again after 30 seconds, then twice as long each time, up to half an hour. */
#define RETRY_FIRST_US (30LL * 1000000)
#define RETRY_LAST_US (30LL * 60 * 1000000)
/* From this day on the next month is fetched too. */
#define NEXT_MONTH_FROM 15

static const char *TAG = "buddy_lunch";
static SemaphoreHandle_t lock;
static buddy_lunch_place_t place;
static buddy_lunch_menu_t *menu;
static buddy_lunch_state_t menu_state, schools_state;
static buddy_lunch_school_t *schools;
static unsigned school_count;
static uint32_t wanted_district, revision, chosen;

static void take(void) { xSemaphoreTake(lock, portMAX_DELAY); }
static void give(void) { xSemaphoreGive(lock); }

esp_err_t buddy_lunch_init(void)
{
    lock = xSemaphoreCreateMutex();
    menu = heap_caps_calloc(1, sizeof(*menu), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    schools = heap_caps_calloc(BUDDY_LUNCH_SCHOOLS, sizeof(*schools), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!lock || !menu || !schools) return ESP_ERR_NO_MEM;
    nvs_handle_t nvs;
    if (nvs_open("lunch", NVS_READONLY, &nvs) != ESP_OK) return ESP_OK;
    buddy_lunch_place_t saved;
    size_t size = sizeof(saved);
    if (nvs_get_blob(nvs, "place", &saved, &size) == ESP_OK && size == sizeof(saved) && saved.district && saved.school.id &&
        memchr(saved.school.name, '\0', sizeof(saved.school.name))) place = saved;
    nvs_close(nvs);
    return ESP_OK;
}

bool buddy_lunch_place(buddy_lunch_place_t *out)
{
    take(); *out = place; give();
    return out->school.id != 0;
}

bool buddy_lunch_choose(const buddy_lunch_place_t *choice)
{
    nvs_handle_t nvs;
    esp_err_t error = nvs_open("lunch", NVS_READWRITE, &nvs);
    if (error == ESP_OK) {
        error = nvs_set_blob(nvs, "place", choice, sizeof(*choice));
        if (error == ESP_OK) error = nvs_commit(nvs);
        nvs_close(nvs);
    }
    if (error != ESP_OK) { ESP_LOGE(TAG, "Saving failed: %s", esp_err_to_name(error)); return false; }
    take();
    place = *choice; ++chosen; ++revision;
    menu->count = 0; menu_state = BUDDY_LUNCH_WAITING;
    give();
    return true;
}

void buddy_lunch_find_schools(uint32_t district)
{
    take(); wanted_district = district; school_count = 0; schools_state = BUDDY_LUNCH_WAITING; ++revision; give();
}

buddy_lunch_state_t buddy_lunch_schools(buddy_lunch_school_t *out, unsigned max, unsigned *count)
{
    take();
    *count = school_count < max ? school_count : max;
    memcpy(out, schools, *count * sizeof(*out));
    buddy_lunch_state_t state = schools_state;
    give();
    return state;
}

uint32_t buddy_lunch_revision(void) { take(); uint32_t now = revision; give(); return now; }

buddy_lunch_state_t buddy_lunch_days(int32_t date, buddy_lunch_day_t *out, unsigned max, unsigned *count)
{
    *count = 0;
    take();
    for (unsigned i = 0; i < menu->count && *count < max; ++i) if (menu->days[i].date >= date) out[(*count)++] = menu->days[i];
    buddy_lunch_state_t state = menu_state;
    give();
    return state;
}

/* The answer's length, -1 without one, or -2 when the service says there is no such thing. */
static int fetch(const char *path, char *body)
{
    char url[160], user_agent[64];
    snprintf(url, sizeof(url), HOST "%s", path);
    snprintf(user_agent, sizeof(user_agent), "ClawPal/%s (desk lunch menu)", esp_app_get_description()->version);
    const esp_http_client_config_t config = {
        .url = url, .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 10000,
        .buffer_size = 1024, .buffer_size_tx = 1024, .disable_auto_redirect = true, .user_agent = user_agent,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return -1;
    int bytes = -1, status = 0;
    esp_err_t error = esp_http_client_set_header(client, "Accept", "application/json");
    if (error == ESP_OK) error = esp_http_client_open(client, 0);
    if (error == ESP_OK && esp_http_client_fetch_headers(client) < BUDDY_LUNCH_RESPONSE_CAPACITY && (status = esp_http_client_get_status_code(client)) == 200) {
        bytes = esp_http_client_read_response(client, body, BUDDY_LUNCH_RESPONSE_CAPACITY - 1);
        if (bytes <= 0 || bytes >= BUDDY_LUNCH_RESPONSE_CAPACITY - 1 || !esp_http_client_is_complete_data_received(client)) bytes = -1;
    }
    if (bytes < 0) ESP_LOGW(TAG, "No answer (%s, HTTP %d)", esp_err_to_name(error), status);
    esp_http_client_cleanup(client);
    if (bytes >= 0) body[bytes] = '\0';
    return status == 400 || status == 404 ? -2 : bytes;
}

static bool fetch_menu(const buddy_lunch_place_t *from, const struct tm *now, char *body, buddy_lunch_menu_t *fresh)
{
    int32_t today = buddy_lunch_date(now), next = today / 10000 * 100 + today / 100 % 100;
    const int32_t months[2] = {next, next % 100 == 12 ? next + 89 : next + 1};
    char path[96];
    uint32_t id;
    bool published[2];
    snprintf(path, sizeof(path), "%lu/sites/%lu/menus", (unsigned long)from->district, (unsigned long)from->school.id);
    int length = fetch(path, body);
    if (length < 0 || !buddy_lunch_parse_menus(body, (size_t)length, months, &id, published)) return false;
    for (unsigned i = 0; id && i < 2; ++i) {
        if (!published[i] || (i && now->tm_mday < NEXT_MONTH_FROM)) continue;
        snprintf(path, sizeof(path), "%lu/menus/%lu/year/%ld/month/%ld/date_overwrites", (unsigned long)from->district, (unsigned long)id,
                 (long)(months[i] / 100), (long)(months[i] % 100));
        length = fetch(path, body);
        if (length < 0 || !buddy_lunch_parse_month(body, (size_t)length, fresh)) return false;
    }
    return true;
}

static void find_schools(uint32_t district, char *body)
{
    buddy_lunch_school_t *found = heap_caps_calloc(BUDDY_LUNCH_SCHOOLS, sizeof(*found), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    unsigned count = 0;
    char path[48];
    snprintf(path, sizeof(path), "%lu/sites/list", (unsigned long)district);
    int length = found ? fetch(path, body) : -1;
    bool listed = length >= 0 && buddy_lunch_parse_schools(body, (size_t)length, found, BUDDY_LUNCH_SCHOOLS, &count), ok = listed && count;
    take();
    if (wanted_district == district) {
        wanted_district = 0;
        school_count = ok ? count : 0;
        if (ok) memcpy(schools, found, count * sizeof(*found));
        /* An empty list is no district either. */
        schools_state = ok ? BUDDY_LUNCH_READY : length == -2 || listed ? BUDDY_LUNCH_NOT_FOUND : BUDDY_LUNCH_FAILED;
        ++revision;
    }
    give();
    free(found);
}

void buddy_lunch_poll(bool online)
{
    static int64_t next_us, retry_us = RETRY_FIRST_US;
    static uint32_t fetched_choice;
    static int fetched_month = -1;
    static bool was_online;
    time_t clock = time(NULL);
    if (!lock || !menu || !schools) return;
    if (online && !was_online) { if (retry_us != RETRY_FIRST_US) next_us = 0; retry_us = RETRY_FIRST_US; }
    was_online = online;
    take();
    uint32_t district = wanted_district, choice = chosen;
    buddy_lunch_place_t from = place;
    give();
    /* The certificates cannot be checked before the time is known. */
    if (!online || clock < 1700000000) return;
    buddy_settings_t settings = buddy_settings_get();
    struct tm now;
    localtime_r(&clock, &now);
    if (choice != fetched_choice || now.tm_mon != fetched_month) { next_us = 0; retry_us = RETRY_FIRST_US; fetched_choice = choice; fetched_month = now.tm_mon; }
    bool due = from.school.id && buddy_settings_app_on(&settings, "lunch") && esp_timer_get_time() >= next_us;
    if (!district && !due) return;
    char *body = heap_caps_malloc(BUDDY_LUNCH_RESPONSE_CAPACITY, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    buddy_lunch_menu_t *fresh = heap_caps_calloc(1, sizeof(*fresh), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (body && district) find_schools(district, body);
    if (due) {
        bool ok = body && fresh && fetch_menu(&from, &now, body, fresh);
        take();
        if (choice == chosen) {
            /* A failed fetch leaves the last menu standing. */
            if (ok) { *menu = *fresh; menu_state = BUDDY_LUNCH_READY; }
            else if (menu_state != BUDDY_LUNCH_READY) menu_state = BUDDY_LUNCH_FAILED;
            ++revision;
        }
        give();
        next_us = esp_timer_get_time() + (ok ? REFRESH_US : retry_us);
        if (ok) ESP_LOGI(TAG, "Lunch menu refreshed: %u days", fresh->count);
        else ESP_LOGW(TAG, "Lunch menu unavailable; retrying in %d s", (int)(retry_us / 1000000));
        retry_us = ok ? RETRY_FIRST_US : retry_us * 2 > RETRY_LAST_US ? RETRY_LAST_US : retry_us * 2;
    }
    free(body);
    free(fresh);
}

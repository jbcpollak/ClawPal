/* Keeps the cats' schedule and today's marks in the display's own flash, so they outlast a restart. */
#include "buddy_cats.h"
#include "esp_log.h"
#include "nvs.h"

bool buddy_cats_load(buddy_cats_t *cats)
{
    nvs_handle_t nvs;
    if (nvs_open("cats", NVS_READONLY, &nvs) != ESP_OK) return false;
    buddy_cats_t saved;
    size_t size = sizeof(saved);
    bool ok = nvs_get_blob(nvs, "state", &saved, &size) == ESP_OK && size == sizeof(saved) && buddy_cats_valid(&saved);
    /* Before the first save, the names scripts/write-display-settings.py may have left. */
    char names[BUDDY_CATS_PEOPLE * BUDDY_CATS_NAME_BYTES];
    size = sizeof(names);
    if (!ok && nvs_get_str(nvs, "names", names, &size) == ESP_OK) {
        buddy_cats_defaults(&saved);
        buddy_cats_name_list(&saved, names);
        ok = true;
    }
    nvs_close(nvs);
    if (ok) *cats = saved;
    return ok;
}

bool buddy_cats_save(const buddy_cats_t *cats)
{
    nvs_handle_t nvs;
    esp_err_t error = nvs_open("cats", NVS_READWRITE, &nvs);
    if (error == ESP_OK) {
        error = nvs_set_blob(nvs, "state", cats, sizeof(*cats));
        if (error == ESP_OK) error = nvs_commit(nvs);
        nvs_close(nvs);
    }
    if (error != ESP_OK) ESP_LOGE("cats", "Saving failed: %s", esp_err_to_name(error));
    return error == ESP_OK;
}

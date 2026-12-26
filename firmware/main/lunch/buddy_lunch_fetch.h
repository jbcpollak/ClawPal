#pragma once
#include <stdbool.h>
#include "esp_err.h"

/* Before the UI: reads the chosen school from flash. */
esp_err_t buddy_lunch_init(void);
/* Once a second from the weather's task, which so makes one secure connection at a time. */
void buddy_lunch_poll(bool online);

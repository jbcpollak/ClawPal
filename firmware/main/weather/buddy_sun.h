#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Whether the sun is above the horizon there, from the time alone (unix seconds): no network, right to a few minutes. */
bool buddy_sun_up(double latitude, double longitude, int64_t when);

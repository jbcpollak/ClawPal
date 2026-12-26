/* A stand-in for the display's saved cat schedule (firmware/main/settings/buddy_cats_store.c). */
#include "buddy_cats.h"

static buddy_cats_t saved;
static bool have;

bool buddy_cats_load(buddy_cats_t *cats) { if (have) *cats = saved; return have; }
bool buddy_cats_save(const buddy_cats_t *cats) { saved = *cats; have = true; return true; }

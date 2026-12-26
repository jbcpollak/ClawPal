#pragma once
/* What Home's left side needs from the Cats app: the feeding this part of the day calls for. */
#include <stdbool.h>

typedef struct {
    unsigned feeding;
    const char *feeding_name, *person;
    bool fed, early; /* early: the morning's, before it is time */
    char text[64];   /* "Fed 7:12", or while early "Next feeding 6:00" */
} buddy_cats_due_t;

/* False until the display knows the time. */
bool buddy_cats_due(buddy_cats_due_t *due);
/* Marks today's feeding done, or takes the mark back; nothing changes when it already is so. */
void buddy_cats_mark(unsigned feeding, bool fed);

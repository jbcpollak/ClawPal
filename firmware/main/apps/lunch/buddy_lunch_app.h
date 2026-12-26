#pragma once
/* What Home's left side shows of the next lunch. */
#include <stdbool.h>

typedef struct {
    bool ready;          /* there is a lunch; otherwise note says why not */
    bool unset;          /* no school yet: a tap should open buddy_lunch_setup */
    char heading[96];    /* "Today's lunch" */
    char items[400];     /* one dish a line */
    char note[96];       /* "No School - Winter Break", "The usual choices", or nothing */
} buddy_lunch_card_t;
void buddy_lunch_card(buddy_lunch_card_t *card);
/* Opens the app where the district's number is typed. */
void buddy_lunch_setup(void);

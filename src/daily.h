#ifndef DAILY_H
#define DAILY_H

#include "player.h"
#include "utils.h"

#define DAILY_FLOORS       3
#define DAILY_BEST_FILE    "daily_best.txt"
#define DAILY_MAX_RECORDS  64

unsigned int daily_seed_today(void);
const char  *daily_date_str(void);
int          daily_run(struct Player *p);
void         daily_show_best(void);

#endif
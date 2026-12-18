#ifndef SAVE_H
#define SAVE_H

#include "player.h"
#include "utils.h"

#define SAVE_FILE_DEFAULT "save.txt"
#define SAVE_MAGIC        "FARMER_SAVE_V1"

int save_player(const struct Player *p, int day, int hour, const char *filename);
int load_player(struct Player **out_p, int *out_day, int *out_hour,
                const ItemCatalog *cat, const char *filename);
int save_file_exists(const char *filename);

#endif
#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>

#define ITEMS_FILE   "items.txt"
#define DIARY_FILE   "diary.txt"
#define INPUT_FILE   "input.txt"
#define OUTPUT_FILE  "output.txt"

#define MAX_ITEMS       10
#define MAX_NAME_LEN    33
#define MAX_ITEM_NAME   32

#define MAX_SUPPLIES    256
#define MAX_SUPPLY_NAME 64

#define HOURS_PER_DAY   24

typedef struct {
    char names[MAX_ITEMS][MAX_NAME_LEN];
} ItemCatalog;

void        catalog_load_default(ItemCatalog *c);
int         catalog_load_file(ItemCatalog *c, const char *filename);
const char *catalog_name_of(const ItemCatalog *c, int id);
int         catalog_find_id(const ItemCatalog *c, const char *name);

void clear_input(void);
int  ask_int(const char *question);
void ask_string(const char *question, char *buf, int size);
bool ask_yes_no(const char *question);

struct Player;
void write_diary(const struct Player *p, int day, int hour,
                 const ItemCatalog *c);
int  process_supplies(void);

void write_adventure_diary(int day, int depth, int res_collected, int mons_killed);

#endif
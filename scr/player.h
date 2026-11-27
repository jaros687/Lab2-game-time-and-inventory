#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

#define INV_SIZE     10
#define PLAYER_NAME  33

struct Player {
    char name[PLAYER_NAME];
    int  hp;
    int  max_hp;
    int  stamina;
    int  max_stamina;
    int  gold;
    int  x, y;
    int  inventory[INV_SIZE];
};

struct Player *player_create(const char *name);
void           player_destroy(struct Player *p);
void           player_rename(struct Player *p, const char *new_name);

void player_print(const struct Player *p);
void player_print_inventory(const struct Player *p);
bool player_spend_stamina(struct Player *p, int amount);
void player_restore_stamina(struct Player *p, int amount);
void player_take_damage(struct Player *p, int amount);
void player_heal(struct Player *p, int amount);

void player_put_item(struct Player *p, const ItemCatalog *c, int slot, int id);
void player_drop_item(struct Player *p, int slot);
void player_sort_inventory(struct Player *p);
void player_reverse_inventory(struct Player *p);
void player_find_item(const struct Player *p, const ItemCatalog *c, const char *query);

#endif

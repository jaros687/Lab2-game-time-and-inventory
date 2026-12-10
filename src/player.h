#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include <stdbool.h>

#define INV_SIZE      10
#define PLAYER_NAME   33

enum Profession {
    PROF_FARMER = 0,
    PROF_LUMBERJACK,
    PROF_MINER,
    PROF_SCOUT,
    PROF_COUNT
};

struct Player {
    char name[PLAYER_NAME];
    enum Profession profession;

    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int attack;     // НОВОЕ
    int defense;    // НОВОЕ

    int x, y;
    int inventory[INV_SIZE];
};

struct Player *player_create(const char *name, enum Profession prof);
void           player_destroy(struct Player *p);
void           player_rename(struct Player *p, const char *new_name);

const char     *profession_name(enum Profession p);
const char     *profession_description(enum Profession p);
enum Profession player_choose_profession(void);
void            player_apply_profession(struct Player *p, enum Profession prof);
bool            player_profession_ignores_stamina_cost(const struct Player *p);

void player_print(const struct Player *p);
void player_print_inventory(const struct Player *p, const ItemCatalog *c);
bool player_spend_stamina(struct Player *p, int amount);
void player_restore_stamina(struct Player *p, int amount);
void player_take_damage(struct Player *p, int amount);
void player_heal(struct Player *p, int amount);
bool player_is_alive(const struct Player *p);
void player_rest(struct Player *p); 

void player_put_item(struct Player *p, const ItemCatalog *c, int slot, int id);
void player_drop_item(struct Player *p, int slot);
void player_sort_inventory(struct Player *p, const ItemCatalog *c);
void player_reverse_inventory(struct Player *p, const ItemCatalog *c);
void player_find_item(const struct Player *p, const ItemCatalog *c,
                      const char *query);

#endif
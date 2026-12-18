#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include <stdbool.h>
#include <time.h>

#define INV_SIZE      10
#define PLAYER_NAME   33

enum Profession {
    PROF_FARMER = 0,
    PROF_LUMBERJACK,
    PROF_MINER,
    PROF_SCOUT,
    PROF_COUNT
};

struct Stats {
    long total_steps;
    int  resources_gathered;
    int  heal_collected;
    int  monsters_killed;
    int  max_depth;
    int  max_damage_dealt;
    int  max_damage_taken;
    long min_floor_time;
    long total_play_time;
    int  adventures_count;
};

struct Player {
    char name[PLAYER_NAME];
    enum Profession profession;

    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int attack;
    int defense;

    int x, y;
    int inventory[INV_SIZE];

    struct Stats stats;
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

void player_reset_stats(struct Player *p);
void player_print_stats(const struct Player *p);
void stats_record_damage_dealt(struct Player *p, int dmg);
void stats_record_damage_taken(struct Player *p, int dmg);
void stats_record_floor_time(struct Player *p, long seconds);
void stats_record_depth(struct Player *p, int depth);

#endif
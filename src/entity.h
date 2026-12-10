#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

#define ENTITY_AREA_PCT 15
#define ENTITY_LEVEL_MULT 1.5

enum EntityType {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
};

struct Entity {
    enum EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int drop_item_id;
    int gold_reward;
    bool is_alive;
};

struct Entity *entity_create_array(int count);
void entity_destroy_array(struct Entity *entities);
void entity_init(struct Entity *e, enum EntityType type, int x, int y, int depth);
struct Entity *entity_find_at(struct Entity *entities, int count, int x, int y);
void entity_update_monsters(struct Entity *entities, int count, char **map, int w, int h, int hero_x, int hero_y);

#endif
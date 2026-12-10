#include "entity.h"
#include <stdlib.h>
#include <stdio.h>

struct Entity *entity_create_array(int count) {
    if (count <= 0) return NULL;
    struct Entity *arr = malloc(count * sizeof(struct Entity));
    if (!arr) return NULL;
    for (int i = 0; i < count; i++) arr[i].is_alive = false;
    return arr;
}

void entity_destroy_array(struct Entity *entities) {
    if (!entities) return;
    printf("Память массива сущностей по адресу %p освобождена\n", (void*)entities);
    free(entities);
}

void entity_init(struct Entity *e, enum EntityType type, int x, int y, int depth) {
    e->type = type;
    e->x = x;
    e->y = y;
    e->is_alive = true;

    int mult = (int)(1.0 + (depth - 1) * (ENTITY_LEVEL_MULT - 1.0));
    if (mult < 1) mult = 1;

    switch (type) {
        case ENT_TREE:
            e->symbol = 'T';
            e->max_hp = 10 * mult;
            e->hp = e->max_hp;
            e->attack = 0;
            e->drop_item_id = 1;
            e->gold_reward = 0;
            break;
        case ENT_ROCK:
            e->symbol = 'R';
            e->max_hp = 15 * mult;
            e->hp = e->max_hp;
            e->attack = 0;
            e->drop_item_id = 2;
            e->gold_reward = 0;
            break;
        case ENT_HEAL:
            e->symbol = '+';
            e->max_hp = 1;
            e->hp = 1;
            e->attack = 0;
            e->drop_item_id = 0;
            e->gold_reward = 0;
            break;
        case ENT_MONSTER:
            e->symbol = 'M';
            e->max_hp = 20 * mult;
            e->hp = e->max_hp;
            e->attack = 4 * mult;
            e->drop_item_id = 0;
            e->gold_reward = 10 * mult;
            break;
    }
}

struct Entity *entity_find_at(struct Entity *entities, int count, int x, int y) {
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}

void entity_update_monsters(struct Entity *entities, int count, char **map, int w, int h, int hero_x, int hero_y) {
    if (!entities) return;
    for (int i = 0; i < count; i++) {
        if (!entities[i].is_alive || entities[i].type != ENT_MONSTER) continue;
        int dir = rand() % 4;
        int nx = entities[i].x, ny = entities[i].y;
        if (dir == 0) ny--;
        else if (dir == 1) ny++;
        else if (dir == 2) nx--;
        else if (dir == 3) nx++;

        if (nx == hero_x && ny == hero_y) continue;

        if (ny >= 0 && ny < h && nx >= 0 && nx < w) {
            if (map[ny][nx] == '.') {
                map[entities[i].y][entities[i].x] = '.';
                entities[i].x = nx;
                entities[i].y = ny;
                map[ny][nx] = 'M';
            }
        }
    }
}
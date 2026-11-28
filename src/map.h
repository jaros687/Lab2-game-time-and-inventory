#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

#define MAP_MIN_SIZE       5
#define MAP_MAX_SIZE       30
#define OBSTACLE_CHANCE_MIN  15
#define OBSTACLE_CHANCE_MAX  30
#define TRAP_CHANCE_MIN       5
#define TRAP_CHANCE_MAX      10
#define TRAP_COLLAPSE_PCT    50

enum CellType {
    CELL_WALL        = '#',
    CELL_FLOOR       = '.',
    CELL_TREE        = 'T',
    CELL_ROCK        = 'R',
    CELL_TRAP_SHOWN  = ',',
    CELL_STAIRS_UP   = 'U',
    CELL_STAIRS_DOWN = 'D',
    CELL_HERO        = '@'
};

enum MoveResult {
    MOVE_UNKNOWN   = -1,
    MOVE_BLOCKED   =  0,
    MOVE_OK        =  1,
    MOVE_STAIRS_UP =  2,
    MOVE_COLLAPSE  =  3,
    MOVE_REST      =  4 
};

struct Map {
    char **cells;
    bool **traps;
    int    height;
    int    width;
    int    depth;
    int    hero_x, hero_y;
    int    stairs_up_x, stairs_up_y;
    int    stairs_down_x, stairs_down_y;
};

struct Map *map_create(void);
void        map_destroy(struct Map *m);

struct Player;
void map_draw(const struct Map *m, const struct Player *p);
int  map_try_move(struct Map *m, char dir);
void map_place_hero(struct Map *m);

#endif
#include "map.h"
#include "utils.h"
#include "player.h"
#include <stdio.h>
#include <stdlib.h>

static int rand_in(int lo, int hi) {
    if (hi < lo) return lo;
    return lo + rand() % (hi - lo + 1);
}

static char **alloc_cells(int h, int w) {
    char **g = malloc((size_t)h * sizeof(char *));
    if (!g) return NULL;
    for (int i = 0; i < h; i++) {
        g[i] = malloc((size_t)w * sizeof(char));
        if (!g[i]) { for (int j = 0; j < i; j++) free(g[j]); free(g); return NULL; }
    }
    return g;
}

static bool **alloc_traps(int h, int w) {
    bool **t = malloc((size_t)h * sizeof(bool *));
    if (!t) return NULL;
    for (int i = 0; i < h; i++) {
        t[i] = calloc((size_t)w, sizeof(bool));
        if (!t[i]) { for (int j = 0; j < i; j++) free(t[j]); free(t); return NULL; }
    }
    return t;
}

static void free_cells(char **g, int h) {
    if (!g) return;
    for (int i = 0; i < h; i++) free(g[i]);
    free(g);
}

static void free_traps(bool **t, int h) {
    if (!t) return;
    for (int i = 0; i < h; i++) free(t[i]);
    free(t);
}

static void place_traps(struct Map *m) {
    int floors = 0;
    for (int y = 1; y < m->height - 1; y++)
        for (int x = 1; x < m->width - 1; x++)
            if (m->cells[y][x] == (char)CELL_FLOOR) floors++;

    if (floors == 0) return;
    int pct   = rand_in(TRAP_CHANCE_MIN, TRAP_CHANCE_MAX);
    int count = floors * pct / 100;
    if (count == 0) count = 1;

    int placed = 0, guard = 0;
    while (placed < count && guard++ < floors * 10 + 50) {
        int x = rand_in(1, m->width - 2);
        int y = rand_in(1, m->height - 2);
        if (m->cells[y][x] != (char)CELL_FLOOR) continue;
        if (m->traps[y][x]) continue;
        m->traps[y][x] = true;
        placed++;
    }
}

static int find_free_cell(const struct Map *m, int *ox, int *oy) {
    for (int attempt = 0; attempt < 200; attempt++) {
        int x = rand_in(1, m->width - 2);
        int y = rand_in(1, m->height - 2);
        if (m->cells[y][x] == (char)CELL_FLOOR && !m->traps[y][x]) {
            *ox = x; *oy = y; return 1;
        }
    }
    for (int y = 1; y < m->height - 1; y++)
        for (int x = 1; x < m->width - 1; x++)
            if (m->cells[y][x] == (char)CELL_FLOOR && !m->traps[y][x]) {
                *ox = x; *oy = y; return 1;
            }
    return 0;
}

struct Map *map_create(void) {
    struct Map *m = malloc(sizeof *m);
    if (!m) return NULL;

    m->height = rand_in(MAP_MIN_SIZE, MAP_MAX_SIZE);
    m->width  = rand_in(MAP_MIN_SIZE, MAP_MAX_SIZE);
    m->depth  = 1;
    m->hero_x = m->hero_y = -1;

    m->cells = alloc_cells(m->height, m->width);
    if (!m->cells) { free(m); return NULL; }

    m->traps = alloc_traps(m->height, m->width);
    if (!m->traps) { free_cells(m->cells, m->height); free(m); return NULL; }

    int chance = rand_in(OBSTACLE_CHANCE_MIN, OBSTACLE_CHANCE_MAX);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            int border = (y == 0 || y == m->height - 1 || x == 0 || x == m->width - 1);
            if (border) {
                m->cells[y][x] = (char)CELL_WALL;
            } else if (rand_in(1, 100) <= chance) {
                m->cells[y][x] = (char)CELL_WALL;
            } else {
                m->cells[y][x] = (char)CELL_FLOOR;
            }
        }
    }

    // Генерация сущностей
    m->entity_count = (m->width * m->height * ENTITY_AREA_PCT) / 100;
    m->entities = entity_create_array(m->entity_count);
    
    int spawned = 0;
    for (int i = 0; i < m->entity_count; i++) {
        int x, y;
        if (!find_free_cell(m, &x, &y)) continue;
        
        int r = rand_in(1, 100);
        enum EntityType t;
        if (r <= 40) t = ENT_TREE;
        else if (r <= 70) t = ENT_ROCK;
        else if (r <= 85) t = ENT_HEAL;
        else t = ENT_MONSTER;

        entity_init(&m->entities[spawned], t, x, y, m->depth);
        m->cells[y][x] = m->entities[spawned].symbol;
        spawned++;
    }
    m->entity_count = spawned;

    map_place_hero(m);
    place_traps(m);
    return m;
}

void map_destroy(struct Map *m) {
    if (!m) return;
    free_cells(m->cells, m->height);
    free_traps(m->traps, m->height);
    entity_destroy_array(m->entities);
    printf("Память структуры по адресу %p освобождена\n", (void*)m);
    free(m);
}

void map_place_hero(struct Map *m) {
    int hx, hy;
    if (!find_free_cell(m, &hx, &hy)) { hx = 1; hy = 1; }

    m->hero_x = hx; m->hero_y = hy;
    m->cells[hy][hx] = (char)CELL_STAIRS_DOWN;

    int ux, uy;
    if (find_free_cell(m, &ux, &uy)) {
        m->cells[uy][ux] = (char)CELL_STAIRS_UP;
    }
}

void map_draw(const struct Map *m, const struct Player *p) {
    printf("\n");
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            putchar((x == m->hero_x && y == m->hero_y) ? (char)CELL_HERO : m->cells[y][x]);
        }
        putchar('\n');
    }
    if (p) {
        printf("hp  : %d/%d  |   sp: %d/%d\n", 
               p->hp, p->max_hp, p->stamina, p->max_stamina);
    }
}

static int passable(const struct Map *m, int x, int y) {
    if (x < 0 || x >= m->width || y < 0 || y >= m->height) return 0;
    char c = m->cells[y][x];
    return c == (char)CELL_FLOOR || c == (char)CELL_TRAP_SHOWN
        || c == (char)CELL_STAIRS_UP || c == (char)CELL_STAIRS_DOWN;
}

int map_try_move(struct Map *m, char dir) {
    int nx = m->hero_x, ny = m->hero_y;
    switch (dir) {
        case 'w': case 'W': ny--; break;
        case 's': case 'S': ny++; break;
        case 'a': case 'A': nx--; break;
        case 'd': case 'D': nx++; break;
        default: return MOVE_UNKNOWN;
    }
    if (!passable(m, nx, ny)) return MOVE_BLOCKED;

    if (m->traps[ny][nx]) {
        if (m->cells[ny][nx] == (char)CELL_FLOOR) {
            m->cells[ny][nx] = (char)CELL_TRAP_SHOWN;
            printf("Осторожно, скрипучий пол!\n");
        } else {
            if (rand_in(1, 100) <= TRAP_COLLAPSE_PCT) {
                printf("Пол с треском ломается! Падаешь на этаж ниже...\n");
                return MOVE_COLLAPSE;
            }
            printf("Пол скрипит!\n");
        }
    }

    m->hero_x = nx; m->hero_y = ny;
    if (m->cells[ny][nx] == (char)CELL_STAIRS_UP) return MOVE_STAIRS_UP;
    return MOVE_OK;
}
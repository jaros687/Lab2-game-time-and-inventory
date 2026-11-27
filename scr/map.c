#include "map.h"
#include "utils.h"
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

struct Map *map_create(void) {
    struct Map *m = malloc(sizeof *m);
    if (!m) return NULL;

    m->height = rand_in(MAP_MIN_SIZE, MAP_MAX_SIZE);
    m->width  = rand_in(MAP_MIN_SIZE, MAP_MAX_SIZE);
    m->depth  = 1;

    m->cells = alloc_cells(m->height, m->width);
    if (!m->cells) { free(m); return NULL; }

    m->traps = alloc_traps(m->height, m->width);
    if (!m->traps) { free_cells(m->cells, m->height); free(m); return NULL; }

    int chance = rand_in(OBSTACLE_CHANCE_MIN, OBSTACLE_CHANCE_MAX);
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            int border = (y == 0 || y == m->height - 1 || x == 0 || x == m->width - 1);
            if (border) m->cells[y][x] = (char)CELL_WALL;
            else if (rand_in(1, 100) <= chance)
                m->cells[y][x] = (rand() % 2) ? (char)CELL_TREE : (char)CELL_ROCK;
            else
                m->cells[y][x] = (char)CELL_FLOOR;
        }
    }

    map_place_hero(m);
    return m;
}

void map_destroy(struct Map *m) {
    if (!m) return;
    free_cells(m->cells, m->height);
    free_traps(m->traps, m->height);
    printf("Память структуры по адресу %p освобождена\n", (void*)m);
    free(m);
}

void map_place_hero(struct Map *m) {
    int hx = -1, hy = -1;
    for (int attempt = 0; attempt < 200 && hx < 0; attempt++) {
        int x = rand_in(1, m->width - 2);
        int y = rand_in(1, m->height - 2);
        if (m->cells[y][x] == (char)CELL_FLOOR) { hx = x; hy = y; }
    }
    if (hx < 0) { hx = 1; hy = 1; }

    m->hero_x = hx; m->hero_y = hy;
    m->cells[hy][hx] = (char)CELL_STAIRS_DOWN;
    m->stairs_down_x = hx; m->stairs_down_y = hy;

    m->stairs_up_x = -1; m->stairs_up_y = -1;
    for (int attempt = 0; attempt < 200; attempt++) {
        int x = rand_in(1, m->width - 2);
        int y = rand_in(1, m->height - 2);
        if (m->cells[y][x] != (char)CELL_FLOOR) continue;
        if (x == hx && y == hy) continue;
        m->stairs_up_x = x; m->stairs_up_y = y;
        m->cells[y][x] = (char)CELL_STAIRS_UP;
        break;
    }
}

void map_draw(const struct Map *m) {
    printf("\n");
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            putchar((x == m->hero_x && y == m->hero_y)
                    ? (char)CELL_HERO : m->cells[y][x]);
        }
        putchar('\n');
    }
    printf("Герой на (%d, %d). Размер %dx%d. Этаж %d.\n",
           m->hero_x, m->hero_y, m->width, m->height, m->depth);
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

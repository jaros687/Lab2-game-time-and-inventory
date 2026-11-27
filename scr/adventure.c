#include "adventure.h"
#include "map.h"
#include "utils.h"
#include <stdio.h>

static void free_floor(struct Map **floor) {
    map_destroy(*floor);
    *floor = NULL;
}

void adventure_run(struct Player *p) {
    if (!p) return;

    struct Map *floor = map_create();
    if (!floor) { printf("[!] Не хватило памяти на этаж.\n"); return; }

    printf("\n--- Башня (этаж %d) ---\n", floor->depth);
    printf("W/A/S/D — шаг, Q — домой (только с D).\n");

    for (;;) {
        map_draw(floor);

        char dir;
        char buf[16];
        ask_string("Шаг (W/A/S/D, Q — домой): ", buf, sizeof(buf));
        dir = buf[0];
        if (dir == 'q' || dir == 'Q') {
            if (floor->cells[floor->hero_y][floor->hero_x] == (char)CELL_STAIRS_DOWN) {
                printf("Возвращаемся домой.\n");
                break;
            }
            printf("Выход только с лестницы вниз (D).\n");
            continue;
        }

        int r = map_try_move(floor, dir);
        if (r == MOVE_UNKNOWN) { printf("Неизвестное направление.\n"); continue; }
        if (r == MOVE_BLOCKED) { printf("Туда нельзя.\n"); continue; }

        p->x = floor->hero_x;
        p->y = floor->hero_y;

        if (r == MOVE_STAIRS_UP) {
            int new_depth = floor->depth + 1;
            free_floor(&floor);
            floor = map_create();
            if (!floor) { printf("[!] Память на новый этаж не выделена.\n"); return; }
            floor->depth = new_depth;
            printf("\n--- Этаж %d ---\n", new_depth);
            continue;
        }

        if (r == MOVE_COLLAPSE) {
            int new_depth = floor->depth > 1 ? floor->depth - 1 : 0;
            free_floor(&floor);
            if (new_depth > 0) {
                floor = map_create();
                if (!floor) { printf("[!] Память не выделена.\n"); return; }
                floor->depth = new_depth;
                printf("\n--- Этаж %d ---\n", new_depth);
            } else {
                printf("Упал... и оказался дома\n");
                break;
            }
        }
    }

    free_floor(&floor);
}

#include "adventure.h"
#include "map.h"
#include "utils.h"
#include <stdio.h>

#define STEP_STAMINA_COST   1
#define COLLAPSE_DAMAGE    20

static void free_floor(struct Map **floor) {
    map_destroy(*floor);
    *floor = NULL;
}

void adventure_run(struct Player *p) {
    if (!p) return;

    struct Map *floor = map_create();
    if (!floor) { printf("[!] Не хватило памяти на этаж.\n"); return; }

    printf("\n--- Башня (этаж %d) ---\n", floor->depth);
    printf("W/A/S/D — шаг, R — отдохнуть, Q — домой (только с D).\n");

    for (;;) {
        map_draw(floor, p);

        char buf[16];
        ask_string("Действие (W/A/S/D, R — отдых, Q — домой): ", buf, sizeof(buf));
        char dir = buf[0];
        
        if (dir == 'r' || dir == 'R') {
            if (p->stamina == p->max_stamina && p->hp == p->max_hp) {
                printf("Вы полны сил, отдых не требуется.\n");
                continue;
            }
            printf("Вы присели отдохнуть...\n");
            player_rest(p);
            continue;
        }

        if (dir == 'q' || dir == 'Q') {
            if (floor->cells[floor->hero_y][floor->hero_x] == (char)CELL_STAIRS_DOWN) {
                printf("Возвращаемся домой.\n");
                break;
            }
            printf("Выход только с лестницы вниз (D).\n");
            continue;
        }

        if (p->stamina <= 0) {
            printf("Нет выносливости. Нужно отдохнуть отдыхай.\n");
            continue;
        }

        int r = map_try_move(floor, dir);
        if (r == MOVE_UNKNOWN) { printf("Неизвестное направление.\n"); continue; }
        if (r == MOVE_BLOCKED) { printf("Туда нельзя.\n"); continue; }

        if (player_profession_ignores_stamina_cost(p)) {
            printf("(Разведчик: шаг без затрат выносливости)\n");
        } else {
            player_spend_stamina(p, STEP_STAMINA_COST);
        }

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
            player_take_damage(p, COLLAPSE_DAMAGE);
            printf("Урон от падения: -%d HP. Осталось %d/%d.\n", COLLAPSE_DAMAGE, p->hp, p->max_hp);
            if (!player_is_alive(p)) {
                printf("Герой погиб...\n");
                break;
            }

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
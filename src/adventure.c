#include "adventure.h"
#include "map.h"
#include "entity.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define STEP_STAMINA_COST   1
#define ACTION_STAMINA_COST 2
#define COLLAPSE_DAMAGE    20

static void free_floor(struct Map **floor) {
    map_destroy(*floor);
    *floor = NULL;
}

static void check_hero_damage_from_monsters(struct Player *p, struct Entity *entities, int count, char *event_msg) {
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].type == ENT_MONSTER) {
            if (entities[i].x == p->x && entities[i].y == p->y) {
                int dmg = entities[i].attack - (p->defense / 2);
                if (dmg < 1) dmg = 1;
                player_take_damage(p, dmg);
                
                char buf[64];
                sprintf(buf, "Монстр наступил на вас! Урон: %d. ", dmg);
                strcat(event_msg, buf);
                
                entities[i].x = p->x + (rand()%3 - 1);
                entities[i].y = p->y + (rand()%3 - 1);
            }
        }
    }
}

void adventure_run(struct Player *p) {
    if (!p) return;

    struct Map *floor = map_create();
    if (!floor) { printf("[!] Не хватило памяти на этаж.\n"); return; }
    
    int res_collected = 0;
    int mons_killed = 0;
    char event_msg[128] = "Вы вошли в подземелье.";

    for (;;) {
        map_draw(floor, p);
        printf("Событие: %s\n", event_msg);

        char buf[16];
        ask_string("Действие (W/A/S/D, R - отдых, Q - домой): ", buf, sizeof(buf));
        char dir = buf[0];

        if (dir == 'r' || dir == 'R') {
            if (p->stamina == p->max_stamina && p->hp == p->max_hp) {
                strcpy(event_msg, "Вы полны сил.");
                continue;
            }
            player_rest(p);
            strcpy(event_msg, "Вы отдохнули.");
            
            entity_update_monsters(floor->entities, floor->entity_count, floor->cells, floor->width, floor->height, p->x, p->y);
            check_hero_damage_from_monsters(p, floor->entities, floor->entity_count, event_msg);
            continue;
        }

        if (dir == 'q' || dir == 'Q') {
            if (floor->cells[floor->hero_y][floor->hero_x] == (char)CELL_STAIRS_DOWN) {
                break;
            }
            strcpy(event_msg, "Выход только с лестницы вниз (D).");
            continue;
        }

        int nx = floor->hero_x, ny = floor->hero_y;
        if (dir == 'w' || dir == 'W') ny--;
        else if (dir == 's' || dir == 'S') ny++;
        else if (dir == 'a' || dir == 'A') nx--;
        else if (dir == 'd' || dir == 'D') nx++;
        else { strcpy(event_msg, "Неизвестное направление."); continue; }

        char cell = floor->cells[ny][nx];
        if (cell == (char)CELL_WALL) {
            strcpy(event_msg, "Туда нельзя: стена.");
            continue;
        }

        struct Entity *e = entity_find_at(floor->entities, floor->entity_count, nx, ny);
        if (e && e->is_alive) {
            if (p->stamina < ACTION_STAMINA_COST) {
                strcpy(event_msg, "Мало выносливости для действия!");
                continue;
            }
            player_spend_stamina(p, ACTION_STAMINA_COST);

            if (e->type == ENT_TREE || e->type == ENT_ROCK) {
                e->hp -= p->attack;
                if (e->hp <= 0) {
                    e->is_alive = false;
                    floor->cells[ny][nx] = (char)CELL_FLOOR;
                    int slot = -1;
                    for(int i=0; i<INV_SIZE; i++) if(p->inventory[i]==0) { slot=i; break; }
                    if (slot != -1) {
                        p->inventory[slot] = e->drop_item_id;
                        sprintf(event_msg, "Ресурс добыт! Получено: %s", e->drop_item_id == 1 ? "Дерево" : "Камень");
                        res_collected++;
                    } else {
                        strcpy(event_msg, "Ресурс разрушен, но рюкзак полон!");
                    }
                } else {
                    sprintf(event_msg, "Вы ударили ресурс. Осталось прочности: %d", e->hp);
                }
            }
            else if (e->type == ENT_HEAL) {
                e->is_alive = false;
                floor->cells[ny][nx] = (char)CELL_FLOOR;
                player_heal(p, 20);
                player_restore_stamina(p, 20);
                strcpy(event_msg, "Вы съели ягоды! +20 HP, +20 СП.");
            }
            else if (e->type == ENT_MONSTER) {
                int dmg_to_mon = p->attack;
                if (dmg_to_mon < 1) dmg_to_mon = 1;
                e->hp -= dmg_to_mon;

                if (e->hp <= 0) {
                    e->is_alive = false;
                    floor->cells[ny][nx] = (char)CELL_FLOOR;
                    p->gold += e->gold_reward;
                    sprintf(event_msg, "Монстр побежден! +%d золота.", e->gold_reward);
                    mons_killed++;
                } else {
                    int dmg_to_hero = e->attack - (p->defense / 2);
                    if (dmg_to_hero < 1) dmg_to_hero = 1;
                    player_take_damage(p, dmg_to_hero);
                    sprintf(event_msg, "Вы ударили на %d. Монстр ответил на %d.", dmg_to_mon, dmg_to_hero);
                }
            }
            
            entity_update_monsters(floor->entities, floor->entity_count, floor->cells, floor->width, floor->height, p->x, p->y);
            check_hero_damage_from_monsters(p, floor->entities, floor->entity_count, event_msg);
            
            if (!player_is_alive(p)) {
                p->gold /= 2;
                strcat(event_msg, " Вы погибли! Потеряна половина золота...");
                printf("\nВы погибли от укусов! Потеряна половина золота...");
                printf("\nНажмите Enter, чтобы вернутся в меню...");
                char temp[16];
                ask_string("",temp, sizeof(temp));
                break;
            }
            continue;
        }

        if (cell == (char)CELL_STAIRS_UP) {
            int new_depth = floor->depth + 1;
            free_floor(&floor);
            floor = map_create();
            if (!floor) { printf("[!] Память не выделена.\n"); return; }
            floor->depth = new_depth;
                for (int i = 0; i < floor->entity_count; i++) {
                    if (floor->entities[i].is_alive) {
                        entity_init(&floor->entities[i], floor->entities[i].type, floor->entities[i].x, floor->entities[i].y, new_depth);
                    }
                }
            sprintf(event_msg, "Вы спустились на этаж %d.", new_depth);
            continue;
        }

        if (p->stamina <= 0) {
            strcpy(event_msg, "Нет выносливости!");
            continue;
        }
        player_spend_stamina(p, STEP_STAMINA_COST);
        floor->hero_x = nx;
        floor->hero_y = ny;
        p->x = nx; p->y = ny;
        strcpy(event_msg, "Шаг.");
        
        entity_update_monsters(floor->entities, floor->entity_count, floor->cells, floor->width, floor->height, p->x, p->y);
        check_hero_damage_from_monsters(p, floor->entities, floor->entity_count, event_msg);
        
        if (!player_is_alive(p)) {
            p->gold /= 2;
            strcat(event_msg, " Вы погибли от укусов! Потеряна половина золота...");
            break;
        }
    }

    write_adventure_diary(1, floor->depth, res_collected, mons_killed);
    free_floor(&floor);
}
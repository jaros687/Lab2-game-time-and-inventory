#include "daily.h"
#include "map.h"
#include "entity.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void fill_tm(struct tm *out) {
    time_t now = time(NULL);
    struct tm *tmp = localtime(&now);
    if (tmp) *out = *tmp;
    else memset(out, 0, sizeof(*out));
}

unsigned int daily_seed_today(void) {
    struct tm t;
    fill_tm(&t);
    unsigned int seed = (unsigned int)(t.tm_year + 1900) * 10000u
                      + (unsigned int)(t.tm_mon + 1) * 100u
                      + (unsigned int)t.tm_mday;
    return seed;
}

const char *daily_date_str(void) {
    static char buf[32];
    struct tm t;
    fill_tm(&t);
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
    return buf;
}

struct DailyRecord {
    char name[PLAYER_NAME];
    long seconds;
    char date[16];
};

static int load_records(struct DailyRecord *arr, int max) {
    FILE *f = fopen(DAILY_BEST_FILE, "r");
    if (!f) return 0;
    int n = 0;
    char line[128];
    while (n < max && fgets(line, sizeof(line), f)) {
        char nm[PLAYER_NAME];
        long sec;
        char dt[16];
        if (sscanf(line, "%32s %ld %15s", nm, &sec, dt) == 3) {
            strncpy(arr[n].name, nm, PLAYER_NAME - 1);
            arr[n].name[PLAYER_NAME - 1] = '\0';
            arr[n].seconds = sec;
            strncpy(arr[n].date, dt, 15);
            arr[n].date[15] = '\0';
            n++;
        }
    }
    fclose(f);
    return n;
}

static void save_records(struct DailyRecord *arr, int n) {
    FILE *f = fopen(DAILY_BEST_FILE, "w");
    if (!f) return;
    for (int i = 0; i < n; i++)
        fprintf(f, "%s %ld %s\n", arr[i].name, arr[i].seconds, arr[i].date);
    fclose(f);
}

static int cmp_record(const void *a, const void *b) {
    const struct DailyRecord *ra = a, *rb = b;
    if (ra->seconds < rb->seconds) return -1;
    if (ra->seconds > rb->seconds) return 1;
    return 0;
}

void daily_show_best(void) {
    struct DailyRecord recs[DAILY_MAX_RECORDS];
    int n = load_records(recs, DAILY_MAX_RECORDS);
    printf("\n+========== ЛУЧШИЕ ЗАБЕГИ ==========+\n");
    if (n == 0) {
        printf("|  Пока никто не финишировал        |\n");
        printf("+====================================+\n");
        return;
    }
    qsort(recs, n, sizeof(recs[0]), cmp_record);
    const char *today = daily_date_str();
    for (int i = 0; i < n; i++) {
        const char *mark = (strcmp(recs[i].date, today) == 0) ? " <-сегодня" : "";
        printf("  %2d. %-16s %5ld сек  %s%s\n",
               i + 1, recs[i].name, recs[i].seconds, recs[i].date, mark);
    }
    printf("+====================================+\n");
}

static void save_daily_record(const char *name, long seconds) {
    struct DailyRecord recs[DAILY_MAX_RECORDS];
    int n = load_records(recs, DAILY_MAX_RECORDS);
    if (n >= DAILY_MAX_RECORDS) n = DAILY_MAX_RECORDS - 1;
    strncpy(recs[n].name, name, PLAYER_NAME - 1);
    recs[n].name[PLAYER_NAME - 1] = '\0';
    recs[n].seconds = seconds;
    strncpy(recs[n].date, daily_date_str(), 15);
    recs[n].date[15] = '\0';
    n++;
    qsort(recs, n, sizeof(recs[0]), cmp_record);
    save_records(recs, n);
    printf("[+] Результат %ld сек записан в '%s'.\n", seconds, DAILY_BEST_FILE);
}

int daily_run(struct Player *p) {
    if (!p) return -1;

    printf("\n+========== ИСПЫТАНИЕ ДНЯ ==========+\n");
    printf("  Дата: %s   Зерно: %u\n", daily_date_str(), daily_seed_today());
    printf("  Цель: спуститься на %d-й этаж и выйти (D)\n", DAILY_FLOORS);
    printf("+====================================+\n");

    unsigned int day_seed = daily_seed_today();
    srand(day_seed);

    struct Map *floor = map_create();
    if (!floor) { printf("[!] Память не выделена.\n"); return -1; }

    time_t run_start = time(NULL);
    int floors_done = 1;
    char msg[128] = "Этаж 1. Вперёд!";
    int finished = 0, died = 0;

    while (!finished && !died) {
        map_draw(floor, p);
        printf("Событие: %s\n", msg);

        char buf[16];
        ask_string("W/A/S/D, R - отдых, Q - выход (с лестницы D): ", buf, sizeof(buf));
        char dir = buf[0];

        if (dir == 'r' || dir == 'R') {
            player_rest(p);
            strcpy(msg, "Отдых.");
            entity_update_monsters(floor->entities, floor->entity_count,
                                   floor->cells, floor->width, floor->height,
                                   p->x, p->y);
            continue;
        }

        if (dir == 'q' || dir == 'Q') {
            if (floor->cells[floor->hero_y][floor->hero_x] == (char)CELL_STAIRS_DOWN) {
                if (floors_done >= DAILY_FLOORS) { finished = 1; break; }
                strcpy(msg, "Нужно спуститься ещё ниже - цель: этаж 3.");
                continue;
            }
            strcpy(msg, "Выход только с лестницы D.");
            continue;
        }

        int nx = floor->hero_x, ny = floor->hero_y;
        if (dir == 'w' || dir == 'W') ny--;
        else if (dir == 's' || dir == 'S') ny++;
        else if (dir == 'a' || dir == 'A') nx--;
        else if (dir == 'd' || dir == 'D') nx++;
        else { strcpy(msg, "Неизвестное направление."); continue; }

        char cell = floor->cells[ny][nx];
        if (cell == (char)CELL_WALL) { strcpy(msg, "Стена."); continue; }

        struct Entity *e = entity_find_at(floor->entities, floor->entity_count, nx, ny);
        if (e && e->is_alive) {
            if (p->stamina < 2) { strcpy(msg, "Мало выносливости!"); continue; }
            player_spend_stamina(p, 2);

            if (e->type == ENT_TREE || e->type == ENT_ROCK) {
                e->hp -= p->attack;
                if (e->hp <= 0) {
                    e->is_alive = false;
                    floor->cells[ny][nx] = (char)CELL_FLOOR;
                    strcpy(msg, "Ресурс добыт.");
                } else {
                    sprintf(msg, "Прочность ресурса: %d", e->hp);
                }
            }
            else if (e->type == ENT_HEAL) {
                e->is_alive = false;
                floor->cells[ny][nx] = (char)CELL_FLOOR;
                player_heal(p, 20);
                player_restore_stamina(p, 20);
                strcpy(msg, "Ягоды! +20 HP/+20 СП.");
            }
            else if (e->type == ENT_MONSTER) {
                int dmg = p->attack > 0 ? p->attack : 1;
                e->hp -= dmg;
                if (e->hp <= 0) {
                    e->is_alive = false;
                    floor->cells[ny][nx] = (char)CELL_FLOOR;
                    p->gold += e->gold_reward;
                    sprintf(msg, "Монстр побеждён! +%d золота.", e->gold_reward);
                } else {
                    int back = e->attack - p->defense / 2;
                    if (back < 1) back = 1;
                    player_take_damage(p, back);
                    sprintf(msg, "Ударил %d, получил %d.", dmg, back);
                }
            }

            entity_update_monsters(floor->entities, floor->entity_count,
                                   floor->cells, floor->width, floor->height,
                                   p->x, p->y);
            for (int i = 0; i < floor->entity_count; i++) {
                if (floor->entities[i].is_alive &&
                    floor->entities[i].type == ENT_MONSTER &&
                    floor->entities[i].x == p->x &&
                    floor->entities[i].y == p->y) {
                    int dmg2 = floor->entities[i].attack - p->defense / 2;
                    if (dmg2 < 1) dmg2 = 1;
                    player_take_damage(p, dmg2);
                    strcat(msg, " Монстр наступил!");
                }
            }
            if (!player_is_alive(p)) died = 1;
            continue;
        }

        if (cell == (char)CELL_STAIRS_UP) {
            if (floors_done >= DAILY_FLOORS) {
                strcpy(msg, "Это последний этаж - ищи D (лестницу вниз).");
                continue;
            }
            floors_done++;
            free(floor);
            floor = map_create();
            if (!floor) { printf("[!] Память.\n"); return -1; }
            floor->depth = floors_done;
            for (int i = 0; i < floor->entity_count; i++) {
                if (floor->entities[i].is_alive) {
                    entity_init(&floor->entities[i], floor->entities[i].type,
                                floor->entities[i].x, floor->entities[i].y,
                                floors_done);
                }
            }
            sprintf(msg, "Этаж %d из %d.", floors_done, DAILY_FLOORS);
            continue;
        }

        if (p->stamina <= 0) { strcpy(msg, "Нет выносливости!"); continue; }
        player_spend_stamina(p, 1);
        floor->hero_x = nx;
        floor->hero_y = ny;
        p->x = nx; p->y = ny;
        strcpy(msg, "Шаг.");

        entity_update_monsters(floor->entities, floor->entity_count,
                               floor->cells, floor->width, floor->height,
                               p->x, p->y);
        for (int i = 0; i < floor->entity_count; i++) {
            if (floor->entities[i].is_alive &&
                floor->entities[i].type == ENT_MONSTER &&
                floor->entities[i].x == p->x &&
                floor->entities[i].y == p->y) {
                int dmg2 = floor->entities[i].attack - p->defense / 2;
                if (dmg2 < 1) dmg2 = 1;
                player_take_damage(p, dmg2);
                strcat(msg, " Укус!");
            }
        }
        if (!player_is_alive(p)) died = 1;
    }

    long elapsed = (long)difftime(time(NULL), run_start);
    if (finished) {
        printf("\n*** Конец. Время: %ld сек.\n", elapsed);
        save_daily_record(p->name, elapsed);
        daily_show_best();
    } else if (died) {
        printf("\n!!! Погиб на этаже %d. Время: %ld сек. В таблицу не попал.\n",
               floors_done, elapsed);
    }
    free(floor);
    return finished ? 0 : -1;
}
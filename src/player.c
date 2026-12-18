#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    const char *name;
    const char *description;
    int max_hp;
    int max_stamina;
    int gold;
} ProfessionInfo;

static const ProfessionInfo PROF_TABLE[PROF_COUNT] = {
    { "Фермер",    "Универсал: ровные характеристики",             100, 50, 20 },
    { "Лесоруб",   "Крепкое здоровье, чуть меньше выносливости",   120, 40, 15 },
    { "Шахтёр",    "Максимум здоровья, низкая выносливость",       140, 30, 10 },
    { "Разведчик", "Много выносливости, здоровье ниже среднего",    80, 80, 25 },
};

void player_reset_stats(struct Player *p) {
    if (!p) return;
    memset(&p->stats, 0, sizeof(p->stats));
}

void stats_record_damage_dealt(struct Player *p, int dmg) {
    if (!p || dmg <= 0) return;
    if (dmg > p->stats.max_damage_dealt) p->stats.max_damage_dealt = dmg;
}

void stats_record_damage_taken(struct Player *p, int dmg) {
    if (!p || dmg <= 0) return;
    if (dmg > p->stats.max_damage_taken) p->stats.max_damage_taken = dmg;
}

void stats_record_floor_time(struct Player *p, long seconds) {
    if (!p || seconds <= 0) return;
    if (p->stats.min_floor_time == 0 || seconds < p->stats.min_floor_time)
        p->stats.min_floor_time = seconds;
}

void stats_record_depth(struct Player *p, int depth) {
    if (!p || depth <= 0) return;
    if (depth > p->stats.max_depth) p->stats.max_depth = depth;
}

void player_print_stats(const struct Player *p) {
    if (!p) return;
    const struct Stats *s = &p->stats;
    printf("\n+============== СТАТИСТИКА ==============+\n");
    printf("| Герой: %-31s |\n", p->name);
    printf("+----------------------------------------+\n");
    printf("| Шагов в походах    : %-18ld|\n", s->total_steps);
    printf("| Походов            : %-18d|\n", s->adventures_count);
    printf("| Ресурсов добыто    : %-18d|\n", s->resources_gathered);
    printf("| Аптечек собрано    : %-18d|\n", s->heal_collected);
    printf("| Монстров побеждено : %-18d|\n", s->monsters_killed);
    printf("| Макс. этаж         : %-18d|\n", s->max_depth);
    printf("| Макс. урон (нанес) : %-18d|\n", s->max_damage_dealt);
    printf("| Макс. урон (получ) : %-18d|\n", s->max_damage_taken);
    if (s->min_floor_time > 0)
        printf("| Рекорд этажа       : %-15ld сек |\n", s->min_floor_time);
    else
        printf("║ Рекорд этажа       : %-18s║\n", "-");
    long total = s->total_play_time;
    printf("| Время в игре       : %ld ч %ld мин %ld сек\n",
           total / 3600, (total % 3600) / 60, total % 60);
    printf("+========================================+\n");
}

const char *profession_name(enum Profession p) {
    if (p < 0 || p >= PROF_COUNT) return "Неизвестно";
    return PROF_TABLE[p].name;
}

const char *profession_description(enum Profession p) {
    if (p < 0 || p >= PROF_COUNT) return "";
    return PROF_TABLE[p].description;
}

enum Profession player_choose_profession(void) {
    printf("\n--- Выбор профессии ---\n");
    for (int i = 0; i < PROF_COUNT; i++) {
        printf("%d — %-10s %s\n", i, PROF_TABLE[i].name, PROF_TABLE[i].description);
    }
    while (1) {
        int v = ask_int("Ваш класс: ");
        if (v >= 0 && v < PROF_COUNT) return (enum Profession)v;
        printf("Нет такой профессии. Введите 0..%d.\n", PROF_COUNT - 1);
    }
}

void player_apply_profession(struct Player *p, enum Profession prof) {
    if (!p) return;
    if (prof < 0 || prof >= PROF_COUNT) prof = PROF_FARMER;

    p->profession  = prof;
    p->max_hp      = PROF_TABLE[prof].max_hp;
    p->hp          = p->max_hp;
    p->max_stamina = PROF_TABLE[prof].max_stamina;
    p->stamina     = p->max_stamina;
    p->gold        = PROF_TABLE[prof].gold;
}

bool player_profession_ignores_stamina_cost(const struct Player *p) {
    if (!p) return false;
    if (p->profession != PROF_SCOUT) return false;
    return (rand() % 100) < 50;
}

struct Player *player_create(const char *name, enum Profession prof) {
    struct Player *p = malloc(sizeof *p);
    if (!p) return NULL;

    if (name) {
        strncpy(p->name, name, PLAYER_NAME - 1);
        p->name[PLAYER_NAME - 1] = '\0';
    } else {
        strcpy(p->name, "Безымянный");
    }

    p->x = -1;
    p->y = -1;
    p->attack = 5;
    p->defense = 2;
    memset(p->inventory, 0, sizeof(p->inventory));
    player_reset_stats(p);
    player_apply_profession(p, prof);
    return p;
}

void player_destroy(struct Player *p) {
    if (!p) return;
    printf("Память структуры по адресу %p освобождена\n", (void*)p);
    free(p);
}

void player_rename(struct Player *p, const char *new_name) {
    if (!p || !new_name) return;
    strncpy(p->name, new_name, PLAYER_NAME - 1);
    p->name[PLAYER_NAME - 1] = '\0';
}

void player_print(const struct Player *p) {
    if (!p) return;
    printf("\n--- Игрок: %s (%s) ---\n", p->name, profession_name(p->profession));
    printf("HP: %d/%d  Выносливость: %d/%d  Золото: %d\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    printf("Координаты: (%d, %d)\n", p->x, p->y);
}

void player_print_inventory(const struct Player *p, const ItemCatalog *c) {
    if (!p) return;
    printf("\n--- Инвентарь ---\n");
    for (int i = 0; i < INV_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, p->inventory[i], catalog_name_of(c, p->inventory[i]));
    }
}

bool player_spend_stamina(struct Player *p, int amount) {
    if (!p || amount < 0) return false;
    if (p->stamina < amount) {
        p->stamina = 0;
        return false;
    }
    p->stamina -= amount;
    return true;
}

void player_restore_stamina(struct Player *p, int amount) {
    if (!p || amount < 0) return;
    p->stamina += amount;
    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
}

void player_take_damage(struct Player *p, int amount) {
    if (!p || amount < 0) return;
    p->hp -= amount;
    if (p->hp < 0) p->hp = 0;
}

void player_heal(struct Player *p, int amount) {
    if (!p || amount < 0) return;
    p->hp += amount;
    if (p->hp > p->max_hp) p->hp = p->max_hp;
}

void player_rest(struct Player *p) {
    if (!p) return;
    p->hp = p->max_hp;
    p->stamina = p->max_stamina;
    printf("Вы отдохнули! Здоровье и выносливость полностью восстановлены.\n");
}

bool player_is_alive(const struct Player *p) {
    return p && p->hp > 0;
}

void player_put_item(struct Player *p, const ItemCatalog *c, int slot, int id) {
    if (!p || !c || slot < 0 || slot >= INV_SIZE || id < 0 || id >= MAX_ITEMS) {
        printf("Некорректный слот или ID предмета.\n");
        return;
    }
    p->inventory[slot] = id;
    printf("Ок, в слот %d положили [%d] - %s\n", slot, id, catalog_name_of(c, id));
}

void player_drop_item(struct Player *p, int slot) {
    if (!p || slot < 0 || slot >= INV_SIZE) { printf("Нет такого слота.\n"); return; }
    p->inventory[slot] = 0;
    printf("Слот %d теперь пустой.\n", slot);
}

void player_sort_inventory(struct Player *p, const ItemCatalog *c) {
    if (!p) return;
    int write = 0;
    for (int read = 0; read < INV_SIZE; read++)
        if (p->inventory[read] != 0) p->inventory[write++] = p->inventory[read];
    for (int i = write; i < INV_SIZE; i++) p->inventory[i] = 0;
    player_print_inventory(p, c);
}

void player_reverse_inventory(struct Player *p, const ItemCatalog *c) {
    if (!p) return;
    for (int i = 0; i < INV_SIZE / 2; i++) {
        int tmp = p->inventory[i];
        p->inventory[i] = p->inventory[INV_SIZE - 1 - i];
        p->inventory[INV_SIZE - 1 - i] = tmp;
    }
    player_print_inventory(p, c);
}

void player_find_item(const struct Player *p, const ItemCatalog *c, const char *query) {
    if (!p || !c || !query || query[0] == '\0') {
        printf("Пустая строка — искать нечего.\n");
        return;
    }
    int id = catalog_find_id(c, query);
    if (id < 0) { printf("Предмет '%s' не найден в каталоге.\n", query); return; }
    int found = 0;
    for (int i = 0; i < INV_SIZE; i++) {
        if (p->inventory[i] == id) { printf("  Найдено в слоте %d\n", i); found = 1; }
    }
    if (!found) printf("  В рюкзаке такого предмета нет.\n");
}
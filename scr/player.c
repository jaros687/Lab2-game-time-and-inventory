#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Player *player_create(const char *name) {
    struct Player *p = malloc(sizeof *p);
    if (!p) return NULL;

    strncpy(p->name, name, PLAYER_NAME - 1);
    p->name[PLAYER_NAME - 1] = '\0';
    p->max_hp = 100;
    p->hp = 100;
    p->max_stamina = 50;
    p->stamina = 50;
    p->gold = 0;
    p->x = -1;
    p->y = -1;
    memset(p->inventory, 0, sizeof(p->inventory));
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
    printf("\n--- Игрок: %s ---\n", p->name);
    printf("HP: %d/%d  Выносливость: %d/%d  Золото: %d\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    printf("Координаты: (%d, %d)\n", p->x, p->y);
}

void player_print_inventory(const struct Player *p) {
    printf("\n--- Инвентарь ---\n");
    for (int i = 0; i < INV_SIZE; i++) {
        printf("Слот %d: [%d]\n", i, p->inventory[i]);
    }
}

bool player_spend_stamina(struct Player *p, int amount) {
    if (!p || amount < 0 || p->stamina < amount) return false;
    p->stamina -= amount;
    return true;
}

void player_restore_stamina(struct Player *p, int amount) {
    if (!p) return;
    p->stamina += amount;
    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
}

void player_take_damage(struct Player *p, int amount) {
    if (!p) return;
    p->hp -= amount;
    if (p->hp < 0) p->hp = 0;
}

void player_heal(struct Player *p, int amount) {
    if (!p) return;
    p->hp += amount;
    if (p->hp > p->max_hp) p->hp = p->max_hp;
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

void player_sort_inventory(struct Player *p) {
    if (!p) return;
    int write = 0;
    for (int read = 0; read < INV_SIZE; read++)
        if (p->inventory[read] != 0) p->inventory[write++] = p->inventory[read];
    for (int i = write; i < INV_SIZE; i++) p->inventory[i] = 0;
    player_print_inventory(p);
}

void player_reverse_inventory(struct Player *p) {
    if (!p) return;
    for (int i = 0; i < INV_SIZE / 2; i++) {
        int tmp = p->inventory[i];
        p->inventory[i] = p->inventory[INV_SIZE - 1 - i];
        p->inventory[INV_SIZE - 1 - i] = tmp;
    }
    player_print_inventory(p);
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#include "utils.h"
#include "player.h"
#include "map.h"
#include "adventure.h"

enum MenuItem {
    MENU_EXIT = 0,
    MENU_CLOCK,
    MENU_WORK,
    MENU_INV_SHOW,
    MENU_INV_PUT,
    MENU_INV_DROP,
    MENU_INV_SORT,
    MENU_INV_REVERSE,
    MENU_INV_FIND,
    MENU_DIARY,
    MENU_ADVENTURE,
    MENU_SUPPLIES,
    MENU_RENAME,
    MENU_COUNT
};

static void print_menu(const char *name) {
    printf("\n===== Весёлый фермер: %s =====\n", name);
    printf(" 0 — Выйти\n");
    printf(" 1 — Посмотреть на часы\n");
    printf(" 2 — Поработать\n");
    printf(" 3 — Заглянуть в рюкзак\n");
    printf(" 4 — Положить предмет\n");
    printf(" 5 — Выбросить предмет\n");
    printf(" 6 — Убраться в рюкзаке\n");
    printf(" 7 — Перевернуть рюкзак\n");
    printf(" 8 — Поиск предмета\n");
    printf(" 9 — Записать в дневник\n");
    printf("10 — Отправиться в приключение\n");
    printf("11 — Расшифровать поставки\n");
    printf("12 — Сменить имя\n");
    printf("===========================\n");
}

int main(void) {
    SetConsoleOutputCP(65001);
    srand((unsigned)time(NULL));

    ItemCatalog catalog;
    catalog_load_default(&catalog);
    if (catalog_load_file(&catalog, ITEMS_FILE) < 0) {
        printf("\n[!] Файл '%s' не найден. Использую стандарт.\n", ITEMS_FILE);
    }

    char name[PLAYER_NAME];
    ask_string("Введите имя фермера: ", name, sizeof(name));
    if (name[0] == '\0') strcpy(name, "Безымянный");

    enum Profession prof = player_choose_profession();
    struct Player *hero = player_create(name, prof);
    if (!hero) { printf("Не хватило памяти.\n"); return 1; }

    int day = 1, hour = 8;
    int choice;

    do {
        print_menu(hero->name);
        choice = ask_int("Ваш выбор: ");

        switch (choice) {
            case MENU_EXIT:
                printf("Прощай, %s!\n", hero->name);
                break;
            case MENU_CLOCK:
                printf("Сейчас День %d, %02d:00\n", day, hour);
                break;
            case MENU_WORK: {
                int h = ask_int("Сколько часов работаем? ");
                if (h <= 0) { printf("Нужно положительное число.\n"); break; }
                int total = hour + h;
                day += total / 24;
                hour = total % 24;
                printf("Отработали. День %d, %02d:00\n", day, hour);
                break;
            }
            case MENU_INV_SHOW:   player_print_inventory(hero, &catalog); break;
            case MENU_INV_PUT: {
                int slot = ask_int("Слот (0-9): ");
                int id   = ask_int("ID предмета (0-9): ");
                player_put_item(hero, &catalog, slot, id);
                break;
            }
            case MENU_INV_DROP: {
                int slot = ask_int("Слот (0-9): ");
                player_drop_item(hero, slot);
                break;
            }
            case MENU_INV_SORT:    player_sort_inventory(hero, &catalog); break;
            case MENU_INV_REVERSE: player_reverse_inventory(hero, &catalog); break;
            case MENU_INV_FIND: {
                char q[PLAYER_NAME];
                ask_string("Название: ", q, sizeof(q));
                player_find_item(hero, &catalog, q);
                break;
            }
            case MENU_DIARY: 
                write_diary(hero, day, hour, &catalog);
                break;
            case MENU_ADVENTURE: 
                adventure_run(hero); 
                break;
            case MENU_SUPPLIES: 
                process_supplies(); 
                break;
            case MENU_RENAME: {
                char new_name[PLAYER_NAME];
                ask_string("Новое имя: ", new_name, sizeof(new_name));
                if (new_name[0]) player_rename(hero, new_name);
                break;
            }
            default:
                printf("Такого пункта нет.\n");
                break;
        }
    } while (choice != MENU_EXIT);

    player_destroy(hero);
    return 0;
}
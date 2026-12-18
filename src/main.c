#ifdef _WIN32
    #include <windows.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "utils.h"
#include "player.h"
#include "map.h"
#include "adventure.h"
#include "save.h"
#include "daily.h"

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
    MENU_SAVE,
    MENU_LOAD,
    MENU_STATS,
    MENU_DAILY,
    MENU_COUNT
};

static void print_menu(const char *name) {
    printf("\n===== Весёлый фермер: %s =====\n", name ? name : "(нет героя)");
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
    printf("13 — Сохранить персонажа\n");
    printf("14 — Загрузить персонажа\n");
    printf("15 — Показать статистику\n");
    printf("16 — Испытание дня (ежедневный забег)\n");
    printf("===========================\n");
}

static void print_final_stats_and_free(struct Player **hero_ref, int day, int hour) {
    if (!hero_ref || !*hero_ref) return;
    printf("\n=== Итоговая статистика перед выходом ===\n");
    printf("День %d, %02d:00\n", day, hour);
    player_print(*hero_ref);
    player_print_stats(*hero_ref);
    player_destroy(*hero_ref);
    *hero_ref = NULL;
}

int main(int argc, char *argv[]) {    
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    srand((unsigned)time(NULL));

    ItemCatalog catalog;
    catalog_load_default(&catalog);
    if (catalog_load_file(&catalog, ITEMS_FILE) < 0) {
        printf("\n[!] Файл '%s' не найден. Использую стандарт.\n", ITEMS_FILE);
    }

    struct Player *hero = NULL;
    int day = 1, hour = 8;
    char name[PLAYER_NAME];

    if (argc > 1) {
        printf("[*] Попытка быстрой загрузки из '%s'...\n", argv[1]);
        if (load_player(&hero, &day, &hour, &catalog, argv[1]) != 0) {
            printf("[!] Не удалось загрузить — запускаем обычный режим.\n");
            hero = NULL;
        }
    }

    if (!hero) {
        ask_string("Введите имя фермера: ", name, sizeof(name));
        if (name[0] == '\0') strcpy(name, "Безымянный");
        enum Profession prof = player_choose_profession();
        hero = player_create(name, prof);
        if (!hero) { printf("Не хватило памяти.\n"); return 1; }
    } else {
        printf("[+] Герой '%s' готов к работе.\n", hero->name);
    }

    int choice;
    do {
        print_menu(hero ? hero->name : "");
        choice = ask_int("Ваш выбор: ");

        switch (choice) {
            case MENU_EXIT:
                printf("Прощай, %s!\n", hero ? hero->name : "фермер");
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
            case MENU_INV_SHOW:
                player_print_inventory(hero, &catalog);
                break;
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
            case MENU_INV_SORT:
                player_sort_inventory(hero, &catalog);
                break;

            case MENU_INV_REVERSE:
                player_reverse_inventory(hero, &catalog);
                break;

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

            case MENU_DAILY: {
                daily_run(hero);
                srand((unsigned)time(NULL));
                break;
            }
            case MENU_SAVE: {
                if (hero) save_player(hero, day, hour, SAVE_FILE_DEFAULT);
                else printf("[!] Нет персонажа для сохранения.\n");
                break;
            }
            case MENU_LOAD: {
                struct Player *new_hero = NULL;
                int nd = 1, nh = 8;
                if (load_player(&new_hero, &nd, &nh, &catalog, SAVE_FILE_DEFAULT) == 0) {
                    if (hero) player_destroy(hero);
                    hero = new_hero;
                    day = nd; hour = nh;
                }
                break;
            }
            case MENU_STATS:
                if (hero) player_print_stats(hero);
                else printf("[!] Нет персонажа.\n");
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

    if (hero) {
        player_print_stats(hero);
        player_destroy(hero);
    }
    return 0;
}
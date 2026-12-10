#include "utils.h"
#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void catalog_load_default(ItemCatalog *c) {
    if (!c) return;
    const char *defaults[MAX_ITEMS] = {
        "Пусто", "Дерево", "Камень", "Семена_пшеницы", "Яблоко",
        "Железо", "Уголь", "Пшеница", "Инструмент", "Ткань"
    };
    for (int i = 0; i < MAX_ITEMS; i++) {
        strncpy(c->names[i], defaults[i], MAX_NAME_LEN - 1);
        c->names[i][MAX_NAME_LEN - 1] = '\0';
    }
}

int catalog_load_file(ItemCatalog *c, const char *filename) {
    if (!c || !filename) return -1;
    FILE *f = fopen(filename, "r");
    if (!f) return -1;

    char tmp[MAX_ITEMS][MAX_NAME_LEN];
    char line[MAX_NAME_LEN * 2];
    int idx = 0;

    while (idx < MAX_ITEMS && fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] != '\n' && !feof(f)) {
            int ch; while ((ch = fgetc(f)) != '\n' && ch != EOF) { }
        }
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
        if (len == 0) continue;
        strncpy(tmp[idx], line, MAX_NAME_LEN - 1);
        tmp[idx][MAX_NAME_LEN - 1] = '\0';
        idx++;
    }
    fclose(f);

    for (int i = 0; i < idx; i++) {
        strncpy(c->names[i], tmp[i], MAX_NAME_LEN - 1);
        c->names[i][MAX_NAME_LEN - 1] = '\0';
    }
    return idx;
}

const char *catalog_name_of(const ItemCatalog *c, int id) {
    if (!c || id < 0 || id >= MAX_ITEMS) return "Неизвестно";
    return c->names[id];
}

int catalog_find_id(const ItemCatalog *c, const char *name) {
    if (!c || !name) return -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(c->names[i], name) == 0) return i;
    }
    return -1;
}

void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

int ask_int(const char *question) {
    int value;
    while (1) {
        printf("%s", question);
        int r = scanf("%d", &value);
        if (r == EOF) { printf("\nКонец сессии. Выход.\n"); exit(0); }
        if (r == 1) { clear_input(); return value; }
        clear_input();
        printf("Не думаю что это число. Попробуй ещё раз.\n");
    }
}

void ask_string(const char *question, char *buf, int size) {
    if (size <= 1) { if (size == 1) buf[0] = '\0'; return; }
    printf("%s", question);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nВвод закрыт. Выход.\n");
        exit(0);
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    else clear_input();
}

bool ask_yes_no(const char *question) {
    char buf[16]; // Увеличили размер на всякий случай
    ask_string(question, buf, sizeof(buf));
    return buf[0] == 'y' || buf[0] == 'Y'; // Оставили только английские
}

void write_diary(const struct Player *p, int day, int hour, const ItemCatalog *c) {
    if (!p) return;
    FILE *f = fopen(DIARY_FILE, "a");
    if (!f) { printf("[!] Не удалось открыть '%s'.\n", DIARY_FILE); return; }

    fprintf(f, "========================================\n");
    fprintf(f, "Фермер: %s (%s)\n", p->name, profession_name(p->profession));
    fprintf(f, "День %d, %02d:00\n", day, hour);
    fprintf(f, "HP: %d/%d  Выносливость: %d/%d  Золото: %d\n",
            p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    fprintf(f, "Инвентарь:\n");
    for (int i = 0; i < INV_SIZE; i++) {
        fprintf(f, "  Слот %d: [%d] - %s\n", i, p->inventory[i], catalog_name_of(c, p->inventory[i]));
    }
    fprintf(f, "========================================\n\n");
    fclose(f);
    printf("[+] Состояние записано в '%s'.\n", DIARY_FILE);
}

void write_adventure_diary(int day, int depth, int res_collected, int mons_killed) {
    FILE *f = fopen(DIARY_FILE, "a");
    if (!f) return;
    fprintf(f, "\n=== ОТЧЕТ О ПОХОДЕ ===\n");
    fprintf(f, "День: %d | Достигнутый этаж: %d\n", day, depth);
    fprintf(f, "Собрано ресурсов: %d | Побеждено монстров: %d\n", res_collected, mons_killed);
    fprintf(f, "======================\n\n");
    fclose(f);
    printf("[+] Отчет о походе записан в '%s'.\n", DIARY_FILE);
}

int process_supplies(void) {
    FILE *in = fopen(INPUT_FILE, "r");
    if (!in) { printf("[!] Файл '%s' не найден.\n", INPUT_FILE); return -1; }

    char names[MAX_SUPPLIES][MAX_SUPPLY_NAME];
    long counts[MAX_SUPPLIES];
    int  total = 0;
    char line[256];

    while (fgets(line, sizeof(line), in)) {
        char *q = line; while (*q && isspace((unsigned char)*q)) q++;
        if (*q == '\0') continue;

        char name[MAX_SUPPLY_NAME]; long amount;
        if (sscanf(q, "%63s %ld", name, &amount) != 2 || amount < 0) continue;

        if (total >= MAX_SUPPLIES) break;

        int found = -1;
        for (int i = 0; i < total; i++) {
            if (strcmp(names[i], name) == 0) { found = i; break; }
        }
        if (found >= 0) counts[found] += amount;
        else {
            strncpy(names[total], name, MAX_SUPPLY_NAME - 1);
            names[total][MAX_SUPPLY_NAME - 1] = '\0';
            counts[total] = amount;
            total++;
        }
    }
    fclose(in);

    printf("\n--- Ведомость ---\n");
    for (int i = 0; i < total; i++) printf("%s: %ld шт.\n", names[i], counts[i]);
    if (total == 0) printf("(нет данных)\n");

    FILE *out = fopen(OUTPUT_FILE, "w");
    if (!out) return -1;
    fprintf(out, "Ведомость\n-----------\n");
    for (int i = 0; i < total; i++) fprintf(out, "%s: %ld шт.\n", names[i], counts[i]);
    fclose(out);
    printf("[+] Записано в '%s'.\n", OUTPUT_FILE);
    return 0;
}
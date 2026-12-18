#include "save.h"
#include "player.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int save_file_exists(const char *filename) {
    if (!filename) return 0;
    FILE *f = fopen(filename, "r");
    if (!f) return 0;
    fclose(f);
    return 1;
}

int save_player(const struct Player *p, int day, int hour, const char *filename) {
    if (!p || !filename) return -1;
    FILE *f = fopen(filename, "w");
    if (!f) {
        printf("[!] Не удалось открыть '%s' для записи.\n", filename);
        return -1;
    }
    fprintf(f, "%s\n", SAVE_MAGIC);
    fprintf(f, "name=%s\n", p->name);
    fprintf(f, "prof=%d\n", (int)p->profession);
    fprintf(f, "hp=%d\n", p->hp);
    fprintf(f, "max_hp=%d\n", p->max_hp);
    fprintf(f, "stamina=%d\n", p->stamina);
    fprintf(f, "max_stamina=%d\n", p->max_stamina);
    fprintf(f, "gold=%d\n", p->gold);
    fprintf(f, "attack=%d\n", p->attack);
    fprintf(f, "defense=%d\n", p->defense);
    fprintf(f, "day=%d\n", day);
    fprintf(f, "hour=%d\n", hour);
    fprintf(f, "inv=");
    for (int i = 0; i < INV_SIZE; i++)
        fprintf(f, "%d%s", p->inventory[i], (i < INV_SIZE - 1) ? "," : "\n");
    const struct Stats *s = &p->stats;
    fprintf(f, "st_steps=%ld\n", s->total_steps);
    fprintf(f, "st_res=%d\n", s->resources_gathered);
    fprintf(f, "st_heal=%d\n", s->heal_collected);
    fprintf(f, "st_mon=%d\n", s->monsters_killed);
    fprintf(f, "st_depth=%d\n", s->max_depth);
    fprintf(f, "st_dmgd=%d\n", s->max_damage_dealt);
    fprintf(f, "st_dmgt=%d\n", s->max_damage_taken);
    fprintf(f, "st_mint=%ld\n", s->min_floor_time);
    fprintf(f, "st_ptime=%ld\n", s->total_play_time);
    fprintf(f, "st_adv=%d\n", s->adventures_count);
    fclose(f);
    printf("[+] Персонаж '%s' сохранён в '%s'.\n", p->name, filename);
    return 0;
}

static int parse_kv(const char *line, char *key, size_t ksz,
                    char *val, size_t vsz) {
    const char *eq = strchr(line, '=');
    if (!eq) return 0;
    size_t klen = (size_t)(eq - line);
    if (klen >= ksz) klen = ksz - 1;
    memcpy(key, line, klen);
    key[klen] = '\0';
    strncpy(val, eq + 1, vsz - 1);
    val[vsz - 1] = '\0';
    size_t vlen = strlen(val);
    while (vlen > 0 && (val[vlen - 1] == '\n' || val[vlen - 1] == '\r'))
        val[--vlen] = '\0';
    return 1;
}

int load_player(struct Player **out_p, int *out_day, int *out_hour,
                const ItemCatalog *cat, const char *filename) {
    if (!out_p || !filename) return -1;
    (void)cat;

    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("[!] Файл сохранения '%s' не найден.\n", filename);
        return -1;
    }

    char line[512];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        line[--len] = '\0';
    if (strcmp(line, SAVE_MAGIC) != 0) {
        printf("[!] Файл '%s' повреждён (неверный заголовок).\n", filename);
        fclose(f);
        return -1;
    }

    struct Player tmp;
    memset(&tmp, 0, sizeof(tmp));
    int prof = PROF_FARMER;
    int day = 1, hour = 8;
    int have_name = 0;

    while (fgets(line, sizeof(line), f)) {
        char key[64], val[256];
        if (!parse_kv(line, key, sizeof(key), val, sizeof(val))) continue;

        if (strcmp(key, "name") == 0) {
            strncpy(tmp.name, val, PLAYER_NAME - 1);
            tmp.name[PLAYER_NAME - 1] = '\0';
            have_name = 1;
        } else if (strcmp(key, "prof") == 0) prof = atoi(val);
        else if (strcmp(key, "hp") == 0) tmp.hp = atoi(val);
        else if (strcmp(key, "max_hp") == 0) tmp.max_hp = atoi(val);
        else if (strcmp(key, "stamina") == 0) tmp.stamina = atoi(val);
        else if (strcmp(key, "max_stamina") == 0) tmp.max_stamina = atoi(val);
        else if (strcmp(key, "gold") == 0) tmp.gold = atoi(val);
        else if (strcmp(key, "attack") == 0) tmp.attack = atoi(val);
        else if (strcmp(key, "defense") == 0) tmp.defense = atoi(val);
        else if (strcmp(key, "day") == 0) day = atoi(val);
        else if (strcmp(key, "hour") == 0) hour = atoi(val);
        else if (strcmp(key, "inv") == 0) {
            char *tok = strtok(val, ",");
            int i = 0;
            while (tok && i < INV_SIZE) {
                tmp.inventory[i++] = atoi(tok);
                tok = strtok(NULL, ",");
            }
        }
        else if (strcmp(key, "st_steps") == 0) tmp.stats.total_steps = atol(val);
        else if (strcmp(key, "st_res") == 0) tmp.stats.resources_gathered = atoi(val);
        else if (strcmp(key, "st_heal") == 0) tmp.stats.heal_collected = atoi(val);
        else if (strcmp(key, "st_mon") == 0) tmp.stats.monsters_killed = atoi(val);
        else if (strcmp(key, "st_depth") == 0) tmp.stats.max_depth = atoi(val);
        else if (strcmp(key, "st_dmgd") == 0) tmp.stats.max_damage_dealt = atoi(val);
        else if (strcmp(key, "st_dmgt") == 0) tmp.stats.max_damage_taken = atoi(val);
        else if (strcmp(key, "st_mint") == 0) tmp.stats.min_floor_time = atol(val);
        else if (strcmp(key, "st_ptime") == 0) tmp.stats.total_play_time = atol(val);
        else if (strcmp(key, "st_adv") == 0) tmp.stats.adventures_count = atoi(val);
    }
    fclose(f);

    if (!have_name) {
        printf("[!] Файл '%s' повреждён (нет имени).\n", filename);
        return -1;
    }

    struct Player *p = malloc(sizeof(struct Player));
    if (!p) { printf("[!] Нет памяти.\n"); return -1; }
    *p = tmp;
    p->profession = (enum Profession)prof;
    if (p->max_hp <= 0) player_apply_profession(p, p->profession);
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
    if (p->attack <= 0) p->attack = 5;
    if (p->defense <= 0) p->defense = 2;
    p->x = -1; p->y = -1;

    *out_p = p;
    if (out_day) *out_day = day;
    if (out_hour) *out_hour = hour;

    printf("[+] Персонаж '%s' загружен из '%s'.\n", p->name, filename);
    return 0;
}
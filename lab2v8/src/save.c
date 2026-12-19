#define _CRT_SECURE_NO_WARNINGS
#include "save.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define SAVE_HEADER "FARMER_SAVE_V1"

// [S]
void savePlayerText(const struct Player* player, int day, int hour) {
    FILE* f = fopen(SAVE_FILE_NAME, "w");
    if (f == NULL) {
        printf("!Ошибка! Не удалось открыть %s для записи.\n\n", SAVE_FILE_NAME);
        return;
    }

    fprintf(f, "%s\n", SAVE_HEADER);
    fprintf(f, "%s\n", player->name);
    fprintf(f, "%d %d %d %d %d\n",
        player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
    fprintf(f, "%d %d %d %d\n",
        player->attack, player->defense,
        player->resources_gathered, player->monsters_defeated);
    fprintf(f, "%d\n", (int)player->active_relic.effect);  
    fprintf(f, "%d %d\n", player->x, player->y);

    for (int i = 0; i < MAX_ITEMS; i++) {
        fprintf(f, "%d ", player->inventory[i]);
    }
    fprintf(f, "\n");

    fprintf(f, "%d %d\n", day, hour);

    fprintf(f, "%ld %d %d %d %d\n",
        player->stats.steps_total,
        player->stats.resources_mined,
        player->stats.medkits_total,
        player->stats.monsters_defeated,
        player->stats.max_maps_reached);
    fprintf(f, "%d %d\n",
        player->stats.max_damage_dealt,
        player->stats.max_damage_taken);
    fprintf(f, "%.1f %.1f\n",
        player->stats.best_maps_time,
        player->stats.total_play_time);

    fclose(f);
    printf("Персонаж '%s' сохранён в файл %s.\n\n", player->name, SAVE_FILE_NAME);
}

// [L] 
int loadPlayerFromFile(struct Player** player, int* day, int* hour, const char* filename) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) {
        printf("Файл сохранения '%s' не найден. Сначала сохранитесь пунктом [S].\n\n",
            filename);
        return 0;
    }

    char header[32];
    if (fgets(header, sizeof(header), f) == NULL ||
        strncmp(header, SAVE_HEADER, strlen(SAVE_HEADER)) != 0) {
        printf("!Ошибка! Файл сохранения повреждён (неверный формат).\n\n");
        fclose(f);
        return 0;
    }

    char nameBuf[MAX_FARMER_NAME];
    if (fgets(nameBuf, sizeof(nameBuf), f) == NULL) {
        printf("!Ошибка! Файл повреждён (не удалось прочитать имя).\n\n");
        fclose(f);
        return 0;
    }
    size_t len = strlen(nameBuf);
    if (len > 0 && nameBuf[len - 1] == '\n') nameBuf[len - 1] = '\0';

    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) {
        printf("!Ошибка! Не удалось выделить память под персонажа.\n\n");
        fclose(f);
        return 0;
    }

    int ok = 1;
    int relicEffect = 0;

    if (fscanf(f, "%d %d %d %d %d", &p->hp, &p->max_hp, &p->stamina,
        &p->max_stamina, &p->gold) != 5) ok = 0;

    if (ok && fscanf(f, "%d %d %d %d", &p->attack, &p->defense,
        &p->resources_gathered, &p->monsters_defeated) != 4) ok = 0;

    if (ok && fscanf(f, "%d", &relicEffect) != 1) ok = 0;

    if (ok && fscanf(f, "%d %d", &p->x, &p->y) != 2) ok = 0;

    if (ok) {
        for (int i = 0; i < MAX_ITEMS; i++) {
            if (fscanf(f, "%d", &p->inventory[i]) != 1) { ok = 0; break; }
        }
    }

    if (ok && fscanf(f, "%d %d", day, hour) != 2) ok = 0;

    if (ok && fscanf(f, "%ld %d %d %d %d",
        &p->stats.steps_total,
        &p->stats.resources_mined,
        &p->stats.medkits_total,
        &p->stats.monsters_defeated,
        &p->stats.max_maps_reached) != 5) ok = 0;

    if (ok && fscanf(f, "%d %d",
        &p->stats.max_damage_dealt,
        &p->stats.max_damage_taken) != 2) ok = 0;

    if (ok && fscanf(f, "%lf %lf",
        &p->stats.best_maps_time,
        &p->stats.total_play_time) != 2) ok = 0;

    fclose(f);

    if (!ok) {
        printf("!Ошибка! Файл сохранения повреждён (не хватает данных).\n\n");
        printMemoryFree(p);
        free(p);
        return 0;
    }

    strncpy(p->name, nameBuf, MAX_FARMER_NAME - 1);
    p->name[MAX_FARMER_NAME - 1] = '\0';
    p->active_relic = relicByEffect(relicEffect);

    if (*player != NULL) {
        printStats(*player);
        deletePlayer(player);
    }

    *player = p;
    printf("Персонаж '%s' загружен! День %d, %02d:00. Готов к бою!\n\n",
        (*player)->name, *day, *hour);
    return 1;
}

int loadPlayerText(struct Player** player, int* day, int* hour) {
    return loadPlayerFromFile(player, day, hour, SAVE_FILE_NAME);
}

// бинарная сериализация 
void savePlayerBinary(const struct Player* player, int day, int hour) {
    FILE* f = fopen(SAVE_BIN_FILE_NAME, "wb");
    if (f == NULL) {
        printf("!Ошибка! Не удалось открыть %s для записи.\n\n", SAVE_BIN_FILE_NAME);
        return;
    }

    const char header[] = "FARMER_SAVE_B1";
    fwrite(header, sizeof(header), 1, f);

    fwrite(&day, sizeof(int), 1, f);
    fwrite(&hour, sizeof(int), 1, f);

    fwrite(player, sizeof(struct Player), 1, f);

    fclose(f);
}

int loadPlayerBinary(struct Player** player, int* day, int* hour) {
    FILE* f = fopen(SAVE_BIN_FILE_NAME, "rb");
    if (f == NULL) {
        printf("Бинарный файл '%s' не найден.\n\n", SAVE_BIN_FILE_NAME);
        return 0;
    }

    char header[15];
    if (fread(header, sizeof(header), 1, f) != 1 ||
        strncmp(header, "FARMER_SAVE_B1", 14) != 0) {
        printf("!Ошибка! Файл %s повреждён (неверный формат).\n\n", SAVE_BIN_FILE_NAME);
        fclose(f);
        return 0;
    }

    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) {
        printf("!Ошибка! Не удалось выделить память под персонажа.\n\n");
        fclose(f);
        return 0;
    }

    int d = 0, h = 0;
    if (fread(&d, sizeof(int), 1, f) != 1 ||
        fread(&h, sizeof(int), 1, f) != 1 ||
        fread(p, sizeof(struct Player), 1, f) != 1) {
        printf("!Ошибка! Файл %s повреждён (не хватает данных).\n\n", SAVE_BIN_FILE_NAME);
        printMemoryFree(p);
        free(p);
        fclose(f);
        return 0;
    }
    fclose(f);
    p->active_relic = relicByEffect((int)p->active_relic.effect);

    if (*player != NULL) {
        printStats(*player);
        deletePlayer(player);
    }

    *player = p;
    *day = d;
    *hour = h;
    printf("Персонаж '%s' загружен из бинарного файла! День %d, %02d:00.\n\n",
        (*player)->name, *day, *hour);
    return 1;
}
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <windows.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

#include "utils.h"
#include "player.h"
#include "map.h"
#include "save.h"

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    srand((unsigned)time(NULL));

    // старт отсчёта реального времени игровой сессии
    time_t session_start = time(NULL);

    // персонажа изначально нет
    struct Player* player = NULL;
    struct Map* map = NULL;

    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    loadItemNames(item_names);

    int current_day = START_DAY;
    int current_hour = START_HOUR;

    //быстрая загрузка через аргумент командной строки
    if (argc > 1) {
        printf("Передан аргумент: '%s'. Пробуем загрузить профиль...\n", argv[1]);
        if (loadPlayerFromFile(&player, &current_day, &current_hour, argv[1])) {
            printf("Профиль загружен. С возвращением!\n\n");
        }
        else {
            printf("Игра запускается в обычном режиме (без персонажа).\n\n");
        }
    }

    while (1) {
        printf("=== МЕНЮ ФЕРМЕРА ===\n");
        printf("[0] Выход\n");
        printf("[1] Создать / пересоздать персонажа\n");
        printf("[2] Карточка персонажа\n");
        printf("[3] Время и режим дня\n");
        printf("[4] Посмотреть инвентарь\n");
        printf("[5] Положить предмет в слот\n");
        printf("[6] Выбросить предмет\n");
        printf("[7] Быстрый доступ (В8)\n");
        printf("[8] Поиск предмета по названию\n");
        printf("[9] Сделать запись в дневник (diary.txt)\n");
        printf("[10] Отправиться в приключение\n");
        printf("[11] Анализатор логов (input.txt -> output.txt)\n");
        printf("[P] Показать статистику героя\n");
        printf("[S] Сохранить персонажа (save.txt)\n");
        printf("[L] Загрузить персонажа\n");

        int choice = getIntSafe("Выберите действие: ");

        if (choice == 'p') {
            if (!playerExists(player)) continue;
            printStats(player);
            continue;
        }

        if (choice == 's') {
            if (!playerExists(player)) continue;

            //прибавляем время сессии к общему и перезапускаем отсчёт
            player->stats.total_play_time += difftime(time(NULL), session_start);
            session_start = time(NULL);

            savePlayerText(player, current_day, current_hour);
            savePlayerBinary(player, current_day, current_hour);

            {
                int sz_txt = fileSize(SAVE_FILE_NAME);
                int sz_bin = fileSize(SAVE_BIN_FILE_NAME);
                printf("Размер текстового файла: %d байт, бинарного: %d байт.\n\n",
                    sz_txt, sz_bin);
            }
            continue;
        }
        if (choice == 'l') {
            loadPlayerText(&player, &current_day, &current_hour);
            continue;
        }

        switch (choice) {
        case 0:
            //итоговая статистика перед очищением памяти
            if (playerExists(player)) {
                //последняя сессия тоже идёт в копилку
                player->stats.total_play_time += difftime(time(NULL), session_start);
                printStats(player);
            }
            deletePlayer(&player);
            freeMap(&map);
            printf("Пока, фермер!\n");
            return 0;

        case 1:
            ensurePlayer(&player);
            break;

        case 2:
            if (!playerExists(player)) break;
            showPlayerCard(player, current_day, current_hour, item_names);
            break;

        case 3:
            showTimeMenu(player, &current_day, &current_hour);
            break;

        case 4:
            if (!playerExists(player)) break;
            printInventory(player->inventory, item_names);
            break;

        case 5:
            if (!playerExists(player)) break;
            putItem(player->inventory, item_names);
            break;

        case 6:
            if (!playerExists(player)) break;
            dropItem(player->inventory, item_names);
            break;

        case 7:
            if (!playerExists(player)) break;
            quickAccess(player->inventory, item_names);
            break;

        case 8:
            if (!playerExists(player)) break;
            searchItemByName(player->inventory, item_names);
            break;

        case 9:
            if (!playerExists(player)) break;
            writeDiary(player->name, current_day, current_hour, player->inventory, item_names);
            break;

        case 10:
            if (!playerExists(player)) break;
            if (player->stamina <= 0) {
                printf("Выносливость на нуле! Сначала отдохните (пункт [3] -> Отдых).\n\n");
                break;
            }
            if (current_hour == NIGHT_HOUR) {
                printf("Уже 02:00 ночи — в приключение нельзя! Пора спать.\n\n");
                break;
            }

            //сброс счётчиков перед новой вылазкой
            player->resources_gathered = 0;
            player->monsters_defeated = 0;

            startAdventure(&map, player, &current_day, &current_hour, item_names);
            break;

        case 11:
            analyzeLogs(INPUT_LOG_FILE, OUTPUT_LOG_FILE);
            break;

        default:
            printf("Неверный выбор. Попробуйте еще раз.\n\n");
            break;
        }
    }
}

#define _CRT_SECURE_NO_WARNINGS
#include "map.h"
#include "player.h"
#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// это типа старый createMap
static char** allocGrid(int width, int height) {
    char** grid = (char**)malloc(height * sizeof(char*));
    if (grid == NULL) return NULL;

    for (int i = 0; i < height; i++) {
        grid[i] = (char*)malloc(width * sizeof(char));
        if (grid[i] == NULL) {
            for (int j = 0; j < i; j++) free(grid[j]);
            free(grid);
            return NULL;
        }
    }
    return grid;
}

// динамическое выделение самой структуры карты
struct Map* createMapObject(void) {
    struct Map* m = (struct Map*)malloc(sizeof(struct Map));
    if (m == NULL) return NULL;

    m->grid = NULL;
    m->width = 0;
    m->height = 0;
    m->heroX = 0;
    m->heroY = 0;
    m->underHero = CHAR_EMPTY;
    m->mode = MODE_FOREST;
    m->mapsTravelled = 0;
    m->active = 0;
    m->entities = NULL;
    m->entity_count = 0;
    return m;
}

void freeMap(struct Map** mapPtr) {
    //если указатель на указатель или сама карта NULL сразу выходим
    if (mapPtr == NULL || *mapPtr == NULL) {
        return;
    }

    struct Map* map = *mapPtr;

    // сначала сущности
    if (map->entities != NULL) {
        freeEntities(&map->entities); // эта функция сама обнулит указатель внутри
        map->entity_count = 0;
    }

    // сетка
    if (map->grid != NULL && map->height > 0) {
        for (int i = 0; i < map->height; i++) {
            free(map->grid[i]);
            map->grid[i] = NULL;
        }
        free(map->grid);
        map->grid = NULL;
    }

    // освобождаем саму структуру карты
    printMemoryFree(map);
    free(map);

    // обнуляем внешний указатель, чтобы он точно стал NULL
    *mapPtr = NULL;
}

void printMap(const struct Map* map) {
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            char ch = map->grid[y][x];
            //живая сущность рисуется поверх клетки
            Entity* ent = findEntityAt(map->entities, map->entity_count, x, y);
            if (ent != NULL) ch = ent->symbol;
            putchar(ch);
        }
        putchar('\n');
    }
}

void printHUD(const struct Player* player, const struct Map* map, int day, int hour) {
    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Карта: %d | Время: день %d, %02d:00\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold,
        map->mapsTravelled,
        day, hour);

    if (player->active_relic.effect == RELIC_NONE)
        printf("Реликвия: нет\n");
    else
        printf("Реликвия: %s\n", player->active_relic.name);
}

// generateForest теперь пишет в структуру
void generateForest(struct Map* map) {
    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);

    map->grid = allocGrid(w, h);
    if (map->grid == NULL) return;
    map->width = w;
    map->height = h;

    // заполняем пустотой и травой (деревья и камни теперь — сущности в массиве)
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            map->grid[y][x] = (rand() % 2 == 0) ? CHAR_EMPTY : CHAR_GRASS;
        }
    }

    // замыкаем карту стенами по краям
    for (int x = 0; x < w; x++) {
        map->grid[0][x] = CHAR_WALL;
        map->grid[h - 1][x] = CHAR_WALL;
    }
    for (int y = 0; y < h; y++) {
        map->grid[y][0] = CHAR_WALL;
        map->grid[y][w - 1] = CHAR_WALL;
    }

    // ставим вход в пещеру O
    int caveX, caveY;
    do {
        caveX = rand() % w;
        caveY = rand() % h;
    } while (map->grid[caveY][caveX] != CHAR_EMPTY && map->grid[caveY][caveX] != CHAR_GRASS);
    map->grid[caveY][caveX] = CHAR_CAVE;

    // ставим костёр
    int fireX, fireY;
    do {
        fireX = rand() % w;
        fireY = rand() % h;
    } while (map->grid[fireY][fireX] != CHAR_EMPTY && map->grid[fireY][fireX] != CHAR_GRASS);
    map->grid[fireY][fireX] = CHAR_CAMPFIRE;

    // ставим героя
    do {
        map->heroX = rand() % w;
        map->heroY = rand() % h;
    } while (map->grid[map->heroY][map->heroX] != CHAR_EMPTY && map->grid[map->heroY][map->heroX] != CHAR_GRASS);
    map->underHero = map->grid[map->heroY][map->heroX];
    map->grid[map->heroY][map->heroX] = CHAR_HERO;

    // массив сущностей этой карты (старые, если были, чистим)
    freeEntities(&map->entities);
    map->entities = generateEntities(map, &map->entity_count);
}

//generateCave теперь пишет в структуру
void generateCave(struct Map* map) {
    int w = CAVE_MIN_SIZE + rand() % (CAVE_MAX_SIZE - CAVE_MIN_SIZE + 1);
    int h = CAVE_MIN_SIZE + rand() % (CAVE_MAX_SIZE - CAVE_MIN_SIZE + 1);

    map->grid = allocGrid(w, h);
    if (map->grid == NULL) return;
    map->width = w;
    map->height = h;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (rand() % PERCENT_MAX < CAVE_WALL_CHANCE) {
                map->grid[y][x] = CHAR_WALL;
            }
            else {
                map->grid[y][x] = (rand() % 2 == 0) ? CHAR_EMPTY : CHAR_GRASS;
            }
        }
    }

    for (int x = 0; x < w; x++) {
        map->grid[0][x] = CHAR_WALL;
        map->grid[h - 1][x] = CHAR_WALL;
    }
    for (int y = 0; y < h; y++) {
        map->grid[y][0] = CHAR_WALL;
        map->grid[y][w - 1] = CHAR_WALL;
    }

    // ставим выход O (вернёт в лес)
    int exitX, exitY;
    do {
        exitX = rand() % w;
        exitY = rand() % h;
    } while (map->grid[exitY][exitX] != CHAR_EMPTY && map->grid[exitY][exitX] != CHAR_GRASS);
    map->grid[exitY][exitX] = CHAR_CAVE;

    // ставим героя
    do {
        map->heroX = rand() % w;
        map->heroY = rand() % h;
    } while (map->grid[map->heroY][map->heroX] != CHAR_EMPTY && map->grid[map->heroY][map->heroX] != CHAR_GRASS);
    map->underHero = map->grid[map->heroY][map->heroX];
    map->grid[map->heroY][map->heroX] = CHAR_HERO;

    // массив сущностей этой карты
    freeEntities(&map->entities);
    map->entities = generateEntities(map, &map->entity_count);
}

// установка рекорда скорости карты: таймер стопается при переходе на следующую
static void updateFloorRecord(struct Player* player, double floor_time) {
    if (player->stats.best_maps_time < 0 || floor_time < player->stats.best_maps_time) {
        player->stats.best_maps_time = floor_time;
        printf("Новый рекорд скорости карты: %.0f сек!\n", floor_time);
    }
}

// переход через вход в пещеру O
// смена карты тратит стамину, время и приносит золото
int moveToNextMap(struct Map* map, struct Player* player, int* day, int* hour,
    time_t* floor_start) {
    // стопаем таймер текущей карты и фиксируем рекорд
    updateFloorRecord(player, difftime(time(NULL), *floor_start));

    // освобождаем старую 
    for (int i = 0; i < map->height; i++) free(map->grid[i]);
    free(map->grid);
    map->grid = NULL;

    if (map->mode == MODE_FOREST) {
        map->mode = MODE_CAVE;
        printf("\nВы вошли в пещеру!\n");
        generateCave(map);
    }
    else {
        map->mode = MODE_FOREST;
        printf("\nВы вышли из пещеры в лес!\n");
        generateForest(map);
    }

    if (map->grid == NULL) {
        printf("!Ошибка! Не удалось создать новую карту.\n");
        map->active = 0;
        return 0;
    }

    map->mapsTravelled++;
    // рекорд дальности в статистику
    if (map->mapsTravelled > player->stats.max_maps_reached)
        player->stats.max_maps_reached = map->mapsTravelled;
    printf("=== Пройдено карт: %d ===\n", map->mapsTravelled);

    // таймер заново для новой карты
    *floor_start = time(NULL);

    // переход на новую карту. стамина зависит от сапог-скороходов
    int mapChangeCost = FLOOR_STAMINA_COST;
    if (player->active_relic.effect == RELIC_QUICK) {
        mapChangeCost = RELIC_QUICK_COST;   // сапоги 1 вместо 5
        printf("Сапоги-скороходы облегчили переход! (-%d выносливости)\n", mapChangeCost);
    }
    player->stamina -= mapChangeCost;

    int reward = BASE_REWARD * map->mapsTravelled;
    if (player->active_relic.effect == RELIC_GREED) {
        reward *= 2;                        // кольцо жадности x2
        printf("Кольцо жадности удваивает награду!\n");
    }
    player->gold += reward;
    printf("Награда за новую карту: +%d золота!\n", reward);

    //шанс 20% на реликвию
    if (rand() % PERCENT_MAX < RELIC_DROP_CHANCE) {
        Relic found = generateRandomRelic();
        printf("\n!!! НАЙДЕНА РЕЛИКВИЯ: %s !!!\n", found.name);
        printf("[1] Надеть (старый талисман пропадёт)\n");
        printf("[2] Продать за %d золотых\n", RELIC_SELL_PRICE);
        int choice = getIntSafe("Ваш выбор: ");
        if (choice == 1) {
            player->active_relic = found;
            printf("Вы надели: %s\n", found.name);
        }
        else {
            player->gold += RELIC_SELL_PRICE;
            printf("Вы продали реликвию за %d золота.\n", RELIC_SELL_PRICE);
        }
    }

    (*hour) += 1;
    if (*hour >= DAY_HOURS) {
        *hour -= DAY_HOURS;
        (*day)++;
    }
    return 1;
}

// moveHero  
// глобальные переменные заменены полями структуры
int moveHero(struct Map* map, int dx, int dy) {
    int newX = map->heroX + dx;
    int newY = map->heroY + dy;

    if (newX < 0 || newX >= map->width || newY < 0 || newY >= map->height) {
        printf("За край нельзя — карта окружена стенами!\n");
        return 0;
    }

    char target = map->grid[newY][newX];

    if (target == CHAR_TREE || target == CHAR_ROCK || target == CHAR_WALL) {
        printf("Там препятствие!\n");
        return 0;
    }

    map->grid[map->heroY][map->heroX] = map->underHero;

    map->heroX = newX;
    map->heroY = newY;
    map->underHero = target;

    if (target == CHAR_CAVE) {
        return 1; // переход обработается в startAdventure через moveToNextMap
    }

    map->grid[newY][newX] = CHAR_HERO;
    return 1;
}

void startAdventure(struct Map** mapPtr, struct Player* player, int* day, int* hour,
    const char names[][MAX_NAME_LEN]) {
    struct Map* map = createMapObject();
    if (map == NULL) {
        printf("!Ошибка! Не удалось выделить память под карту.\n\n");
        return;
    }

    map->mode = MODE_FOREST;
    map->active = 1;
    map->mapsTravelled = 1;
    //первая карта тоже учитывается в рекорде дальности
    if (map->mapsTravelled > player->stats.max_maps_reached)
        player->stats.max_maps_reached = map->mapsTravelled;
    generateForest(map);

    if (map->grid == NULL) {
        printf("!Ошибка! Не удалось выделить память под карту.\n\n");
        freeMap(&map);
        return;
    }
    *mapPtr = map;

    // таймер первой карты: старт при входе в приключение
    time_t floor_start = time(NULL);

    //буфер последнего события (фаза Render выводит его под картой)
    char lastEvent[EVENT_MSG_LEN] = "Начало приключения";
    int itemsCollectedTotal = 0;

    printf("\n=== ВЫ В ЛЕСУ ===\n");
    printf("Легенда: . , = пусто, T = дерево, R = камень, + = аптечка,\n");
    printf("         M = монстр, # = стена, @ = ты, ^ = костёр (Q — домой), O = пещера\n\n");

    while (map->active) {
        //синхронизируем координаты игрока с картой
        player->x = map->heroX;
        player->y = map->heroY;

        //фаза Render очищаем экран и рисуем мир
        system("cls");
        printHUD(player, map, *day, *hour);
        printMap(map);
        printf("Последнее событие: %s\n", lastEvent);
        printf("\n");

        printf("[WASD] — ходить, [Q] — выйти домой (только у костра)\n> ");

        //фаза Input читаем команду
        int c = getchar();
        if (c == '\n') continue;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) continue;
        if (c >= 'A' && c <= 'Z') c = c + ('a' - 'A');

        int dx = 0, dy = 0;
        switch (c) {
        case 'w': dy = -1; break;
        case 's': dy = 1;  break;
        case 'a': dx = -1; break;
        case 'd': dx = 1;  break;
        case 'q':
            if (map->underHero == CHAR_CAMPFIRE) {
                logAdventureEnd(player->name, *day, map->mapsTravelled, player->gold,
                    player->monsters_defeated, itemsCollectedTotal);
                map->active = 0;
                printf("\nВы вернулись домой у костра! Пройдено карт: %d\n\n", map->mapsTravelled);
            }
            else {
                printf("Нельзя выйти отсюда! Найдите костёр (^).\n");
                snprintf(lastEvent, EVENT_MSG_LEN, "Выход только у костра");
            }
            break;
        default:
            printf("Неизвестная команда. Используйте WASD или Q.\n");
            break;
        }

        //фаза Update движение и взаимодействия
        if (dx != 0 || dy != 0) {
            int nx = map->heroX + dx;
            int ny = map->heroY + dy;
            int inside = (nx >= 0 && nx < map->width && ny >= 0 && ny < map->height);

            Entity* ent = inside ? findEntityAt(map->entities, map->entity_count, nx, ny) : NULL;

            if (ent != NULL) {
                if (ent->type == ENT_MONSTER) {
                    combatWithMonster(player, map, ent, names, lastEvent);
                }
                else if (ent->type == ENT_HEAL) {
                    // аптечка: лечимся и шагаем на её клетку
                    healFromEntity(player, ent, lastEvent);
                    // аптечка в накопительную статистику
                    player->stats.medkits_total++;
                    if (moveHero(map, dx, dy)) {
                        // это тоже был шаг
                        player->stats.steps_total++;
                        snprintf(lastEvent, EVENT_MSG_LEN, "Вы подобрали аптечку и сделали шаг.");
                    }
                }
                else {
                    // дерево/камень: добыча на месте, герой НЕ двигается 
                    if (mineEntity(player, ent, names, lastEvent)) {
                        itemsCollectedTotal++;
                        // ресурс в накопительную статистику
                        player->stats.resources_mined++;
                    }
                }
            }
            else {
                // пусто обычный шаг
                if (moveHero(map, dx, dy)) {
                    snprintf(lastEvent, EVENT_MSG_LEN, "Вы сделали шаг.");

                    // переход через вход в пещеру
                    if (map->underHero == CHAR_CAVE) {
                        if (!moveToNextMap(map, player, day, hour, &floor_start)) break;
                        snprintf(lastEvent, EVENT_MSG_LEN, "Переход на новую карту");
                    }
                    else {
                        player->stamina -= STEP_STAMINA_COST;
                        // шаг в накопительную статистику
                        player->stats.steps_total++;

                        if (player->active_relic.effect == RELIC_HEAL && player->hp < player->max_hp) {
                            player->hp += 1;
                        }
                    }
                }
                else {
                    snprintf(lastEvent, EVENT_MSG_LEN, "Туда не пройти");
                }
            }
        }

        // блуждающие монстры (только если поход ещё идёт)
        if (map->active) {
            moveMonsters(map, player, map->entities, map->entity_count, names, lastEvent);
        }

        // эвакуации срабатывают только если поход ещё активен,
        // чтобы не портить штатный выход по Q
        if (map->active && player->hp <= 0) {
            int lostGold = player->gold / 2;
            player->gold -= lostGold;

            printf("\nВаше здоровье упало до нуля! Спасательная служба эвакуировала героя.\n");
            printf("За услуги эвакуации удержана половина золота (-%d).\n", lostGold);
            snprintf(lastEvent, EVENT_MSG_LEN, "Эвакуация по смерти! -%d золота", lostGold);

            // запись в дневник
            writeEvacuationDiary(player->name, *day, map->mapsTravelled, lostGold,
                player->monsters_defeated, itemsCollectedTotal);

            //спасатели доставили домой, герой просыпается на следующее утро
            player->hp = player->max_hp;
            player->stamina = player->max_stamina;
            (*day)++;
            *hour = SLEEP_HOUR;

            map->active = 0; // останавливаем игру
        }
        else if (map->active && (player->stamina <= 0 || *hour == NIGHT_HOUR)) {
            int lostGold = player->gold / 2;
            player->gold -= lostGold;

            printf("\nВы падаете без сил! Спасательная служба доставила героя домой\n");
            printf("и забрала половину золота за услуги (-%d).\n", lostGold);
            snprintf(lastEvent, EVENT_MSG_LEN, "Экстренная эвакуация! -%d золота", lostGold);

            // записываем в дневник
            writeEvacuationDiary(player->name, *day, map->mapsTravelled, lostGold,
                player->monsters_defeated, itemsCollectedTotal);

            //спасатели доставили домой, герой просыпается на следующее утро
            player->hp = player->max_hp;
            player->stamina = player->max_stamina;
            (*day)++;
            *hour = SLEEP_HOUR;

            map->active = 0; // останавливаем игру
        }
    }

    //завершение
    freeMap(mapPtr);
}

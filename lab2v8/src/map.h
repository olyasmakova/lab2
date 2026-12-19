#ifndef MAP_H
#define MAP_H

#include <time.h>

#include "config.h"
#include "utils.h" 
#include "entity.h"

struct Player; // предварительное объявлениечтобы не было цикла включений

// перечисление типов карт
enum GameMode {
    MODE_FOREST = 1,
    MODE_CAVE = 2
};

struct Map {
    char** grid;        // двумерный динамический массив карты
    int width;
    int height;
    int heroX;          // где стоит герой
    int heroY;
    char underHero;     // что было под героем
    int mapsTravelled;  // сколько карт пройдено
    int active;         // 1 = идёт приключение
    enum GameMode mode; // лес или пещера
    Entity* entities;   // массив сущностей карты
    int entity_count;   // их количество
};

struct Map* createMapObject(void);
void freeMap(struct Map** map);
void generateForest(struct Map* map);
void generateCave(struct Map* map);
int moveToNextMap(struct Map* map, struct Player* player, int* day, int* hour, time_t* map_start);
int moveHero(struct Map* map, int dx, int dy);
void printMap(const struct Map* map);
void printHUD(const struct Player* player, const struct Map* map, int day, int hour);
void startAdventure(struct Map** mapPtr, struct Player* player, int* day, int* hour,
    const char names[][MAX_NAME_LEN]);

#endif 
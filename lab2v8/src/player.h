#ifndef PLAYER_H
#define PLAYER_H

#include "config.h"
#include "utils.h" 

typedef enum {
    RELIC_NONE = 0,
    RELIC_GREED,      // удваивает золото за пройденную карту
    RELIC_QUICK,      // переход на карту стоит 1 стамину вместо 5
    RELIC_HEAL        // восстанавливает 1 хп за шаг
} RelicEffect;

typedef struct {
    RelicEffect effect;
    const char* name;
} Relic;

struct Player {
    char name[MAX_FARMER_NAME];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x, y;  // текущие координаты на карте приключения
    int inventory[MAX_ITEMS];
    Relic active_relic;  // слот под экипированную реликвию
    int attack;              // базовая сила удара/добычи
    int defense;             // защита
    int resources_gathered;  // ресурсов добыто за вылазку
    int monsters_defeated;   // монстров побеждено за вылазку
};

struct Player* createPlayer(void);
void deletePlayer(struct Player** player);
void showPlayerCard(const struct Player* player, int day, int hour, const char names[][MAX_NAME_LEN]);

void printInventory(const int inventory[], const char names[][MAX_NAME_LEN]);
void putItem(int inventory[], const char names[][MAX_NAME_LEN]);
void dropItem(int inventory[], const char names[][MAX_NAME_LEN]);
void quickAccess(int inventory[], const char names[][MAX_NAME_LEN]);
void searchItemByName(const int inventory[], const char names[][MAX_NAME_LEN]);
Relic generateRandomRelic(void);
int playerExists(const struct Player* player);
void ensurePlayer(struct Player** player);
void showTimeMenu(struct Player* player, int* day, int* hour);

#endif 
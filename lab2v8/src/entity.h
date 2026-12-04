#ifndef ENTITY_H
#define ENTITY_H

#include "config.h"

struct Map;
struct Player;  //предварительное объявление, entity работает с игроком через указатель

//перечисление типов объектов мира
typedef enum {
    ENT_TREE,     // 'T' рубим и падает дерево
    ENT_ROCK,     // 'R' ломаем и падает камень
    ENT_HEAL,     // '+' подбираем, лечит
    ENT_MONSTER   // 'M' дерёмся
} EntityType;

//сущность это объект на карте с состоянием
typedef struct {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int is_alive;
} Entity;

Entity* generateEntities(const struct Map* map, int* count);

//освобождение памяти массива сущностей с отладочным выводом
void freeEntities(Entity** entities);

//поиск сущности по координатам (нуль если на клетке никого)
Entity* findEntityAt(Entity* entities, int count, int x, int y);

//помечает сущность уничтоженной (is_alive = 0)
void removeEntity(Entity* ent);

//добыча ресурса 
//герой стоит на месте, тратит 2 стамины, уменьшает прочность
int mineEntity(struct Player* player, Entity* ent,
    const char names[][MAX_NAME_LEN], char* lastEvent);

//сбор аптечки
//лечение и выносливость не выше максимума
void healFromEntity(struct Player* player, Entity* ent, char* lastEvent);

void moveMonsters(struct Map* map, struct Player* player,
    Entity* entities, int count,
    const char names[][MAX_NAME_LEN], char* lastEvent);

void combatWithMonster(struct Player* player, struct Map* map,
    Entity* monster, const char names[][MAX_NAME_LEN], char* lastEvent);

#endif

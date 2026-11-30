#ifndef ENTITY_H
#define ENTITY_H

#include <stdlib.h>
#include <time.h>

//перечисление типов объектов мира
typedef enum {
    ENT_TREE,     // 'T' — рубим и падает дерево
    ENT_ROCK,     // 'R' — ломаем и падает камень
    ENT_HEAL,     // '+' — подбираем, лечит
    ENT_MONSTER   // 'M' — дерёмся
} EntityType;

//сущность это объект на карте с состоянием
typedef struct {
    EntityType type;      // тип объекта
    char symbol;          // 'T', 'R', '+', 'M' символ для отрисовки
    int x, y;             // координаты на карте
    int hp, max_hp;       // прочность ресурса или здоровье зверя
    int attack;           // урон (0 для мирных ресурсов)
    int defense;          // защита монстра (у ресурсов 0)
    int drop_item_id;     // ID предмета из items.txt, который упадёт в рюкзак
    int is_alive;         // 1 объект на карте, 0 уничтожен/собран
} Entity;

//генерация массива сущностей для новой карты
Entity* generateEntities(int width, int height, int level_depth, int* count);

//освобождение памяти массива сущностей с отладочным выводом
void freeEntities(Entity** entities);

//поиск сущности по координатам (нул если на клетке никого)
Entity* findEntityAt(Entity* entities, int count, int x, int y);

//помечает сущность уничтоженной (is_alive = 0)
void removeEntity(Entity* ent);

#endif

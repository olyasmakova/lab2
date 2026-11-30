#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "config.h"

//генерация массива сущностей для новой карты
Entity* generateEntities(int width, int height, int mapsTravelled, int* count) {
    int totalCells = width * height;
    *count = (totalCells * ENTITY_DENSITY_PERCENT) / 100;
    if (*count == 0) *count = 1;   // хотя бы одна сущность на карте

    Entity* entities = (Entity*)malloc(*count * sizeof(Entity));
    if (entities == NULL) {
        printf("!Ошибка! Не хватило памяти под сущности.\n");
        *count = 0;
        return NULL;
    }

    //рост статов
    //базовое * (1 + коэффициент * карты)
    double growth = 1.0 + (GROWTH_COEFFICIENT * mapsTravelled) / 10.0;

    for (int i = 0; i < *count; i++) {
        Entity* e = &entities[i];

        //случайный тип:
        //5% монстр, 10% аптечка, 45% дерево, 40% камень
        int roll = rand() % 100;
        if (roll < 5) {
            e->type = ENT_MONSTER;
            e->symbol = 'M';
            e->hp = (int)(MONSTER_BASE_HP * growth);
            e->attack = (int)(MONSTER_BASE_ATTACK * growth);
            e->defense = (int)(MONSTER_BASE_DEFENSE * growth);
            e->drop_item_id = 0;   // награда и трофей обрабатываются отдельно
        }
        else if (roll < 15) {
            e->type = ENT_HEAL;
            e->symbol = '+';
            e->hp = 1;
            e->attack = 0;
            e->defense = 0;
            e->drop_item_id = 0;
        }
        else if (roll < 60) {
            e->type = ENT_TREE;
            e->symbol = 'T';
            e->hp = (int)(TREE_MAX_HP * growth);
            e->attack = 0;
            e->defense = 0;
            e->drop_item_id = TREE_DROP_ID;
        }
        else {
            e->type = ENT_ROCK;
            e->symbol = 'R';
            e->hp = (int)(ROCK_MAX_HP * growth);
            e->attack = 0;
            e->defense = 0;
            e->drop_item_id = ROCK_DROP_ID;
        }

        e->max_hp = e->hp;
        e->is_alive = 1;
        e->x = rand() % width;
        e->y = rand() % height;
    }

    return entities;
}

//освобождение массива сущностей с отладочным выводом
void freeEntities(Entity** entities) {
    if (*entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)*entities);
        free(*entities);
        *entities = NULL;
    }
}

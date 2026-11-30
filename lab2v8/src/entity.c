#include <stdio.h>
#include "entity.h"

//пометить сущность уничтоженной
void removeEntity(Entity* ent) {
    if (ent != NULL) {
        ent->is_alive = 0;
    }
}

//поиск живой сущности по координатам
Entity* findEntityAt(Entity* entities, int count, int x, int y) {
    if (entities == NULL) return NULL;
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}
#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "config.h"
#include "player.h"
#include <string.h>  
#include "map.h"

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

//поиск живой сущности по координатам (NULL если клетка пуста)
Entity* findEntityAt(Entity* entities, int count, int x, int y) {
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y)
            return &entities[i];
    }
    return NULL;
}

//помечает сущность уничтоженной
void removeEntity(Entity* ent) {
    if (ent != NULL) {
        ent->is_alive = 0;
        ent->x = -1;
        ent->y = -1;
    }
}

//добавить предмет в первый свободный слот рюкзака
static void addItemToInventory(struct Player* player, int itemId,
    const char names[][MAX_NAME_LEN], char* lastEvent) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (player->inventory[i] == 0) {
            player->inventory[i] = itemId;
            player->resources_gathered++;
            printf("Вы разрубили объект и получили: %s!\n", names[itemId]);
            snprintf(lastEvent, EVENT_MSG_LEN, "Получен предмет: %s", names[itemId]);
            return;
        }
    }
    //свободных слотов нет — ресурс пропадает зря (так в ТЗ)
    printf("Рюкзак полон! Ресурс пропал.\n");
    snprintf(lastEvent, EVENT_MSG_LEN, "Рюкзак полон! Ресурс пропал зря");
}

//добыча ресурса: герой стоит на месте, тратит 2 стамины
int mineEntity(struct Player* player, Entity* ent,
    const char names[][MAX_NAME_LEN], char* lastEvent) {
    if (player->stamina < ACTION_STAMINA_COST) {
        printf("Слишком мало выносливости для добычи!\n");
        snprintf(lastEvent, EVENT_MSG_LEN, "Не хватило выносливости на добычу");
        return 0;
    }
    player->stamina -= ACTION_STAMINA_COST;

    ent->hp -= player->attack;
    if (ent->hp <= 0) {
        addItemToInventory(player, ent->drop_item_id, names, lastEvent);
        removeEntity(ent);
        return 1;
    }
    else {
        printf("Удар! Прочность объекта: %d/%d\n", ent->hp, ent->max_hp);
        snprintf(lastEvent, EVENT_MSG_LEN, "Удар по объекту, прочность %d/%d",
            ent->hp, ent->max_hp);
        return 0;
    }
}

//сбор аптечки: лечение не выше максимума
void healFromEntity(struct Player* player, Entity* ent, char* lastEvent) {
    int oldHp = player->hp;
    int oldStam = player->stamina;

    player->hp += HEAL_HP_AMOUNT;
    if (player->hp > player->max_hp) player->hp = player->max_hp;

    player->stamina += HEAL_STAMINA_AMOUNT;
    if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;

    removeEntity(ent);
    printf("Аптечка! Здоровье и выносливость восстановлены.\n");
    snprintf(lastEvent, EVENT_MSG_LEN, "Собрана аптечка: +HP и +выносливость");
}

void combatWithMonster(struct Player* player, struct Map* map, Entity* monster,
    const char names[][MAX_NAME_LEN], char* lastEvent) {
    printf("\n!!! НАЧАЛСЯ БОЙ С МОНСТРОМ !!!\n");

    while (player->hp > 0 && monster->hp > 0) {
        // Ход игрока
        monster->hp -= player->attack;
        if (monster->hp <= 0) {
            monster->hp = 0;
            break;
        }

        // Ход монстра
        player->hp -= monster->attack;
        if (player->hp <= 0) {
            player->hp = 0;
            break;
        }
    }

    if (player->hp <= 0) {
        snprintf(lastEvent, EVENT_MSG_LEN, "Вы погибли в бою с монстром");
        printf("Вы погибли! Монстр оказался сильнее.\n");
    }
    else {
        int currentLevel = map->mapsTravelled;  

        double rewardMultiplier = 1.0 + (MONSTER_REWARD_GROWTH * (currentLevel - 1));
        int reward = (int)(MONSTER_REWARD * rewardMultiplier);

        player->gold += reward;
        player->monsters_defeated++;

        if (rand() % 100 < 30) {
            int trophyId = MONSTER_TROPHY_ID;
            addItemToInventory(player, trophyId, names, lastEvent);
        }

        removeEntity(monster);

        snprintf(lastEvent, EVENT_MSG_LEN,
            "Победа! Убито монстров: %d, награда: %d золота",
            player->monsters_defeated, reward);
        printf("Победа! Вы убили монстра и получили %d золота.\n", reward);
    }
}

#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "config.h"
#include "player.h"
#include "map.h"

//генерация массива сущностей для новой карты
Entity* generateEntities(const struct Map* map, int* count) {
    int totalCells = map->width * map->height;
    *count = (totalCells * ENTITY_DENSITY_PERCENT) / 100;
    if (*count == 0) *count = 1;   // хотя бы одна сущность на карте

    Entity* entities = (Entity*)malloc(*count * sizeof(Entity));
    if (entities == NULL) {
        printf("!Ошибка! Не хватило памяти под сущности.\n");
        *count = 0;
        return NULL;
    }

    //рост статов
    double growth = 1.0 + GROWTH_COEFFICIENT * (map->mapsTravelled - 1);

    for (int i = 0; i < *count; i++) {
        Entity* e = &entities[i];

        //случайный тип (шкала PERCENT_MAX):
        //MONSTER_SPAWN_PERCENT монстры, дальше аптечки,
        //дальше деревья, камни это остаток шкалы
        int roll = rand() % PERCENT_MAX;
        if (roll < MONSTER_SPAWN_PERCENT) {
            e->type = ENT_MONSTER;
            e->symbol = 'M';
            e->hp = (int)(MONSTER_BASE_HP * growth);
            e->attack = (int)(MONSTER_BASE_ATTACK * growth);
            e->defense = (int)(MONSTER_BASE_DEFENSE * growth);
            e->drop_item_id = 0;   // награда и трофей обрабатываются отдельно
        }
        else if (roll < MONSTER_SPAWN_PERCENT + HEAL_SPAWN_PERCENT) {
            e->type = ENT_HEAL;
            e->symbol = '+';
            e->hp = 1;
            e->attack = 0;
            e->defense = 0;
            e->drop_item_id = 0;
        }
        else if (roll < TREE_SPAWN_PERCENT) {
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

        //ищем свободную клетку
        // не стена, не пещера, не костёр, не герой,
        //и нет другой уже размещённой сущности
        char cell;
        do {
            e->x = rand() % map->width;
            e->y = rand() % map->height;
            cell = map->grid[e->y][e->x];
        } while (cell == CHAR_WALL || cell == CHAR_CAVE || cell == CHAR_CAMPFIRE ||
            cell == CHAR_HERO ||
            findEntityAt(entities, i, e->x, e->y) != NULL);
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
        //урон обеих сторон считаем ДО нанесения 
        int playerDamage = player->attack - (monster->defense / 2);
        if (playerDamage < 1) playerDamage = 1;

        int monsterDamage = monster->attack - (player->defense / 2);
        if (monsterDamage < 1) monsterDamage = 1;

        //обмен ударами 
        //смертельно раненый монстр успевает ответить
        monster->hp -= playerDamage;
        if (monster->hp < 0) monster->hp = 0;

        player->hp -= monsterDamage;
        if (player->hp < 0) player->hp = 0;

        // рекорды урона в накопительную статистику
        if (playerDamage > player->stats.max_damage_dealt)
            player->stats.max_damage_dealt = playerDamage;
        if (monsterDamage > player->stats.max_damage_taken)
            player->stats.max_damage_taken = monsterDamage;

        printf("Раунд: ты бьёшь на %d (HP монстра: %d) | монстр бьёт на %d (твоё HP: %d)\n",
            playerDamage, monster->hp, monsterDamage, player->hp);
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
        // побеждённый монстр в накопительную статистику
        player->stats.monsters_defeated++;

        if (rand() % PERCENT_MAX < MONSTER_TROPHY_CHANCE) {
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

// проверяет можно ли монстру встать на (x, y)
static int canMoveTo(struct Map* map, int x, int y) {
    if (x < 0 || x >= map->width || y < 0 || y >= map->height)
        return 0;

    char cell = map->grid[y][x];
    return (cell == CHAR_EMPTY || cell == CHAR_HERO);
}

void moveMonsters(struct Map* map, struct Player* player,
    Entity* entities, int count,
    const char names[][MAX_NAME_LEN], char* lastEvent) {

    //вверх, вниз, влево, вправо
    int dx[4] = { 0, 0, -1, 1 };
    int dy[4] = { -1, 1, 0, 0 };

    for (int i = 0; i < count; i++) {
        Entity* ent = &entities[i];

        if (ent->type != ENT_MONSTER || ent->hp <= 0 || !ent->is_alive)
            continue;

        //хищник: с шансом MONSTER_CHASE_CHANCE идёт в сторону героя, иначе бродит
        int dir;
        if (rand() % PERCENT_MAX < MONSTER_CHASE_CHANCE) {
            //выбираем ось, по которой герой дальше
            if (abs(map->heroX - ent->x) >= abs(map->heroY - ent->y)) {
                dir = (map->heroX > ent->x) ? 3 : 2;   // вправо или влево
            }
            else {
                dir = (map->heroY > ent->y) ? 1 : 0;   // вниз или вверх
            }
        }
        else {
            dir = rand() % 4;
        }
        int nx = ent->x + dx[dir];
        int ny = ent->y + dy[dir];

        //клетка пуста И на ней нет другой сущности (не слипаемся)
        if (!canMoveTo(map, nx, ny) ||
            findEntityAt(entities, count, nx, ny) != NULL)
            continue;

        ent->x = nx;
        ent->y = ny;

        //столкновение с героем 
        // координаты из карты
        if (nx == map->heroX && ny == map->heroY) {
            snprintf(lastEvent, EVENT_MSG_LEN, "Монстр подкрался и напал первым!");

            int damage = ent->attack - (player->defense / 2);
            if (damage < 1) damage = 1;
            player->hp -= damage;
            printf("\n!!! МОНСТР НАПАЛ ПЕРВЫМ! Вы получили %d урона.\n", damage);

            // удар от засады тоже попадает в рекорд полученного урона
            if (damage > player->stats.max_damage_taken)
                player->stats.max_damage_taken = damage;

            //герой отвечает той же боёвкой, что и при своей атаке
            if (player->hp > 0) {
                combatWithMonster(player, map, ent, names, lastEvent);
            }
        }

        if (player->hp <= 0) break;
    }
}
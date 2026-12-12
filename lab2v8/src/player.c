#define _CRT_SECURE_NO_WARNINGS
#include "player.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// [1] создание персонажа память под структуру выделяется динамически
struct Player* createPlayer(void) {
    struct Player* p = (struct Player*)malloc(sizeof(struct Player));
    if (p == NULL) return NULL;

    char buf[MAX_FARMER_NAME];
    printf("Введите имя вашего фермера: ");
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    }
    if (strlen(buf) == 0) strcpy(buf, "Фермер");

    strncpy(p->name, buf, MAX_FARMER_NAME - 1);
    p->name[MAX_FARMER_NAME - 1] = '\0';

    p->max_hp = START_MAX_HP;
    p->hp = p->max_hp;
    p->max_stamina = START_MAX_STAMINA;
    p->stamina = p->max_stamina;
    p->gold = 0;
    p->x = 0;
    p->y = 0;
    p->attack = PLAYER_BASE_ATTACK;
    p->defense = PLAYER_BASE_DEFENSE;
    p->resources_gathered = 0;
    p->monsters_defeated = 0;
    p->stats.steps_total = 0;
    p->stats.resources_mined = 0;
    p->stats.medkits_total = 0;
    p->stats.monsters_defeated = 0;
    p->stats.max_floor_reached = 0;
    p->stats.max_damage_dealt = 0;
    p->stats.max_damage_taken = 0;
    p->stats.best_floor_time = -1.0;
    p->stats.total_play_time = 0.0;

    // стартовая реликвия, у героя пока ничего не надето
    p->active_relic.effect = RELIC_NONE;
    p->active_relic.name = NULL;

    // стартовый инвентарь
    static const int start_inventory[MAX_ITEMS] = { 1, 0, 2, 3, 0, 4, 5, 0, 1, 2 };
    for (int i = 0; i < MAX_ITEMS; i++) {
        p->inventory[i] = start_inventory[i];
    }

    return p;
}

// удаление персонажа с сообщением
void deletePlayer(struct Player** player) {
    if (*player == NULL) return;
    printMemoryFree(*player);
    free(*player);
    *player = NULL;
}

// [2] карточка персонажа
void showPlayerCard(const struct Player* player, int day, int hour, const char names[][MAX_NAME_LEN]) {
    printf("\n--- КАРТОЧКА ПЕРСОНАЖА ---\n");
    printf("Имя: %s\n", player->name);
    printf("Здоровье: %d/%d\n", player->hp, player->max_hp);
    printf("Выносливость: %d/%d\n", player->stamina, player->max_stamina);
    printf("Золото: %d\n", player->gold);
    if (player->active_relic.effect == RELIC_NONE)
        printf("Реликвия: нет\n");
    else
        printf("Реликвия: %s\n", player->active_relic.name);

    printf("Сейчас день %d, время: %02d:00\n", day, hour);
    printInventory(player->inventory, names);
}

void printInventory(const int inventory[], const char names[][MAX_NAME_LEN]) {
    printf("\n--- ИНВЕНТАРЬ ФЕРМЕРА ---\n");
    for (int i = 0; i < MAX_ITEMS; i++) {
        int id = inventory[i];

        // защита от выхода за границы имён
        if (id < 0 || id >= MAX_ITEMS) {
            printf("Слот %d: [НЕИЗВЕСТНЫЙ ПРЕДМЕТ (ID %d)]\n", i, id);
            continue;
        }

        const char* name = names[id];
        //если имя не загрузилось
        if (name == NULL || *name == '\0') {
            name = "[Имя не загружено]";
        }

        if (id == 0) {
            printf("Слот %d: [%s]\n", i, name);
        }
        else {
            printf("Слот %d: [%s] (ID: %d)\n", i, name, id);
        }
    }
    printf("--------------------------\n\n");
}

// П4: положить предмет в слот
void putItem(int inventory[], const char names[][MAX_NAME_LEN]) {
    int slot_index, item_id;

    printf("В какой слот (0-%d) положить предмет? ", MAX_ITEMS - 1);
    if (scanf("%d", &slot_index) != 1) {
        clearInputBuffer();
        printf("Ошибка: введите корректный номер слота.\n\n");
        return;
    }
    if (slot_index < 0 || slot_index >= MAX_ITEMS) {
        printf("Ошибка: номер слота должен быть от 0 до %d.\n\n", MAX_ITEMS - 1);
        return;
    }

    printf("Какой ID предмета положить? ");
    if (scanf("%d", &item_id) != 1) {
        clearInputBuffer();
        printf("Ошибка: ID должен быть числом.\n\n");
        return;
    }
    if (item_id <= 0 || item_id >= MAX_ITEMS) {
        printf("Ошибка: ID должен быть от 1 до %d.\n\n", MAX_ITEMS - 1);
        return;
    }

    inventory[slot_index] = item_id;
    printf("Предмет '%s' (ID: %d) положен в слот %d.\n\n", names[item_id], item_id, slot_index);
}

// П5: выбросить предмет из слота
void dropItem(int inventory[], const char names[][MAX_NAME_LEN]) {
    int slot_index;

    printf("Из какого слота (0-%d) выбросить предмет? ", MAX_ITEMS - 1);
    if (scanf("%d", &slot_index) != 1) {
        clearInputBuffer();
        printf("Ошибка: введите корректный номер слота.\n\n");
        return;
    }
    if (slot_index < 0 || slot_index >= MAX_ITEMS) {
        printf("Ошибка: номер слота должен быть от 0 до %d.\n\n", MAX_ITEMS - 1);
        return;
    }

    if (inventory[slot_index] == 0) {
        printf("В этом слоте и так пусто.\n\n");
    }
    else {
        const char* itemName = names[inventory[slot_index]];
        inventory[slot_index] = 0;
        printf("Предмет '%s' из слота %d выброшен.\n\n", itemName, slot_index);
    }
}

// В8: быстрый доступ — переместить предмет в слот 0
void quickAccess(int inventory[], const char names[][MAX_NAME_LEN]) {
    int target_id;

    printf("Введите ID предмета для быстрого доступа: ");
    if (scanf("%d", &target_id) != 1) {
        clearInputBuffer();
        printf("Ошибка: ID должен быть числом.\n\n");
        return;
    }
    if (target_id <= 0 || target_id >= MAX_ITEMS) {
        printf("Ошибка: ID должен быть от 1 до %d.\n\n", MAX_ITEMS - 1);
        return;
    }

    int found_index = -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (inventory[i] == target_id) {
            found_index = i;
            break;
        }
    }

    if (found_index == -1) {
        printf("Предмет '%s' не найден в инвентаре.\n\n", names[target_id]);
    }
    else {
        const char* itemName = names[inventory[found_index]];

        int temp = inventory[0];
        inventory[0] = inventory[found_index];
        inventory[found_index] = temp;

        printf("Предмет «%s» перемещён в слот 0.\n", itemName);
        printInventory(inventory, names);
    }
}

// поиск предмета по названию
void searchItemByName(const int inventory[], const char names[][MAX_NAME_LEN]) {
    char searchName[MAX_NAME_LEN];

    printf("Введите название предмета для поиска (например Мотыга): ");

    if (fgets(searchName, sizeof(searchName), stdin) == NULL) {
        printf("Ошибка ввода.\n\n");
        return;
    }

    size_t len = strlen(searchName);
    if (len > 0 && searchName[len - 1] == '\n') {
        searchName[len - 1] = '\0';
    }

    int found = 0;

    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(names[inventory[i]], searchName) == 0) {
            printf("Найден! слот %d — '%s' (ID: %d)\n", i, names[inventory[i]], inventory[i]);
            found = 1;
        }
    }

    if (!found) {
        printf("Предмет с названием '%s' не найден в инвентаре.\n", searchName);
    }
    printf("\n");
}

static const Relic RELIC_TABLE[RELIC_TYPES_COUNT] = {
    { RELIC_GREED, "Кольцо жадности" },
    { RELIC_QUICK, "Сапоги-скороходы" },
    { RELIC_HEAL,  "Камень тролля" }
};

Relic generateRandomRelic(void) {
    return RELIC_TABLE[rand() % RELIC_TYPES_COUNT];
}

Relic relicByEffect(int effect) {
    Relic none;
    none.effect = RELIC_NONE;
    none.name = NULL;
    for (int i = 0; i < RELIC_TYPES_COUNT; i++) {
        if (RELIC_TABLE[i].effect == effect) return RELIC_TABLE[i];
    }
    return none;
}

// персонаж существует? если нет предупреждение и 0
int playerExists(const struct Player* player) {
    if (player == NULL) {
        printf("Персонаж ещё не создан. Сначала выберите пункт [1].\n\n");
        return 0;
    }
    return 1;
}

// [1] создание,пересоздание персонажа с подтверждением
void ensurePlayer(struct Player** player) {
    if (*player != NULL) {
        printf("Персонаж '%s' уже существует. Точно удалить и создать нового? (1 = да, 0 = нет)\n", (*player)->name);
        int confirm = getIntSafe("");
        if (confirm != 1) {
            printf("Ок, оставляем старого.\n\n");
            return;
        }
        printStats(*player);   
        deletePlayer(player);
    }

    *player = createPlayer();
    if (*player == NULL) {
        printf("!Ошибка! Не удалось выделить память под персонажа.\n\n");
    }
    else {
        printf("Персонаж '%s' создан!\n\n", (*player)->name);
    }
}

// [3] подменю времени и режима дня
void showTimeMenu(struct Player* player, int* day, int* hour) {
    int sub;
    do {
        printf("\n=== ВРЕМЯ И РЕЖИМ ДНЯ ===\n");
        printf("[1] Посмотреть на часы\n");
        printf("[2] Пропустить время (Ждать)\n");
        printf("[3] Отдых (Лечь спать)\n");
        printf("[0] Назад\n");
        sub = getIntSafe("Выберите действие: ");

        switch (sub) {
        case 1:
            printf("Сейчас день %d, время: %02d:00\n\n", *day, *hour);
            break;
        case 2:
            workTime(day, hour);
            break;
        case 3:
            *day = *day + 1;
            *hour = SLEEP_HOUR;
            if (player != NULL) {
                player->hp = player->max_hp;
                player->stamina = player->max_stamina;
            }
            printf("Вы выспались. Наступило утро: день %d, %02d:00\n\n", *day, *hour);
            break;
        case 0:
            break;
        default:
            printf("Неверный выбор.\n\n");
            break;
        }
    } while (sub != 0);
}

void printStats(const struct Player* player) {
    const struct Stats* s = &player->stats;
    printf("\n========== ЛИЧНОЕ ДЕЛО ГЕРОЯ ==========\n");
    printf("Имя:                   %s\n", player->name);
    printf("Шагов пройдено:        %ld\n", s->steps_total);
    printf("Добыто ресурсов:       %d\n", s->resources_mined);
    printf("Собрано аптечек:       %d\n", s->medkits_total);
    printf("Побеждено монстров:    %d\n", s->monsters_defeated);
    printf("Рекорд дальности:      %d карт(ы)\n", s->max_floor_reached);
    printf("Макс. урон нанесён:    %d\n", s->max_damage_dealt);
    printf("Макс. урон получен:    %d\n", s->max_damage_taken);
    if (s->best_floor_time < 0)
        printf("Рекорд карт:          ещё не установлен\n");
    else
        printf("Рекорд карты:          %.0f сек\n", s->best_floor_time);
    printf("Всего в игре:          %d мин %d сек\n",
        (int)(s->total_play_time) / 60, (int)(s->total_play_time) % 60);
    printf("=======================================\n\n");
} 
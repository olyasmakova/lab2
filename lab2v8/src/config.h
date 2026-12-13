#ifndef CONFIG_H
#define CONFIG_H

#define DAY_HOURS 24
#define MAX_ITEMS 13
#define MAX_NAME_LEN 64
#define MAX_FARMER_NAME 32

// константы приключения
#define MAP_MIN_SIZE    5
#define MAP_MAX_SIZE    30
#define OBSTACLE_CHANCE 20

#define CAVE_MIN_SIZE  5
#define CAVE_MAX_SIZE  8
#define CAVE_WALL_CHANCE 25

// символы на карте
#define CHAR_WALL   '#'
#define CHAR_EMPTY  '.'
#define CHAR_GRASS  ','
#define CHAR_TREE   'T'
#define CHAR_ROCK   'R'
#define CHAR_HERO   '@'
#define CHAR_CAVE   'O'
#define CHAR_CAMPFIRE '^'

// константы нового задания
#define START_DAY          1
#define START_HOUR         8
#define SLEEP_HOUR         8      // во сколько просыпаемся после сна
#define NIGHT_HOUR         2      // 02:00 граница ночи
#define START_MAX_HP       100
#define START_MAX_STAMINA  50
#define BASE_REWARD        10     // базовый множитель награды за пройденную карту
#define FLOOR_STAMINA_COST 5      // стамина за переход на новуюкарту
#define STEP_STAMINA_COST  1      // стамина за шаг

#define RELIC_DROP_CHANCE  20  // шанс 20% найти реликвию при переходе
#define RELIC_SELL_PRICE   25  // цена продажи реликвии на месте
#define RELIC_QUICK_COST   1   // стоимость перехода с сапогами скороходами

#define RELIC_TYPES_COUNT  3   // количество видов реликвий
#define PERCENT_MAX        100 // шкала для расчёта процентов (шансы)

#define INPUT_LOG_FILE  "input.txt"   // файл для анализатора логов
#define OUTPUT_LOG_FILE "output.txt"

// СУЩНОСТИ (лабораторная 6)
#define ENTITY_DENSITY_PERCENT  10   // % площади карты, занятой сущностями
#define ACTION_STAMINA_COST     2    // стамина за активное действие (рубка/добыча)

#define TREE_MAX_HP             10   // прочность дерева
#define ROCK_MAX_HP             15   // прочность камня
#define MONSTER_BASE_HP         15   // базовое здоровье монстра
#define MONSTER_BASE_ATTACK     10   // базовая атака монстра
#define MONSTER_BASE_DEFENSE    2    // базовая защита монстра

#define HEAL_HP_AMOUNT          10   // лечение от аптечки/куста
#define HEAL_STAMINA_AMOUNT     10   // восстановление выносливости

#define TREE_DROP_ID            10   // ID "Дерево" в items.txt
#define ROCK_DROP_ID            11  // ID "Камень" в items.txt
#define MONSTER_TROPHY_CHANCE   30  // % шанс трофея за победу

#define EVENT_MSG_LEN           128  // длина строки последнего события
#define PLAYER_BASE_ATTACK      5    // базовая сила удара/добычи героя
#define PLAYER_BASE_DEFENSE     2    // базовая защита героя

#define MONSTER_REWARD 20
#define MONSTER_REWARD_GROWTH 0.5     
#define MONSTER_TROPHY_ID 12   // ID предмета-трофея 

#define MONSTER_SPAWN_PERCENT  5   // шанс монстра при генерации
#define HEAL_SPAWN_PERCENT     15  // шанс аптечки при генерации
#define TREE_SPAWN_PERCENT     60  // шанс дерева (камень остаток)

#define GROWTH_COEFFICIENT 0.5   // прирост статов за каждую карту +50%

#define MONSTER_CHASE_CHANCE  50   // процент ходов, когда монстр охотится на героя

#define SAVE_FILE_NAME "save.txt"
#define SAVE_BIN_FILE_NAME "save.bin"

#endif
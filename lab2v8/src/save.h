#ifndef SAVE_H
#define SAVE_H

#include "player.h"

// сохранить персонажа в текстовый файл SAVE_FILE_NAME
void savePlayerText(const struct Player* player, int day, int hour);

// загрузить персонажа из файла. Возвращает 1 при успехе, 0 при ошибке
// (файла нет / повреждён сообщение и возврат в меню)
int loadPlayerText(struct Player** player, int* day, int* hour);

//для argc / argv
int loadPlayerFromFile(struct Player** player, int* day, int* hour, const char* filename);

void savePlayerBinary(const struct Player* player, int day, int hour);

int loadPlayerBinary(struct Player** player, int* day, int* hour);

#endif

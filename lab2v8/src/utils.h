#ifndef UTILS_H
#define UTILS_H

#include "config.h"

void clearInputBuffer(void);
int getIntSafe(const char* prompt);
void workTime(int* day, int* hour);
void loadItemNames(char names[][MAX_NAME_LEN]);
void writeDiary(const char* farmerName, int day, int hour, const int inventory[], const char names[][MAX_NAME_LEN]);
void analyzeLogs(const char* inputFile, const char* outputFile);
void printMemoryFree(void* ptr);
void writeEvacuationDiary(const char* farmerName, int day, int level,
    int lostGold, int monstersKilled, int itemsCollected);
void logAdventureEnd(const char* heroName, int day, int floor, int gold, int monstersKilled, int itemsCollected);
int fileSize(const char* filename);

#endif // UTILS_H
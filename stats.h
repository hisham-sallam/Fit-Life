#ifndef STATS_H
#define STATS_H

#include <stddef.h>

typedef enum BMI{
    UNDERWEIGHT = 0,
    NORMAL = 1,
    RISK_OF_OBESITY = 2,
    OBESE = 3
} BMI;

typedef struct Stats {
    float current_weight;
    float current_height;
    int amount_of_days;
    char *old_data;
} Stats;

float getWeight(const char *data, int day_index);
float getHeight(const char *data, int day_index);
int getTime(const char *data, int day_index, char *date, size_t date_size);
Stats loadStats(void);
void addNewDay(Stats *stats, float weight_input, float height_input);
void editCurrentDay(Stats* stats, float weight_input, float height_input);

#endif // STATS_H
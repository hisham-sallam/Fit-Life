#ifndef MEALS_H
#define MEALS_H

#include <stdbool.h>

typedef struct Meal {
    char *name;
    char *data;
    float calories;
    float protein;
    float carbs;
    float fats;
    float percentage;
    bool is_in_daily_list;
} Meal;

typedef struct Macronutrient {
    float current_amount;
    float daily_max;
} Macronutrient;

typedef struct DailyCals {
    char *food_eaten;
    int amount_of_meals;
    float current_calories;
    float max_calories;
    Macronutrient protein;
    Macronutrient carbs;
    Macronutrient fats;
} DailyCals;

DailyCals loadDailyCals(Meal **meals, int *amount_of_meals);
Meal loadMeal(const char* name);
char *concatAllMeals(Meal **meals,int amount_of_meals, bool is_daily_list);
void createMeal(const char *name, float calories, float carbs, float protein, float fats);
void deleteMeal(Meal **meals,int* amount_of_meals, int selected_index);
void removeMeal(Meal **meals, int *amount_of_meals, int selected_index);

#endif // MEALS_H
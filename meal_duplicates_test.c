#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "meals.h"
#include "file_accessing.h"

int main(void) {
    Meal meals[] = {
        {.name = "tomato", .calories = 100.0f, .protein = 10.0f, .carbs = 20.0f, .fats = 5.0f},
        {.name = "apple", .calories = 200.0f, .protein = 2.0f, .carbs = 30.0f, .fats = 1.0f}
    };
    Meal *meal_list = meals;
    int meal_count = 2;
    DailyCals daily = loadDailyCals(&meal_list, &meal_count);

    if (daily.amount_of_meals != 2 || !meals[0].is_in_daily_list
            || fabsf(meals[0].percentage - 0.03f) > 0.00001f
            || fabsf(daily.current_calories - 11.0f) > 0.00001f
            || fabsf(daily.protein.current_amount - 0.38f) > 0.00001f
            || fabsf(daily.carbs.current_amount - 1.8f) > 0.00001f
            || fabsf(daily.fats.current_amount - 0.19f) > 0.00001f) {
        fprintf(stderr, "Duplicate portions were not aggregated correctly.\n");
        return 1;
    }

    Meal daily_meals[] = {meals[0], meals[1]};
    Meal *daily_meal_list = daily_meals;
    removeMeal(&daily_meal_list, &daily.amount_of_meals, 0);

    char *updated_food = loadData(NULL, "data/daily_food.ftd");
    int removed_all_tomato_portions =
        strcmp(updated_food, "apple,0.04;tomatoes,0.08;") == 0;
    free(updated_food);
    free(daily.food_eaten);
    return removed_all_tomato_portions ? 0 : 1;
}

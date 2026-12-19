#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h> 
#include "raylib.h"         
#include "meals.h"
#include "file_accessing.h"

DailyCals loadDailyCals(Meal **meals, int *amount_of_meals) {
    DailyCals daily_cals = {0};
    daily_cals.amount_of_meals = 0;

    char *meal_data = loadData(NULL,"data/daily_food.ftd");
    char *stats_data = loadData(NULL,"data/max_intakes.ftd");

    for (int i = 0; i < *amount_of_meals; i++) {
        (*meals)[i].percentage = 0.0f;
        (*meals)[i].is_in_daily_list = false;
    }

    char *entry = meal_data;
    while (*entry != '\0') {
        char *entry_end = strchr(entry, ';');
        if (entry_end == NULL) {
            entry_end = entry + strlen(entry);
        }

        char *comma = memchr(entry, ',', (size_t)(entry_end - entry));
        if (comma != NULL && comma > entry && comma + 1 < entry_end) {
            char *amount_end;
            float percentage = strtof(comma + 1, &amount_end);
            if (amount_end != comma + 1) {
                while (amount_end < entry_end
                        && (*amount_end == ' ' || *amount_end == '\t'
                            || *amount_end == '\r' || *amount_end == '\n')) {
                    amount_end++;
                }

                if (amount_end == entry_end) {
                    size_t name_length = (size_t)(comma - entry);
                    for (int i = 0; i < *amount_of_meals; i++) {
                        if (strlen((*meals)[i].name) != name_length
                                || strncmp(entry, (*meals)[i].name, name_length) != 0) {
                            continue;
                        }

                        if (!(*meals)[i].is_in_daily_list) {
                            (*meals)[i].is_in_daily_list = true;
                            daily_cals.amount_of_meals++;
                        }
                        (*meals)[i].percentage += percentage;
                        daily_cals.current_calories += (*meals)[i].calories * percentage;
                        daily_cals.protein.current_amount += (*meals)[i].protein * percentage;
                        daily_cals.carbs.current_amount += (*meals)[i].carbs * percentage;
                        daily_cals.fats.current_amount += (*meals)[i].fats * percentage;
                        break;
                    }
                }
                else {
                    fprintf(stderr, "Skipping malformed daily food entry.\n");
                }
            }
            else {
                fprintf(stderr, "Skipping malformed daily food entry.\n");
            }
        }
        else if (entry_end > entry) {
            fprintf(stderr, "Skipping malformed daily food entry.\n");
        }

        entry = *entry_end == ';' ? entry_end + 1 : entry_end;
    }
    
    sscanf(stats_data,"%f,%f,%f,%f", &daily_cals.max_calories,
                                        &daily_cals.protein.daily_max,
                                        &daily_cals.carbs.daily_max,
                                        &daily_cals.fats.daily_max);
    daily_cals.food_eaten = malloc(strlen(meal_data) + 1);
    strcpy(daily_cals.food_eaten, meal_data);

    free(meal_data);
    free(stats_data);
    return daily_cals;
}

Meal loadMeal(const char* name) {
    Meal meal = {0};

    meal.name = name;
    meal.data = loadData(NULL,TextFormat("data/meals/%s.ftd",meal.name));

    sscanf(meal.data,"%f,%f,%f,%f",         &meal.calories,
                                            &meal.carbs,
                                            &meal.protein,
                                            &meal.fats);
    return meal;
}

void createMeal(const char *name, float calories, float carbs, float protein, float fats) {
    FILE *handle = fopen(TextFormat("data/meals/%s.ftd",name),"w");
    fprintf(handle,"%f,%f,%f,%f",calories,carbs,protein,fats);
    fclose(handle);
}

char *concatAllMeals(Meal **meals, int amount_of_meals, bool is_daily_list) {

    char *temp_string = malloc(sizeof(char)*260);
    char *result = calloc(1,sizeof(char));

    for (int i = 0; i < amount_of_meals; i++) {

        strcpy(temp_string,(*meals)[i].name);

        if (!is_daily_list) {
            strcat(temp_string,TextFormat(": Calories = %2.f , Carbs = %2.f , Protein = %2.f , Fats: %2.f", 
                (*meals)[i].calories,
                (*meals)[i].carbs,
                (*meals)[i].protein,
                (*meals)[i].fats));
                
        }
        else {
            strcat(temp_string,TextFormat(" %.2fg",(*meals)[i].percentage * 100.0f));
        }

        if (i != amount_of_meals-1) {
            strcat(temp_string,";");
        }
                
        char *temp = realloc(result, (strlen(temp_string) + strlen(result) + 1));
        result = temp;
        strcat(result,temp_string);

        memset(temp_string,0,260);
        temp_string[0] = '\0';

    }

    free(temp_string);
    return result;
}

// Note thsi is the first application of  a linked list so in the future please implement it as so 
void deleteMeal(Meal **meals,int* amount_of_meals, int selected_index) {

    remove(TextFormat("data/meals/%s.ftd",(*meals)[selected_index].name));
    char **list_of_names;
    *amount_of_meals = countAmountOfMeals(&list_of_names);
    for (int i = 0; i < *amount_of_meals; i++) {
        (*meals)[i] = loadMeal(list_of_names[i]);
    }
    free(list_of_names);
}

void removeMeal(Meal **meals, int *amount_of_meals, int selected_index) {
    if (meals == NULL || *meals == NULL || amount_of_meals == NULL
            || selected_index < 0 || selected_index >= *amount_of_meals) {
        return;
    }

    char *daily_food = loadData(NULL, "data/daily_food.ftd");
    size_t daily_food_length = strlen(daily_food);
    char *updated_food = malloc(daily_food_length + 1);
    if (updated_food == NULL) {
        fprintf(stderr, "Unable to allocate memory while removing a meal.\n");
        free(daily_food);
        return;
    }

    const char *meal_name = (*meals)[selected_index].name;
    size_t meal_name_length = strlen(meal_name);
    char *entry = daily_food;
    char *output = updated_food;
    bool removed_meal = false;

    while (*entry != '\0') {
        char *entry_end = strchr(entry, ';');
        bool has_separator = entry_end != NULL;
        if (entry_end == NULL) {
            entry_end = entry + strlen(entry);
        }
        char *comma = memchr(entry, ',', (size_t)(entry_end - entry));
        bool matches_meal = comma != NULL
            && (size_t)(comma - entry) == meal_name_length
            && strncmp(entry, meal_name, meal_name_length) == 0;

        if (matches_meal) {
            removed_meal = true;
        }
        else {
            size_t entry_length = (size_t)(entry_end - entry);
            memcpy(output, entry, entry_length);
            output += entry_length;
            if (has_separator) {
                *output++ = ';';
            }
        }

        entry = has_separator ? entry_end + 1 : entry_end;
    }
    *output = '\0';

    if (removed_meal) {
        FILE *handle = fopen("data/daily_food.ftd", "w");
        if (handle == NULL) {
            fprintf(stderr, "Could not open daily food data for writing.\n");
        }
        else {
            size_t updated_length = (size_t)(output - updated_food);
            size_t bytes_written = fwrite(updated_food, sizeof(char), updated_length, handle);
            int close_result = fclose(handle);
            if (bytes_written != updated_length || close_result != 0) {
                fprintf(stderr, "Could not save the updated daily food data.\n");
            }
            else if (*amount_of_meals > 0) {
                (*amount_of_meals)--;
            }
        }
    }

    free(updated_food);
    free(daily_food);
}

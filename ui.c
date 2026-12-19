#include "ui.h"
#include "raygui.h"
#include "raylib.h"
#include "stats.h"
#include "file_accessing.h"
#include "meals.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *buildMealDropdownItems(char **meal_names, int meal_count) {
    size_t items_size = 1;
    for (int i = 0; i < meal_count; i++) {
        items_size += strlen(meal_names[i]) + (i > 0 ? 1 : 0);
    }

    char *items = malloc(items_size);
    if (items == NULL) return NULL;

    size_t offset = 0;
    for (int i = 0; i < meal_count; i++) {
        if (i > 0) items[offset++] = ';';
        size_t name_length = strlen(meal_names[i]);
        memcpy(items + offset, meal_names[i], name_length);
        offset += name_length;
    }
    items[offset] = '\0';
    return items;
}

static void freeMealNames(char **meal_names, int meal_count) {
    for (int i = 0; i < meal_count; i++) {
        free(meal_names[i]);
    }
    free(meal_names);
}

static int appendDailyMeal(const char *meal_name, float grams, char *error, size_t error_size) {
    const char *path = "data/daily_food.ftd";
    char *daily_food = loadData(NULL, path);
    if (daily_food == NULL) {
        snprintf(error, error_size, "Could not read daily food data.");
        return 0;
    }

    size_t food_length = strlen(daily_food);
    while (food_length > 0
            && (daily_food[food_length - 1] == ' ' || daily_food[food_length - 1] == '\t'
                || daily_food[food_length - 1] == '\r' || daily_food[food_length - 1] == '\n')) {
        daily_food[--food_length] = '\0';
    }

    int add_separator = food_length > 0 && daily_food[food_length - 1] != ';';
    size_t updated_capacity = food_length + (size_t)add_separator + strlen(meal_name) + 64;
    char *updated_food = malloc(updated_capacity);
    if (updated_food == NULL) {
        snprintf(error, error_size, "Not enough memory to add this meal.");
        free(daily_food);
        return 0;
    }

    memcpy(updated_food, daily_food, food_length);
    size_t offset = food_length;
    if (add_separator) updated_food[offset++] = ';';

    int entry_length = snprintf(
        updated_food + offset,
        updated_capacity - offset,
        "%s,%.6g;",
        meal_name,
        grams / 100.0f
    );
    if (entry_length < 0 || (size_t)entry_length >= updated_capacity - offset) {
        snprintf(error, error_size, "Could not format the daily food entry.");
        free(updated_food);
        free(daily_food);
        return 0;
    }

    size_t updated_length = offset + (size_t)entry_length;
    FILE *handle = fopen(path, "w");
    if (handle == NULL) {
        snprintf(error, error_size, "Could not open daily food data for writing.");
        free(updated_food);
        free(daily_food);
        return 0;
    }

    size_t bytes_written = fwrite(updated_food, sizeof(char), updated_length, handle);
    int close_result = fclose(handle);
    free(updated_food);
    free(daily_food);

    if (bytes_written != updated_length || close_result != 0) {
        snprintf(error, error_size, "Could not save the daily food entry.");
        return 0;
    }
    return 1;
}

static int getMonthKey(const char *data, int day_index, int *month_key) {
    char date[32];
    int day;
    int month;
    int year;

    if (!getTime(data, day_index, date, sizeof(date))
            || sscanf(date, "%d-%d-%d", &day, &month, &year) != 3
            || day < 1 || day > 31 || month < 1 || month > 12) {
        return 0;
    }

    *month_key = year * 12 + month - 1;
    return 1;
}

bool drawPopUp(PopUpModes mode, bool *show, Stats *stats) {
    static char meal_name[64] = "";
    static char calories_input[32] = "";
    static char protein_input[32] = "";
    static char carbs_input[32] = "";
    static char fats_input[32] = "";
    static char grams_input[32] = "100";
    static char add_meal_error[128] = "";
    static int active_input = -1;
    static int selected_meal_index = 0;
    static bool dropdown_edit_mode = false;

    if (!*show) return false;

    const bool create_meal_popup = mode == CREATE_MEAL;
    const float popup_window_width = 420;
    const float popup_window_height = create_meal_popup ? 340 : mode == ADD_MEAL ? 280 : 200;
    const float popup_window_x = (GetScreenWidth() - popup_window_width) / 2;
    const float popup_window_y = (GetScreenHeight() - popup_window_height) / 2;
    const Rectangle popup_bounds = {popup_window_x, popup_window_y, popup_window_width, popup_window_height};

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){5, 9, 18, 170});
    DrawRectangle((int)popup_window_x + 6, (int)popup_window_y + 8, (int)popup_window_width, (int)popup_window_height, (Color){0, 0, 0, 100});
    DrawRectangleRec(popup_bounds, (Color){20, 29, 46, 255});
    DrawRectangleLinesEx(popup_bounds, 1, (Color){70, 91, 125, 255});
    DrawRectangle((int)popup_window_x, (int)popup_window_y, (int)popup_window_width, 4, (Color){74, 144, 226, 255});

    if (GuiButton((Rectangle){popup_window_x + popup_window_width - 42, popup_window_y + 12, 30, 30}, "X")) {
        *show = false;
        active_input = -1;
        memset(meal_name, 0, sizeof(meal_name));
        memset(calories_input, 0, sizeof(calories_input));
        memset(protein_input, 0, sizeof(protein_input));
        memset(carbs_input, 0, sizeof(carbs_input));
        memset(fats_input, 0, sizeof(fats_input));
        strcpy(grams_input, "100");
        add_meal_error[0] = '\0';
        selected_meal_index = 0;
        dropdown_edit_mode = false;
        return false;
    }

    DrawRectangle((int)popup_window_x + 24, (int)popup_window_y + 58, (int)popup_window_width - 48, 1, (Color){45, 60, 82, 255});

    if (create_meal_popup) {
        Rectangle input_bounds[5] = {
            {popup_window_x + 24, popup_window_y + 82, popup_window_width - 48, 30},
            {popup_window_x + 24, popup_window_y + 146, 170, 30},
            {popup_window_x + 226, popup_window_y + 146, 170, 30},
            {popup_window_x + 24, popup_window_y + 208, 170, 30},
            {popup_window_x + 226, popup_window_y + 208, 170, 30}
        };
        char *input_values[5] = {meal_name, calories_input, protein_input, carbs_input, fats_input};
        int input_sizes[5] = {sizeof(meal_name), sizeof(calories_input), sizeof(protein_input), sizeof(carbs_input), sizeof(fats_input)};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse_position = GetMousePosition();
            active_input = -1;
            for (int i = 0; i < 5; i++) {
                if (CheckCollisionPointRec(mouse_position, input_bounds[i])) active_input = i;
            }
        }

        GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 62, popup_window_width - 48, 18}, "Meal name");
        GuiTextBox(input_bounds[0], input_values[0], input_sizes[0], active_input == 0);
        GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 124, 170, 18}, "Calories");
        GuiLabel((Rectangle){popup_window_x + 226, popup_window_y + 124, 170, 18}, "Protein");
        GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 186, 170, 18}, "Carbs");
        GuiLabel((Rectangle){popup_window_x + 226, popup_window_y + 186, 170, 18}, "Fats");
        for (int i = 1; i < 5; i++) {
            GuiTextBox(input_bounds[i], input_values[i], input_sizes[i], active_input == i);
        }

        DrawRectangle((int)popup_window_x + 24, (int)popup_window_y + 258, (int)popup_window_width - 48, 1, (Color){45, 60, 82, 255});
        if (GuiButton((Rectangle){popup_window_x + 110, popup_window_y + 276, 200, 38}, "Create")) {
            float calories;
            float protein;
            float carbs;
            float fats;
            char meal_data[160];
            snprintf(meal_data, sizeof(meal_data), "%s,%s,%s,%s", calories_input, protein_input, carbs_input, fats_input);
            if (sscanf(meal_data, "%f,%f,%f,%f", &calories, &protein, &carbs, &fats) == 4) {
                createMeal(meal_name, calories, carbs, protein, fats);
                *show = false;
                active_input = -1;
                memset(meal_name, 0, sizeof(meal_name));
                memset(calories_input, 0, sizeof(calories_input));
                memset(protein_input, 0, sizeof(protein_input));
                memset(carbs_input, 0, sizeof(carbs_input));
                memset(fats_input, 0, sizeof(fats_input));
                return true;
            }
        }
    }
    else if (mode == RESET_PROGRESS) {
        int previous_align = GuiGetStyle(LABEL, TEXT_ALIGNMENT);
        GuiSetStyle(LABEL, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
        GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 72, popup_window_width - 48, 44}, "Would you like to reset your progress?");
        GuiSetStyle(LABEL, TEXT_ALIGNMENT, previous_align);

        DrawRectangle((int)popup_window_x + 24, (int)popup_window_y + 132, (int)popup_window_width - 48, 1, (Color){45, 60, 82, 255});

        if (GuiButton((Rectangle){popup_window_x + 110, popup_window_y + 148, 200, 38}, "Accept")) {
            *show = false;
            writeStartingStatsData();
            *stats = loadStats();
        }
    }
    else if (mode == ADD_MEAL) {
        char **meal_names = NULL;
        int meal_count = countAmountOfMeals(&meal_names);
        char *meal_items = buildMealDropdownItems(meal_names, meal_count);
        Rectangle dropdown_bounds = {popup_window_x + 24, popup_window_y + 84, popup_window_width - 48, 30};
        Rectangle grams_bounds = {popup_window_x + 24, popup_window_y + 148, popup_window_width - 48, 30};

        if (meal_count <= 0) {
            GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 74, popup_window_width - 48, 22}, "Create a meal before adding it to today.");
        }
        else if (meal_items == NULL) {
            snprintf(add_meal_error, sizeof(add_meal_error), "Unable to load meal choices.");
        }
        else {
            if (selected_meal_index < 0 || selected_meal_index >= meal_count) {
                selected_meal_index = 0;
            }
            GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 62, popup_window_width - 48, 18}, "Meal");
            if (GuiDropdownBox(dropdown_bounds, meal_items, &selected_meal_index, dropdown_edit_mode)) {
                dropdown_edit_mode = !dropdown_edit_mode;
            }
        }

        GuiLabel((Rectangle){popup_window_x + 24, popup_window_y + 126, popup_window_width - 48, 18}, "Amount (g)");
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            active_input = CheckCollisionPointRec(GetMousePosition(), grams_bounds) ? 5 : -1;
        }
        GuiTextBox(grams_bounds, grams_input, sizeof(grams_input), active_input == 5);

        if (add_meal_error[0] != '\0') {
            DrawText(add_meal_error, (int)popup_window_x + 24, (int)popup_window_y + 184, 14, (Color){240, 82, 82, 255});
        }
        DrawRectangle((int)popup_window_x + 24, (int)popup_window_y + 204, (int)popup_window_width - 48, 1, (Color){45, 60, 82, 255});

        if (GuiButton((Rectangle){popup_window_x + 24, popup_window_y + 220, 176, 36}, "Close")) {
            *show = false;
            active_input = -1;
            dropdown_edit_mode = false;
            selected_meal_index = 0;
            strcpy(grams_input, "100");
            add_meal_error[0] = '\0';
            free(meal_items);
            freeMealNames(meal_names, meal_count);
            return false;
        }

        if (GuiButton((Rectangle){popup_window_x + 220, popup_window_y + 220, 176, 36}, "Accept")) {
            char *amount_end = NULL;
            float grams = strtof(grams_input, &amount_end);
            while (amount_end != NULL && (*amount_end == ' ' || *amount_end == '\t')) amount_end++;

            if (meal_count <= 0 || meal_items == NULL) {
                snprintf(add_meal_error, sizeof(add_meal_error), "No available meals to add.");
            }
            else if (amount_end == grams_input || amount_end == NULL || *amount_end != '\0'
                    || !isfinite(grams) || grams <= 0.0f) {
                snprintf(add_meal_error, sizeof(add_meal_error), "Enter a valid amount greater than 0 g.");
            }
            else if (strchr(meal_names[selected_meal_index], ',') != NULL
                    || strchr(meal_names[selected_meal_index], ';') != NULL) {
                snprintf(add_meal_error, sizeof(add_meal_error), "Meal names cannot contain ',' or ';'.");
            }
            else if (appendDailyMeal(meal_names[selected_meal_index], grams, add_meal_error, sizeof(add_meal_error))) {
                *show = false;
                active_input = -1;
                dropdown_edit_mode = false;
                selected_meal_index = 0;
                strcpy(grams_input, "100");
                add_meal_error[0] = '\0';
                free(meal_items);
                freeMealNames(meal_names, meal_count);
                return true;
            }
        }

        free(meal_items);
        freeMealNames(meal_names, meal_count);
    }
    return false;
}

void drawWeightBox(WeightBox weightbox, Stats stats) {
    int left = (int)weightbox.pos.x;
    int top = (int)weightbox.pos.y;
    int width = (int)weightbox.size.x;
    int height = (int)weightbox.size.y;
    const int weight_intervals = 5;
    Vector2 previous_day_weight = {0};

    GuiLabel((Rectangle){weightbox.pos.x,weightbox.pos.y-24,120,20},"Weight History");
    DrawRectangle(left, top, width, height, (Color){24,34,54,255});

    // Draw horizontal grid lines to make weight changes easier to compare.
    for (int i = 0; i <= weight_intervals; i++) {
        int y = top + (height * i) / weight_intervals;
        DrawLine(left, y, left + width, y, (Color){36,48,72,255});
    }
    if (weightbox.day_count > 0) {
        // Each mode selects a time window; the yearly view spans 12 calendar months.
        int range_days = weightbox.mode == YEAR ? 365
            : weightbox.mode == MONTH ? 60
            : 7;
        int visible_days = weightbox.day_count < range_days
            ? weightbox.day_count
            : range_days;
        // Align the selected window with the most recent saved record.
        int day_offset = weightbox.day_count - visible_days;
        int visible_point_count;
        int monthly_day_indices[12];
        int monthly_keys[12];

        if (weightbox.mode == YEAR) {
            visible_point_count = 0;
            // Keep the first saved measurement in each month for the yearly trend.
            for (int day = day_offset; day < weightbox.day_count; day++) {
                int month_key;
                if (!getMonthKey(stats.old_data, day, &month_key)
                        || (visible_point_count > 0
                            && monthly_keys[visible_point_count - 1] == month_key)) {
                    continue;
                }

                if (visible_point_count == 12) {
                    for (int point = 1; point < 12; point++) {
                        monthly_day_indices[point - 1] = monthly_day_indices[point];
                        monthly_keys[point - 1] = monthly_keys[point];
                    }
                    visible_point_count--;
                }
                monthly_day_indices[visible_point_count] = day;
                monthly_keys[visible_point_count] = month_key;
                visible_point_count++;
            }
        } else if (weightbox.mode == MONTH) {
            // Sample the first available record in each week of the two-month window.
            visible_point_count = (visible_days + 6) / 7;
        } else {
            // The weekly view draws every available day in the selected window.
            visible_point_count = visible_days;
        }

        for (int point = 0; point < visible_point_count; point++) {
            int data_day;
            int x;
            if (weightbox.mode == YEAR) {
                data_day = monthly_day_indices[point];
                // Place monthly points according to calendar month, not record count.
                int first_visible_month = monthly_keys[visible_point_count - 1] - 11;
                int month_offset = monthly_keys[point] - first_visible_month;
                if (month_offset < 0) {
                    month_offset = 0;
                } else if (month_offset > 11) {
                    month_offset = 11;
                }
                x = left + (width * month_offset) / 11;
            } else if (weightbox.mode == MONTH) {
                // Use each week's first record and space samples evenly across the chart.
                data_day = day_offset + point * 7;
                x = left + (width * point) / (visible_point_count > 1 ? visible_point_count - 1 : 1);
            } else {
                data_day = day_offset + point;
                x = left + (width * point) / (visible_point_count > 1 ? visible_point_count - 1 : 1);
            }

            float weight = getWeight(stats.old_data, data_day);
            float weight_range = weightbox.max_weight - weightbox.min_weight;
            float normalized_weight = weight_range > 0.0f
                ? (weight - weightbox.min_weight) / weight_range
                : 0.0f;
            if (normalized_weight < 0.0f) normalized_weight = 0.0f;
            if (normalized_weight > 1.0f) normalized_weight = 1.0f;
            // Convert the weight to a vertical chart position within the configured range.
            int y = top + height - 5 - (int)(normalized_weight * (height - 10));
            char date[32];

            // Draw a guide, connect this sample to the prior one, then mark its value.
            DrawLine(x, top, x, top + height, (Color){36,48,72,255});
            if (point > 0) {
                DrawLineEx((Vector2){x,y},(Vector2){previous_day_weight.x,previous_day_weight.y},2,RAYWHITE);
            }
            DrawCircle(x, y, 5.0f, BLUE);
            // Year mode labels calendar months; shorter modes show the saved date.
            if (weightbox.mode == YEAR) {
                int month = monthly_keys[point] % 12 + 1;
                int year = monthly_keys[point] / 12;
                snprintf(date, sizeof(date), "%02d/%02d", month, year % 100);
                GuiLabel((Rectangle) {x - MeasureText(date, 18) / 2, top + height + 4,64,16},date);
            } else if (getTime(stats.old_data, data_day, date, sizeof(date)) && date[0] != '\0') {
                if (weightbox.mode == MONTH) {
                    int day;
                    int month;
                    int year;
                    if (sscanf(date, "%d-%d-%d", &day, &month, &year) == 3) {
                        snprintf(date, sizeof(date), "%d-%d-%02d", day, month, year % 100);
                    }
                }
                GuiLabel((Rectangle) {x - MeasureText(date, 18) / 2, top + height + 4,128,16},date);
            }
            previous_day_weight.x = x;
            previous_day_weight.y = y; 
        } 
    }
}

static int getWorkoutMonthKey(const char *date, int *month_key) {
    int year;
    int month;
    int day;

    if (date == NULL || sscanf(date, "%4d-%2d-%2d", &year, &month, &day) != 3
            || year < 1 || month < 1 || month > 12 || day < 1 || day > 31) {
        return 0;
    }
    *month_key = year * 12 + month - 1;
    return 1;
}

static float getWorkoutEstimatedOneRepMax(const WorkoutRecord *record) {
    float best_estimate = 0.0f;
    for (size_t i = 0; i < record->set_count; i++) {
        float estimate = record->sets[i].weight_kg * (1.0f + record->sets[i].reps / 30.0f);
        if (estimate > best_estimate) {
            best_estimate = estimate;
        }
    }
    return best_estimate;
}

void drawWorkoutBox(WorkoutBox workoutbox, const WorkoutRecord *records, size_t record_count) {
    int left = (int)workoutbox.pos.x;
    int top = (int)workoutbox.pos.y;
    int width = (int)workoutbox.size.x;
    int height = (int)workoutbox.size.y;
    const int grid_intervals = 5;
    Vector2 previous_point = {0};

    GuiLabel((Rectangle){workoutbox.pos.x,workoutbox.pos.y-24,200,20},"Estimated 1RM (kg)");
    DrawRectangle(left, top, width, height, (Color){24,34,54,255});

    for (int i = 0; i <= grid_intervals; i++) {
        int y = top + (height * i) / grid_intervals;
        DrawLine(left, y, left + width, y, (Color){36,48,72,255});
    }
    if (records != NULL && record_count > 0) {
        int range_days = workoutbox.mode == YEAR ? 365
            : workoutbox.mode == MONTH ? 60
            : 7;
        int visible_days = (int)record_count < range_days
            ? (int)record_count
            : range_days;
        int day_offset = (int)record_count - visible_days;
        int visible_point_count;
        int monthly_day_indices[12];
        int monthly_keys[12];

        if (workoutbox.mode == YEAR) {
            visible_point_count = 0;
            for (int day = day_offset; day < (int)record_count; day++) {
                int month_key;
                if (!getWorkoutMonthKey(records[day].date, &month_key)
                        || (visible_point_count > 0
                            && monthly_keys[visible_point_count - 1] == month_key)) {
                    continue;
                }

                if (visible_point_count == 12) {
                    for (int point = 1; point < 12; point++) {
                        monthly_day_indices[point - 1] = monthly_day_indices[point];
                        monthly_keys[point - 1] = monthly_keys[point];
                    }
                    visible_point_count--;
                }
                monthly_day_indices[visible_point_count] = day;
                monthly_keys[visible_point_count] = month_key;
                visible_point_count++;
            }
        } else if (workoutbox.mode == MONTH) {
            // Sample the first available record in each week of the two-month window.
            visible_point_count = (visible_days + 6) / 7;
        } else {
            // The weekly view draws every available day in the selected window.
            visible_point_count = visible_days;
        }

        for (int point = 0; point < visible_point_count; point++) {
            int data_index;
            int x;
            if (workoutbox.mode == YEAR) {
                data_index = monthly_day_indices[point];
                int first_visible_month = monthly_keys[visible_point_count - 1] - 11;
                int month_offset = monthly_keys[point] - first_visible_month;
                if (month_offset < 0) {
                    month_offset = 0;
                } else if (month_offset > 11) {
                    month_offset = 11;
                }
                x = left + (width * month_offset) / 11;
            } else if (workoutbox.mode == MONTH) {
                data_index = day_offset + point * 7;
                x = left + (width * point) / (visible_point_count > 1 ? visible_point_count - 1 : 1);
            } else {
                data_index = day_offset + point;
                x = left + (width * point) / (visible_point_count > 1 ? visible_point_count - 1 : 1);
            }

            float estimated_one_rep_max = getWorkoutEstimatedOneRepMax(&records[data_index]);
            float value_range = workoutbox.max_weight - workoutbox.min_weight;
            float normalized_value = value_range > 0.0f
                ? (estimated_one_rep_max - workoutbox.min_weight) / value_range
                : 0.0f;
            if (normalized_value < 0.0f) normalized_value = 0.0f;
            if (normalized_value > 1.0f) normalized_value = 1.0f;
            int y = top + height - 5 - (int)(normalized_value * (height - 10));
            char date[16];

            DrawLine(x, top, x, top + height, (Color){36,48,72,255});
            if (point > 0) {
                DrawLineEx((Vector2){x,y},(Vector2){previous_point.x,previous_point.y},2,RAYWHITE);
            }
            DrawCircle(x, y, 5.0f, BLUE);
            if (workoutbox.mode == YEAR) {
                int month = monthly_keys[point] % 12 + 1;
                int year = monthly_keys[point] / 12;
                snprintf(date, sizeof(date), "%02d/%02d", month, year % 100);
                GuiLabel((Rectangle) {x - MeasureText(date, 18) / 2, top + height + 4,64,16},date);
            } else {
                int year;
                int month;
                int day;
                if (sscanf(records[data_index].date, "%4d-%2d-%2d", &year, &month, &day) == 3) {
                    snprintf(date, sizeof(date), "%02d/%02d/%02d", day, month, year % 100);
                    GuiLabel((Rectangle) {x - MeasureText(date, 18) / 2, top + height + 4,128,16},date);
                }
            }
            previous_point.x = x;
            previous_point.y = y;
        }
    }
}

void drawBMILineIndicator(float bmi, Rectangle bmi_container, int offset, float scale) {
    if (bmi > 50.0f) {
        bmi = 50.0f;
    }

    float x = bmi_container.x + offset + bmi * scale;
    float y = bmi_container.y + offset + bmi_container.height / 2;
    DrawLineEx((Vector2){x, y - 5}, (Vector2){x, y + 21}, 2.0f, RAYWHITE);
}

Color drawBMILine(Stats stats,Rectangle bmi_container) {
    const int offset = 20;
    const int block_height = 16;
    const int block_y = bmi_container.y+offset+(bmi_container.height/2);
    const float bar_length = (float)bmi_container.width-(offset*2);
    const float max_bmi = 50.0f;
    const float underweight_end = 18.5f;
    const float normal_end = 25.0f;
    const float risk_obesity_end = 30.0f;
    const float scale = bar_length/max_bmi;

    float bmi = stats.current_weight / ((stats.current_height / 100.0f) * (stats.current_height / 100.0f));
    
    Rectangle underweight_block = {
        bmi_container.x+offset+1, block_y, underweight_end*scale, block_height
    };
    Rectangle normal_block = {
        underweight_block.x+underweight_block.width-1, block_y,
        (normal_end-underweight_end)*scale, block_height
    };
    Rectangle risk_obesity = {
        normal_block.x+normal_block.width-1, block_y,
        (risk_obesity_end-normal_end)*scale, block_height
    };
    Rectangle obese = {
        risk_obesity.x+risk_obesity.width-1, block_y,
        bar_length-(underweight_block.width+normal_block.width+risk_obesity.width),
        block_height
    };

    DrawRectangle(underweight_block.x,underweight_block.y,underweight_block.width,underweight_block.height,BLUE);
    DrawRectangle(normal_block.x,normal_block.y,normal_block.width,normal_block.height,GREEN);
    DrawRectangle(risk_obesity.x,risk_obesity.y,risk_obesity.width,risk_obesity.height,YELLOW);
    DrawRectangle(obese.x,obese.y,obese.width,obese.height,RED);
    drawBMILineIndicator(bmi,bmi_container,offset,scale);

    const int label_y = block_y+block_height+4;
    const char *underweight_label = "Underweight";
    const char *normal_label = "Normal";
    const char *risk_label = "Obesity risk";
    const char *obese_label = "Obese";
    int previous_alignment = GuiGetStyle(LABEL, TEXT_ALIGNMENT);
    GuiSetStyle(LABEL, TEXT_ALIGNMENT, TEXT_ALIGN_CENTER);
    GuiLabel((Rectangle){underweight_block.x,label_y,underweight_block.width,20},underweight_label);
    GuiLabel((Rectangle){normal_block.x,label_y,normal_block.width,20},normal_label);
    GuiLabel((Rectangle){risk_obesity.x,label_y,risk_obesity.width,20},risk_label);
    GuiLabel((Rectangle){obese.x,label_y,obese.width,20},obese_label);
    GuiSetStyle(LABEL, TEXT_ALIGNMENT, previous_alignment);

    if (bmi < 18.5) {
        return BLUE;
    }
    else if (bmi < 25.0) {
        return GREEN;
    }
    else if (bmi < 30.0) {
        return YELLOW;
    }
    else {
        return RED;
    }

}
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <ctype.h>
#include <string.h>
#include <time.h>
#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "file_accessing.h"
#include "stats.h"
#include "ui.h"
#include "meals.h"

void drawStatsWindow(Stats *stats, WeightBox *weightbox, bool *popup) {
    static char weight_input[32];
    static char height_input[32];
    static bool weight_edit_mode = false;
    static bool height_edit_mode = false;

    // updating the amount of days for the graph to update
    weightbox->day_count = stats->amount_of_days;

    DrawLine(
        weightbox->pos.x,
        weightbox->pos.y - 48,
        weightbox->pos.x + 900,
        weightbox->pos.y - 48,
        (Color){36, 48, 72, 255}
    );

    if (GuiButton((Rectangle){520, 100, 40, 20}, "1W")) {
        weightbox->mode = WEEK;
    }
    if (GuiButton((Rectangle){564, 100, 40, 20}, "2M")) {
        weightbox->mode = MONTH;
    }
    if (GuiButton((Rectangle){608, 100, 40, 20}, "1Y")) {
        weightbox->mode = YEAR;
    }

    drawWeightBox(*weightbox, *stats);

    GuiLabel((Rectangle){700, 100, 120, 18}, TextFormat("Weight: %.1f", stats->current_weight));
    GuiLabel((Rectangle){828, 100, 120, 18}, TextFormat("Height: %.2f", stats->current_height));
    Rectangle weight_input_bounds = {700, 120, 120, 28};
    Rectangle height_input_bounds = {828, 120, 120, 28};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse_position = GetMousePosition();
        weight_edit_mode = CheckCollisionPointRec(mouse_position, weight_input_bounds);
        height_edit_mode = CheckCollisionPointRec(mouse_position, height_input_bounds);
    }
    GuiTextBox(weight_input_bounds, weight_input, sizeof(weight_input), weight_edit_mode);
    GuiTextBox(height_input_bounds, height_input, sizeof(height_input), height_edit_mode);

    float new_weight;
    float new_height;
    sscanf(height_input, "%f", &new_height);
    sscanf(weight_input, "%f", &new_weight);

    if (GuiButton((Rectangle){700, 158, 248, 42}, "Add New Day")) {
        addNewDay(stats, new_weight, new_height);
    }
    if (GuiButton((Rectangle){700, 210, 248, 42}, "Edit Existing Day")) {
        editCurrentDay(stats, new_weight, new_height);
    }
    if (GuiButton((Rectangle){700, 262, 248, 42}, "Reset All Saved Data")) {
        *popup = !*popup;
    }

    DrawRectangle(48, 320, 900, 128, (Color){24, 34, 54, 255});
    DrawRectangleLines(48, 320, 900, 128, (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){68, 330, 200, 20}, "BMI Percentage");
    DrawRectangleLines(68, 354, 132, 34, (Color){80, 96, 128, 255});
    GuiDrawText(
        TextFormat(
            "%.1f",
            stats->current_weight
                / ((stats->current_height / 100.0f) * (stats->current_height / 100.0f))
        ),
        (Rectangle){68, 354, 132, 34},
        1,
        drawBMILine(*stats, (Rectangle){48, 320, 900, 128})
    );

    drawPopUp(
        RESET_PROGRESS,
        popup,
        stats
    );
}

// god this function needs a rewrite
void drawMealsWindow(Meal **meals, int *amount_of_meals, DailyCals *daily_cals) {

    const float margin = 48;
    const float gap = 16;
    const float top = 70;
    const float bottom = 32;
    const float screen_width = (float)GetScreenWidth();
    const float screen_height = (float)GetScreenHeight();
    const float content_width = screen_width - margin * 2;
    const float content_height = screen_height - top - bottom;
    const float lower_panel_height = content_height * 0.55f;
    const float upper_panel_height = content_height - lower_panel_height - gap;
    const float lower_panel_header_height = 36;
    const float lower_food_list_width = (content_width - gap) * 2.0f / 3.0f;
    const float meals_of_day_panel_width = content_width - lower_food_list_width - gap;
    const float action_button_width = 180;
    const float action_column_width = action_button_width + gap;
    const float panel_width = (content_width - action_column_width - gap * 2) / 2;
    const float right_panel_x = margin + panel_width + gap;
    const float action_button_x = margin + content_width - action_button_width;
    const float lower_panel_y = top + upper_panel_height + gap;
    const float meals_of_day_panel_x = margin + lower_food_list_width + gap;

    static int scrolling_index = 0;
    static int is_list_view_active = -1;
    static int meals_of_day_scrolling_index = 0;
    static int meals_of_day_list_active = -1;
    static bool show_create_meal_popup = false;
    static bool show_add_meal_popup = false;

    char *list = concatAllMeals(meals,*amount_of_meals,false);

    Meal *array_of_daily_meals = calloc(*amount_of_meals, sizeof(Meal));
    int daily_meal_index = 0;

    for (int i = 0; i < *amount_of_meals; i++) {
        if ((*meals)[i].is_in_daily_list) {
            array_of_daily_meals[daily_meal_index++] = (*meals)[i];
        }
    }

    char *list_of_daily_meals = concatAllMeals(&array_of_daily_meals, daily_meal_index, true);

    DrawRectangle(margin, top, panel_width, upper_panel_height, (Color){24, 34, 54, 255});
    DrawRectangleLines(margin, top, panel_width, upper_panel_height, (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){margin + 8, top + 12, panel_width - 16, 24}, "Daily Calorie Budget");
    GuiSetStyle(PROGRESSBAR, BASE_COLOR_PRESSED, ColorToInt(RAYWHITE));
    GuiProgressBar(
        (Rectangle){margin + 16, top + 52, panel_width - 32, 18},
        NULL,
        NULL,
        &daily_cals->current_calories,
        0.0f,
        daily_cals->max_calories
    );
    GuiLabel(
        (Rectangle){margin + 16, top + 76, panel_width - 32, 20},
        TextFormat("%.0f / %.0f kcal", daily_cals->current_calories, daily_cals->max_calories)
    );

    DrawRectangle(right_panel_x, top, panel_width, upper_panel_height, (Color){24, 34, 54, 255});
    DrawRectangleLines(right_panel_x, top, panel_width, upper_panel_height, (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){right_panel_x + 8, top + 12, panel_width - 16, 24}, "Macronutrient Targets");
    GuiSetStyle(PROGRESSBAR, BASE_COLOR_PRESSED, ColorToInt((Color){70, 145, 255, 255}));
    GuiProgressBar(
        (Rectangle){right_panel_x + 16, top + 44, panel_width - 32, 12},
        NULL,
        NULL,
        &daily_cals->carbs.current_amount,
        0.0f,
        daily_cals->carbs.daily_max
    );
    GuiLabel(
        (Rectangle){right_panel_x + 16, top + 59, panel_width - 32, 16},
        TextFormat("Carbs: %.0f / %.0f g", daily_cals->carbs.current_amount, daily_cals->carbs.daily_max)
    );
    GuiSetStyle(PROGRESSBAR, BASE_COLOR_PRESSED, ColorToInt((Color){240, 82, 82, 255}));
    GuiProgressBar(
        (Rectangle){right_panel_x + 16, top + 78, panel_width - 32, 12},
        NULL,
        NULL,
        &daily_cals->protein.current_amount,
        0.0f,
        daily_cals->protein.daily_max
    );
    GuiLabel(
        (Rectangle){right_panel_x + 16, top + 93, panel_width - 32, 16},
        TextFormat("Protein: %.0f / %.0f g", daily_cals->protein.current_amount, daily_cals->protein.daily_max)
    );
    GuiSetStyle(PROGRESSBAR, BASE_COLOR_PRESSED, ColorToInt((Color){245, 196, 66, 255}));
    GuiProgressBar(
        (Rectangle){right_panel_x + 16, top + 112, panel_width - 32, 12},
        NULL,
        NULL,
        &daily_cals->fats.current_amount,
        0.0f,
        daily_cals->fats.daily_max
    );
    GuiLabel(
        (Rectangle){right_panel_x + 16, top + 127, panel_width - 32, 16},
        TextFormat("Fats: %.0f / %.0f g", daily_cals->fats.current_amount, daily_cals->fats.daily_max)
    );

    if (GuiButton((Rectangle){action_button_x, top, action_button_width, 36}, "Add Meal")) {
        show_add_meal_popup = true;
    }
    if (GuiButton((Rectangle){action_button_x, top + 40, action_button_width, 36}, "Remove Meal")){
        removeMeal(&array_of_daily_meals,&daily_cals->amount_of_meals,meals_of_day_list_active);
        char *previous_food_eaten = daily_cals->food_eaten;
        *daily_cals = loadDailyCals(meals, amount_of_meals);
        free(previous_food_eaten);
        meals_of_day_list_active = -1;
    }
    if (GuiButton((Rectangle){action_button_x, top + 80, action_button_width, 36}, "Create Meal")) {
        show_create_meal_popup = true;
    }
    if (GuiButton((Rectangle){action_button_x, top + 120, action_button_width, 36}, "Delete Meal")){
        deleteMeal(meals,amount_of_meals,is_list_view_active);
        char *previous_food_eaten = daily_cals->food_eaten;
        *daily_cals = loadDailyCals(meals, amount_of_meals);
        free(previous_food_eaten);
    }

    GuiSetStyle(LISTVIEW,TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    DrawRectangle(margin, lower_panel_y, lower_food_list_width, lower_panel_height, (Color){24, 34, 54, 255});
    DrawRectangleLines(margin, lower_panel_y, lower_food_list_width, lower_panel_height, (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){margin + 8, lower_panel_y + 12, lower_food_list_width - 16, 24}, "List of Meals");
    GuiListView(
        (Rectangle){margin, lower_panel_y + lower_panel_header_height, lower_food_list_width, lower_panel_height - lower_panel_header_height},
        list,
        &scrolling_index,
        &is_list_view_active
    );
    DrawRectangle(meals_of_day_panel_x, lower_panel_y, meals_of_day_panel_width, lower_panel_height, (Color){24, 34, 54, 255});
    DrawRectangleLines(meals_of_day_panel_x, lower_panel_y, meals_of_day_panel_width, lower_panel_height, (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){meals_of_day_panel_x + 8, lower_panel_y + 12, meals_of_day_panel_width - 16, 24}, "Meals of the day");
    GuiListView(
        (Rectangle){meals_of_day_panel_x, lower_panel_y + lower_panel_header_height, meals_of_day_panel_width, lower_panel_height - lower_panel_header_height},
        list_of_daily_meals,
        &meals_of_day_scrolling_index,
        &meals_of_day_list_active
    );
    
    if (drawPopUp(CREATE_MEAL, &show_create_meal_popup, NULL)) {
        char **new_list_of_names;
        int previous_amount = *amount_of_meals;
        int new_amount = countAmountOfMeals(&new_list_of_names);
        Meal *updated_meals = realloc(*meals, sizeof(Meal) * new_amount);
        if (updated_meals == NULL) {
            fprintf(stderr, "Unable to update meal list.\n");
            free(new_list_of_names);
            return;
        }
        *meals = updated_meals;
        for (int i = 0; i < previous_amount; i++) {
            free((*meals)[i].data);
        }
        *amount_of_meals = new_amount;
        for (int i = 0; i < *amount_of_meals; i++) {
            (*meals)[i] = loadMeal(new_list_of_names[i]);
        }
        free(new_list_of_names);
    }
    else if (drawPopUp(ADD_MEAL, &show_add_meal_popup, NULL)) {
        char *previous_food_eaten = daily_cals->food_eaten;
        *daily_cals = loadDailyCals(meals, amount_of_meals);
        free(previous_food_eaten);
    }

    free(list);
    free(array_of_daily_meals);
    free(list_of_daily_meals);
}

static int appendWorkoutText(char **text, size_t *length, size_t *capacity, const char *part) {
    size_t part_length = strlen(part);
    if (part_length > (size_t)-1 - *length - 1) return 0;
    size_t required = *length + part_length + 1;
    if (required > *capacity) {
        size_t new_capacity = *capacity > 0 ? *capacity : 64;
        while (new_capacity < required) {
            if (new_capacity > (size_t)-1 / 2) {
                new_capacity = required;
                break;
            }
            new_capacity *= 2;
        }
        char *resized_text = realloc(*text, new_capacity);
        if (resized_text == NULL) return 0;
        *text = resized_text;
        *capacity = new_capacity;
    }
    memcpy(*text + *length, part, part_length + 1);
    *length += part_length;
    return 1;
}

static int getTodayDate(char date[11]) {
    time_t current_time = time(NULL);
    struct tm *local_time = localtime(&current_time);
    return local_time != NULL && strftime(date, 11, "%Y-%m-%d", local_time) == 10;
}

static int isInputWhitespace(const char *text) {
    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') text++;
    return *text == '\0';
}

static void trimWorkoutName(char *name) {
    size_t start = 0;
    size_t end = strlen(name);

    while (start < end && isspace((unsigned char)name[start])) start++;
    while (end > start && isspace((unsigned char)name[end - 1])) end--;
    memmove(name, name + start, end - start);
    name[end - start] = '\0';
}

static int parseWorkoutSetInput(const char *weight_text, const char *reps_text,
                                WorkoutSet *set, bool *clear_sets) {
    char *weight_end;
    char *reps_end;

    *clear_sets = isInputWhitespace(weight_text) && isInputWhitespace(reps_text);
    if (*clear_sets) return 1;
    if (isInputWhitespace(weight_text) || isInputWhitespace(reps_text)) return 0;

    errno = 0;
    float weight_kg = strtof(weight_text, &weight_end);
    if (weight_end == weight_text || errno == ERANGE || !isfinite(weight_kg) || weight_kg <= 0.0f) {
        return 0;
    }
    while (*weight_end == ' ' || *weight_end == '\t') weight_end++;
    if (*weight_end != '\0') return 0;

    errno = 0;
    long reps = strtol(reps_text, &reps_end, 10);
    if (reps_end == reps_text || errno == ERANGE || reps <= 0 || reps > INT_MAX) {
        return 0;
    }
    while (*reps_end == ' ' || *reps_end == '\t') reps_end++;
    if (*reps_end != '\0') return 0;

    set->weight_kg = weight_kg;
    set->reps = (int)reps;
    *clear_sets = false;
    return 1;
}

static char *buildWorkoutList(char **workout_names, int workout_count, const char *today) {
    char *list_text = NULL;
    size_t list_length = 0;
    size_t list_capacity = 0;

    if (workout_count == 0) {
        if (!appendWorkoutText(&list_text, &list_length, &list_capacity, "No workouts found")) {
            free(list_text);
            return NULL;
        }
        return list_text;
    }

    for (int i = 0; i < workout_count; i++) {
        const char *workout_name = workout_names[i];
        WorkoutRecord *records = NULL;
        size_t record_count = 0;
        const WorkoutRecord *today_record = NULL;

        if (!loadWorkoutRecords(workout_name, &records, &record_count)) {
            freeWorkoutRecords(records, record_count);
            free(list_text);
            return NULL;
        }
        for (size_t record_index = 0; record_index < record_count; record_index++) {
            if (strcmp(records[record_index].date, today) == 0) {
                today_record = &records[record_index];
                break;
            }
        }

        if ((i > 0 && !appendWorkoutText(&list_text, &list_length, &list_capacity, ";"))
                || !appendWorkoutText(&list_text, &list_length, &list_capacity, workout_name)) {
            freeWorkoutRecords(records, record_count);
            free(list_text);
            return NULL;
        }
        if (today_record != NULL) {
            if (!appendWorkoutText(&list_text, &list_length, &list_capacity, " - ")) {
                freeWorkoutRecords(records, record_count);
                free(list_text);
                return NULL;
            }
            for (size_t set = 0; set < today_record->set_count; set++) {
                char set_text[64];
                snprintf(set_text, sizeof(set_text), "%s%d reps @ %.6g kg",
                         set > 0 ? " / " : "", today_record->sets[set].reps,
                         today_record->sets[set].weight_kg);
                if (!appendWorkoutText(&list_text, &list_length, &list_capacity, set_text)) {
                    freeWorkoutRecords(records, record_count);
                    free(list_text);
                    return NULL;
                }
            }
        }
        freeWorkoutRecords(records, record_count);
    }
    return list_text;
}

void drawWorkoutsWindow(WorkoutBox *workoutbox) {
    const float content_x = 48;
    const float content_y = 70;
    const float left_width = 600;
    const float gap = 16;
    const float controls_x = content_x + left_width + gap;
    const float controls_width = 900 - left_width - gap;
    const float list_y = 306;
    const float list_height = 108;

    static char workout_name_input[64];
    static char workout_weight_input[32];
    static char workout_reps_input[32];
    static bool workout_name_edit_mode = false;
    static bool weight_edit_mode = false;
    static bool reps_edit_mode = false;
    static int workout_scroll_index = 0;
    static int workout_list_active = -1;
    static int loaded_workout_index = -2;
    static char workout_status[128] = "";
    static bool workout_status_is_error = false;
    char **workout_names = NULL;
    int workout_count = countWorkoutFolders(&workout_names);
    bool workout_folders_failed = workout_count < 0;
    char today[11] = "";
    char *workout_list = NULL;
    bool workout_list_is_owned = true;
    WorkoutRecord *selected_records = NULL;
    size_t selected_record_count = 0;

    if (workout_folders_failed) {
        workout_count = 0;
        snprintf(workout_status, sizeof(workout_status), "Unable to read workout folders.");
        workout_status_is_error = true;
    }
    if (!getTodayDate(today)) {
        snprintf(workout_status, sizeof(workout_status), "Unable to determine today's date.");
        workout_status_is_error = true;
    }
    workout_list = buildWorkoutList(workout_names, workout_count, today);
    if (workout_list == NULL) {
        workout_list = "Unable to load workout data";
        workout_list_is_owned = false;
        snprintf(workout_status, sizeof(workout_status), "Unable to read workout records.");
        workout_status_is_error = true;
    }

    DrawRectangle((int)content_x, (int)list_y, (int)left_width, (int)list_height,
                  (Color){24, 34, 54, 255});
    DrawRectangleLines((int)content_x, (int)list_y, (int)left_width, (int)list_height,
                       (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){content_x + 12, list_y + 8, left_width - 24, 20}, "Saved Workouts");
    GuiSetStyle(LISTVIEW, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    GuiListView(
        (Rectangle){content_x + 8, list_y + 32, left_width - 16, list_height - 40},
        workout_list,
        &workout_scroll_index,
        &workout_list_active
    );

    if (workout_count == 0
            || workout_list_active < 0
            || workout_list_active >= workout_count) {
        workout_list_active = -1;
    }
    if (workout_list_active != loaded_workout_index) {
        workout_weight_input[0] = '\0';
        workout_reps_input[0] = '\0';
        loaded_workout_index = workout_list_active;
        if (workout_list_active >= 0
                && loadWorkoutRecords(
                    workout_names[workout_list_active],
                    &selected_records,
                    &selected_record_count
                )) {
            for (size_t i = 0; i < selected_record_count; i++) {
                if (strcmp(selected_records[i].date, today) == 0) {
                    if (selected_records[i].set_count > 0) {
                        const WorkoutSet *set =
                            &selected_records[i].sets[selected_records[i].set_count - 1];
                        snprintf(workout_weight_input, sizeof(workout_weight_input),
                                 "%.6g", set->weight_kg);
                        snprintf(workout_reps_input, sizeof(workout_reps_input),
                                 "%d", set->reps);
                    }
                    break;
                }
            }
        } else if (workout_list_active >= 0) {
            snprintf(workout_status, sizeof(workout_status), "Unable to read selected workout.");
            workout_status_is_error = true;
        }
        freeWorkoutRecords(selected_records, selected_record_count);
        selected_records = NULL;
        selected_record_count = 0;
    }

    if (workout_list_active >= 0
            && !loadWorkoutRecords(
                workout_names[workout_list_active],
                &selected_records,
                &selected_record_count
            )) {
        snprintf(workout_status, sizeof(workout_status), "Unable to read selected workout.");
        workout_status_is_error = true;
        selected_records = NULL;
        selected_record_count = 0;
    }
    workoutbox->day_count = (int)selected_record_count;
    drawWorkoutBox(*workoutbox, selected_records, selected_record_count);

    if (GuiButton((Rectangle){520, 84, 40, 20}, "1W")) workoutbox->mode = WEEK;
    if (GuiButton((Rectangle){564, 84, 40, 20}, "2M")) workoutbox->mode = MONTH;
    if (GuiButton((Rectangle){608, 84, 40, 20}, "1Y")) workoutbox->mode = YEAR;

    DrawRectangle((int)controls_x, (int)content_y, (int)controls_width, 360,
                  (Color){24, 34, 54, 255});
    DrawRectangleLines((int)controls_x, (int)content_y, (int)controls_width, 360,
                       (Color){36, 48, 72, 255});
    GuiLabel((Rectangle){controls_x + 12, content_y + 10, controls_width - 24, 20}, "Workout Actions");

    GuiLabel((Rectangle){controls_x + 12, 110, controls_width - 24, 18}, "Workout name");
    Rectangle workout_name_bounds = {controls_x + 12, 130, controls_width - 24, 28};
    Rectangle weight_bounds = {controls_x + 12, 225, controls_width - 24, 28};
    Rectangle reps_bounds = {controls_x + 12, 280, controls_width - 24, 28};

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse_position = GetMousePosition();
        workout_name_edit_mode = CheckCollisionPointRec(mouse_position, workout_name_bounds);
        weight_edit_mode = CheckCollisionPointRec(mouse_position, weight_bounds);
        reps_edit_mode = CheckCollisionPointRec(mouse_position, reps_bounds);
    }

    GuiTextBox(workout_name_bounds, workout_name_input,
               sizeof(workout_name_input), workout_name_edit_mode);
    bool add_workout = GuiButton(
        (Rectangle){controls_x + 12, 164, controls_width - 24, 32},
        "Add Workout"
    );

    GuiLabel((Rectangle){controls_x + 12, 205, controls_width - 24, 18}, "Weight (kg)");
    GuiTextBox(weight_bounds, workout_weight_input,
               sizeof(workout_weight_input), weight_edit_mode);
    GuiLabel((Rectangle){controls_x + 12, 260, controls_width - 24, 18}, "Reps");
    GuiTextBox(reps_bounds, workout_reps_input,
               sizeof(workout_reps_input), reps_edit_mode);

    bool save_workout = GuiButton(
        (Rectangle){controls_x + 12, 316, controls_width - 24, 36},
        "Save Today's Set"
    );

    if (add_workout) {
        trimWorkoutName(workout_name_input);
        WorkoutFolderResult result = createWorkoutFolder(workout_name_input);
        if (result == WORKOUT_FOLDER_CREATED) {
            workout_status[0] = '\0';
            snprintf(workout_status, sizeof(workout_status), "Workout added.");
            workout_status_is_error = false;
            workout_name_input[0] = '\0';
            workout_list_active = -1;
            loaded_workout_index = -2;
            workout_scroll_index = 0;
            workout_weight_input[0] = '\0';
            workout_reps_input[0] = '\0';
        } else if (result == WORKOUT_FOLDER_EXISTS) {
            snprintf(workout_status, sizeof(workout_status), "That workout already exists.");
            workout_status_is_error = true;
        } else if (result == WORKOUT_FOLDER_INVALID_NAME) {
            snprintf(workout_status, sizeof(workout_status), "Enter a valid workout name.");
            workout_status_is_error = true;
        } else {
            snprintf(workout_status, sizeof(workout_status), "Unable to create workout folder.");
            workout_status_is_error = true;
        }
    }

    if (save_workout) {
        WorkoutSet set = {0};
        bool clear_sets = false;
        if (!getTodayDate(today)) {
            snprintf(workout_status, sizeof(workout_status), "Unable to determine today's date.");
            workout_status_is_error = true;
        } else if (workout_list_active < 0
                || workout_list_active >= workout_count) {
            snprintf(workout_status, sizeof(workout_status), "Select a workout first.");
            workout_status_is_error = true;
        } else if (!parseWorkoutSetInput(
                       workout_weight_input, workout_reps_input, &set, &clear_sets)) {
            snprintf(workout_status, sizeof(workout_status),
                     "Enter a positive weight and whole-number reps.");
            workout_status_is_error = true;
        } else if (!saveWorkoutRecord(
                       workout_names[workout_list_active],
                       today,
                       clear_sets ? NULL : &set,
                       clear_sets ? 0 : 1)) {
            snprintf(workout_status, sizeof(workout_status), "Unable to save today's set.");
            workout_status_is_error = true;
        } else {
            snprintf(workout_status, sizeof(workout_status),
                     clear_sets ? "Today's sets cleared." : "Today's set saved.");
            workout_status_is_error = false;
        }
    }
    if (workout_status[0] != '\0') {
        DrawText(workout_status, (int)controls_x + 12, 370, 12,
                 workout_status_is_error ? (Color){240, 82, 82, 255} : (Color){110, 210, 145, 255});
    }

    freeWorkoutRecords(selected_records, selected_record_count);
    if (workout_list_is_owned) free(workout_list);
    freeWorkoutFolderNames(workout_names, workout_count);
}

int main(int argc, char const *argv[]) {
    
    Stats stats = loadStats();
    
    char **list_of_names;
    int amount_of_meals = countAmountOfMeals(&list_of_names);
    Meal *meals = calloc(amount_of_meals,sizeof(Meal));
    for (int i = 0; i < amount_of_meals; i++) {
        meals[i] = loadMeal(list_of_names[i]);
    }
    
    DailyCals daily_cals = loadDailyCals(&meals, &amount_of_meals);

    WeightBox weightbox = {
        (Vector2) {48, 124},
        (Vector2) {600, 150},
        90.0f,
        60.0f,
        stats.amount_of_days,
        0
    };
    WorkoutBox workoutbox = {
        (Vector2) {48, 110},
        (Vector2) {600, 164},
        90.0f,
        60.0f,
        stats.amount_of_days,
        WEEK
    };
    bool show_popup = false;
    bool show_stats = true;
    bool show_meals = false;
    bool show_workouts = false;
    InitWindow(1024,480,"FitLife");
    GuiLoadStyle("style/custom_style.rgs");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        ClearBackground(CLITERAL(Color){ 11, 17, 32, 255 });
        BeginDrawing();
        if  (GuiButton((Rectangle) {48,18,190,35},"Measurements & Stats")) {
            show_stats = true;
            show_meals = false;
            show_workouts = false;
        }
        else if (GuiButton((Rectangle) {248,18,190,35},"Workouts & Machines")) {
            show_stats = false;
            show_meals = false;
            show_workouts = true;
        }

        else if (GuiButton((Rectangle) {448,18,190,35},"Diet & Nutrition")) {
            show_stats = false;
            show_meals = true;
            show_workouts = false;
        }
        
        if (show_stats) drawStatsWindow(&stats, &weightbox, &show_popup);
        if (show_meals) drawMealsWindow(&meals, &amount_of_meals, &daily_cals);
        if (show_workouts) drawWorkoutsWindow(&workoutbox);
        EndDrawing();
    }
    CloseWindow();
    free(stats.old_data);
    free(meals);
    free(list_of_names);
    return 0;
}

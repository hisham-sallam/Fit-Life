#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "stats.h"
#include "workouts.h"

typedef enum WindowModes {
    STATS = 0,
    MEALS = 1,
    WORKOUTS = 2
} WindowModes;

typedef enum WeightBoxModes {
    WEEK = 0,
    MONTH = 1,
    YEAR = 2
} WeightBoxModes;

typedef enum PopUpModes {
    RESET_PROGRESS = 0,
    CREATE_MEAL = 1,
    ADD_MEAL = 2
} PopUpModes;

typedef struct WeightBox {
    Vector2 pos;
    Vector2 size;
    float max_weight;
    float min_weight;
    int day_count;
    int mode;
} WeightBox;

typedef struct WorkoutBox {
    Vector2 pos;
    Vector2 size;
    float max_weight;
    float min_weight;
    int day_count;
    int mode;
} WorkoutBox;

bool drawPopUp(PopUpModes mode, bool *show, Stats *stats);
void drawWeightBox(WeightBox weightbox, Stats stats);
void drawWorkoutBox(WorkoutBox workoutbox, const WorkoutRecord *records, size_t record_count);
Color drawBMILine(Stats stats,Rectangle bmi_container);

#endif // UI_H
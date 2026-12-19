#ifndef WORKOUTS_H
#define WORKOUTS_H

#include <stddef.h>

typedef struct WorkoutSet {
    float weight_kg;
    int reps;
} WorkoutSet;

typedef struct WorkoutRecord {
    char date[11];
    WorkoutSet *sets;
    size_t set_count;
} WorkoutRecord;

int loadWorkoutRecords(const char *workout_name, WorkoutRecord **records, size_t *record_count);
void freeWorkoutRecords(WorkoutRecord *records, size_t record_count);
int saveWorkoutRecord(const char *workout_name, const char *date,
                      const WorkoutSet *sets, size_t set_count);

#endif

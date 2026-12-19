#include "workouts.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

static int buildWorkoutPath(const char *workout_name, char *path, size_t path_size) {
    if (workout_name == NULL || workout_name[0] == '\0'
            || strcmp(workout_name, ".") == 0 || strcmp(workout_name, "..") == 0
            || strchr(workout_name, '/') != NULL || strchr(workout_name, '\\') != NULL) {
        return 0;
    }

    int length = snprintf(path, path_size, "data/workouts/%s/progress.ftd", workout_name);
    return length >= 0 && (size_t)length < path_size;
}

static int isValidDate(const char *date) {
    int year;
    int month;
    int day;
    char trailing;

    return date != NULL && strlen(date) == 10
        && sscanf(date, "%4d-%2d-%2d%c", &year, &month, &day, &trailing) == 3
        && year >= 1 && month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

static int compareWorkoutRecords(const void *left, const void *right) {
    const WorkoutRecord *left_record = left;
    const WorkoutRecord *right_record = right;
    return strcmp(left_record->date, right_record->date);
}

void freeWorkoutRecords(WorkoutRecord *records, size_t record_count) {
    for (size_t i = 0; i < record_count; i++) {
        free(records[i].sets);
    }
    free(records);
}

int loadWorkoutRecords(const char *workout_name, WorkoutRecord **records, size_t *record_count) {
    char path[MAX_PATH];
    FILE *handle;
    char line[128];
    WorkoutRecord *loaded_records = NULL;
    size_t loaded_count = 0;

    if (records == NULL || record_count == NULL
            || !buildWorkoutPath(workout_name, path, sizeof(path))) {
        return 0;
    }
    *records = NULL;
    *record_count = 0;

    handle = fopen(path, "r");
    if (handle == NULL) {
        return errno == ENOENT;
    }

    while (fgets(line, sizeof(line), handle) != NULL) {
        char date[11];
        float weight_kg;
        int reps;
        int consumed = 0;
        char *remainder;
        size_t record_index;

        if (sscanf(line, "%10[^|]|%f|%d%n", date, &weight_kg, &reps, &consumed) != 3
                || strlen(date) != 10 || !isValidDate(date)
                || !isfinite(weight_kg) || weight_kg <= 0.0f || reps <= 0) {
            fclose(handle);
            freeWorkoutRecords(loaded_records, loaded_count);
            return 0;
        }
        remainder = line + consumed;
        while (*remainder == ' ' || *remainder == '\t' || *remainder == '\r' || *remainder == '\n') {
            remainder++;
        }
        if (*remainder != '\0') {
            fclose(handle);
            freeWorkoutRecords(loaded_records, loaded_count);
            return 0;
        }

        for (record_index = 0; record_index < loaded_count; record_index++) {
            if (strcmp(loaded_records[record_index].date, date) == 0) {
                break;
            }
        }
        if (record_index == loaded_count) {
            WorkoutRecord *resized_records = realloc(
                loaded_records,
                sizeof(*loaded_records) * (loaded_count + 1)
            );
            if (resized_records == NULL) {
                fclose(handle);
                freeWorkoutRecords(loaded_records, loaded_count);
                return 0;
            }
            loaded_records = resized_records;
            memset(&loaded_records[loaded_count], 0, sizeof(loaded_records[loaded_count]));
            memcpy(loaded_records[loaded_count].date, date, sizeof(date));
            loaded_count++;
        }

        WorkoutSet *resized_sets = realloc(
            loaded_records[record_index].sets,
            sizeof(*resized_sets) * (loaded_records[record_index].set_count + 1)
        );
        if (resized_sets == NULL) {
            fclose(handle);
            freeWorkoutRecords(loaded_records, loaded_count);
            return 0;
        }
        loaded_records[record_index].sets = resized_sets;
        resized_sets[loaded_records[record_index].set_count].weight_kg = weight_kg;
        resized_sets[loaded_records[record_index].set_count].reps = reps;
        loaded_records[record_index].set_count++;
    }

    int read_error = ferror(handle);
    int close_error = fclose(handle);
    if (read_error || close_error != 0) {
        freeWorkoutRecords(loaded_records, loaded_count);
        return 0;
    }
    if (loaded_count > 1) {
        qsort(loaded_records, loaded_count, sizeof(*loaded_records), compareWorkoutRecords);
    }
    *records = loaded_records;
    *record_count = loaded_count;
    return 1;
}

int saveWorkoutRecord(const char *workout_name, const char *date,
                      const WorkoutSet *sets, size_t set_count) {
    char path[MAX_PATH];
    char temporary_path[MAX_PATH];
    WorkoutRecord *records = NULL;
    size_t record_count = 0;
    size_t record_index;
    FILE *handle;
    int success = 1;

    if (!isValidDate(date) || (set_count > 0 && sets == NULL)
            || !buildWorkoutPath(workout_name, path, sizeof(path))) {
        return 0;
    }
    for (size_t i = 0; i < set_count; i++) {
        if (!isfinite(sets[i].weight_kg) || sets[i].weight_kg <= 0.0f || sets[i].reps <= 0) {
            return 0;
        }
    }
    if (!loadWorkoutRecords(workout_name, &records, &record_count)) {
        return 0;
    }

    for (record_index = 0; record_index < record_count; record_index++) {
        if (strcmp(records[record_index].date, date) == 0) {
            break;
        }
    }

    if (record_index < record_count) {
        free(records[record_index].sets);
        records[record_index].sets = NULL;
        records[record_index].set_count = 0;
        if (set_count == 0) {
            for (size_t i = record_index + 1; i < record_count; i++) {
                records[i - 1] = records[i];
            }
            record_count--;
        }
    } else if (set_count > 0) {
        WorkoutRecord *resized_records = realloc(
            records,
            sizeof(*records) * (record_count + 1)
        );
        if (resized_records == NULL) {
            freeWorkoutRecords(records, record_count);
            return 0;
        }
        records = resized_records;
        record_index = record_count++;
        memset(&records[record_index], 0, sizeof(records[record_index]));
        memcpy(records[record_index].date, date, 11);
    }

    if (set_count > 0) {
        records[record_index].sets = malloc(sizeof(*sets) * set_count);
        if (records[record_index].sets == NULL) {
            freeWorkoutRecords(records, record_count);
            return 0;
        }
        memcpy(records[record_index].sets, sets, sizeof(*sets) * set_count);
        records[record_index].set_count = set_count;
    }

    if (record_count > 1) {
        qsort(records, record_count, sizeof(*records), compareWorkoutRecords);
    }
    int temporary_path_length = snprintf(temporary_path, sizeof(temporary_path), "%s.tmp", path);
    if (temporary_path_length < 0 || (size_t)temporary_path_length >= sizeof(temporary_path)) {
        freeWorkoutRecords(records, record_count);
        return 0;
    }
    handle = fopen(temporary_path, "w");
    if (handle == NULL) {
        freeWorkoutRecords(records, record_count);
        return 0;
    }
    for (size_t i = 0; i < record_count && success; i++) {
        for (size_t set = 0; set < records[i].set_count; set++) {
            if (fprintf(handle, "%s|%.6g|%d\n", records[i].date,
                        records[i].sets[set].weight_kg, records[i].sets[set].reps) < 0) {
                success = 0;
                break;
            }
        }
    }
    if (fclose(handle) != 0) {
        success = 0;
    }
    if (success && !MoveFileExA(temporary_path, path, MOVEFILE_REPLACE_EXISTING)) {
        success = 0;
    }
    if (!success) {
        remove(temporary_path);
    }
    freeWorkoutRecords(records, record_count);
    return success;
}

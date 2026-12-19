#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_accessing.h"
#include "stats.h"
#include "raylib.h"
#include <time.h>

static int parseRecord(const char *record, float *height, float *weight,
                       char *date, size_t date_size) {
    char parsed_date[32] = "";
    int fields = sscanf(record, "%f,%f,%31[^;]", height, weight, parsed_date);

    if (date != NULL && date_size > 0) {
        date[0] = '\0';
        if (fields == 3) {
            snprintf(date, date_size, "%s", parsed_date);
        }
    }

    return fields >= 2;
}

static int getRecordAtDay(const char *data, int day_index, float *height,
                          float *weight, char *date, size_t date_size) {
    if (data == NULL || day_index < 0) {
        return 0;
    }

    int record_index = 0;
    const char *record = data;
    while (*record != '\0') {
        const char *end = strchr(record, ';');
        size_t record_length = end != NULL ? (size_t)(end - record) : strlen(record);

        if (record_length > 0) {
            float record_height;
            float record_weight;
            char parsed_date[32];

            if (parseRecord(record, &record_height, &record_weight,
                            parsed_date, sizeof(parsed_date))) {
                if (record_index == day_index) {
                    if (height != NULL) {
                        *height = record_height;
                    }
                    if (weight != NULL) {
                        *weight = record_weight;
                    }
                    if (date != NULL && date_size > 0) {
                        snprintf(date, date_size, "%s", parsed_date);
                    }
                    return 1;
                }
                record_index++;
            }
        }

        if (end == NULL) {
            break;
        }
        record = end + 1;
    }

    if (date != NULL && date_size > 0) {
        date[0] = '\0';
    }
    return 0;
}

float getWeight(const char *data, int day_index) {
    float weight = 0.0f;
    getRecordAtDay(data, day_index, NULL, &weight, NULL, 0);
    return weight;
}

float getHeight(const char *data, int day_index) {
    float height = 0.0f;
    getRecordAtDay(data, day_index, &height, NULL, NULL, 0);
    return height;
}

int getTime(const char *data, int day_index, char *date, size_t date_size) {
    return getRecordAtDay(data, day_index, NULL, NULL, date, date_size);
}

Stats loadStats(void) {
    Stats stats = {0};
    stats.old_data = loadData(NULL,"data/stats.ftd");

    if (stats.old_data == NULL) {
        return stats;
    }

    const char *record = stats.old_data;
    while (*record != '\0') {
        const char *end = strchr(record, ';');
        size_t record_length = end != NULL ? (size_t)(end - record) : strlen(record);

        if (record_length > 0) {
            float height;
            float weight;
            char date[32];

            if (parseRecord(record, &height, &weight, date, sizeof(date))) {
                stats.current_height = height;
                stats.current_weight = weight;
                stats.amount_of_days++;
            }
        }

        if (end == NULL) {
            break;
        }
        record = end + 1;
    }

    return stats;
}

void addNewDay(Stats *stats, float weight_input, float height_input) {
    time_t raw_time;
    time(&raw_time);

    struct tm *time_data = localtime(&raw_time);
    char date[32];

    char *day_data;
    day_data = TextFormat("%.2f,%.2f,",height_input,weight_input);

    date[0] = '\0';
    if (stats->amount_of_days > 0) {
        getRecordAtDay(stats->old_data, stats->amount_of_days - 1,NULL, NULL, date, sizeof(date));
    }
    
    if (strcmp(TextFormat("%d-%d-%d", time_data->tm_mday, time_data->tm_mon+1, time_data->tm_year+1900), date) == 0) {
        return;
    }

    snprintf(date, sizeof(date), "%d-%d-%d;", time_data->tm_mday, time_data->tm_mon+1, time_data->tm_year+1900);
    strcat(day_data,date);

    size_t new_size = strlen(stats->old_data) + strlen(day_data) + 1;
    char *resized_data = realloc(stats->old_data, new_size);

    stats->old_data = resized_data;
    strcat(stats->old_data,day_data);

    FILE *handle = fopen("data/stats.ftd","w");
    fwrite(stats->old_data,sizeof(char),strlen(stats->old_data),handle);
    fclose(handle);
    free(resized_data);

    *stats = loadStats();
}

void editCurrentDay(Stats* stats, float weight_input, float height_input) {
    // Getting Time 
    time_t raw_time;
    time(&raw_time);

    struct tm *time_data = localtime(&raw_time);
    char date[32];
    date[0] = '\0';

    // Getting weight and height
    char *day_data;
    day_data = TextFormat("%.2f,%.2f,",height_input,weight_input);

    // Applying the data and connecting it to a string
    snprintf(date, sizeof(date), "%d-%d-%d;", time_data->tm_mday, time_data->tm_mon+1, time_data->tm_year+1900);
    strcat(day_data,date);

    // Preparing the section of memory to be edited
    char *starting_ptr = strrchr(stats->old_data,';');
    int temp_location = strlen(stats->old_data);
    
    if (stats->amount_of_days == 1) {
        starting_ptr = stats->old_data;
        temp_location = 0;
    }
    else {
        starting_ptr --; // making the pointer start before the end of the current day
        temp_location --;
        
        while (*starting_ptr != ';') {
            starting_ptr--;
        }

        starting_ptr++; // making the pointer pointt to the start of the day
        temp_location++;

        temp_location = temp_location - strlen(starting_ptr);
    }

    // Resizing the old_data array
    size_t new_size = strlen(stats->old_data) - strlen(starting_ptr) + strlen(day_data) + 1;
    char *resized_data = realloc(stats->old_data, new_size);
    stats->old_data = resized_data;

    starting_ptr = &stats->old_data[temp_location];

    // Applying the edited day to the existing day
    for (size_t i = 0; i < strlen(day_data)+1; i++) {
        starting_ptr[i] = day_data[i];
    }
    
    // Finalizing and writing
    FILE *handle = fopen("data/stats.ftd","w");
    fwrite(stats->old_data,sizeof(char),strlen(stats->old_data),handle);
    fclose(handle);
    free(resized_data);
    
    *stats = loadStats();
}

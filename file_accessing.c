#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <fileapi.h>
#include <handleapi.h>
#include <errhandlingapi.h>
#include <winerror.h>
#include "file_accessing.h"
#include "raylib.h"

int countAmountOfMeals(char ***list_of_names) {
    int count = 0;
    WIN32_FIND_DATA find_data;
    *list_of_names = calloc(1,sizeof(char*)); // making an initial 1 size for the pointers of the strings

    HANDLE h_find = FindFirstFile("data\\meals\\*",&find_data);
    
    do {
        if (strcmp(find_data.cFileName, ".") == 0 || strcmp(find_data.cFileName, "..") == 0) {
            continue;
        }
        
        if (!(find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && strstr(find_data.cFileName,".ftd") != NULL) { 
            char * temp = realloc(*list_of_names,sizeof(char *) * (count+1) ); // reallocating for the amount of pointers at a time
            *list_of_names = temp; // assigning temp for memory address change
            
            char name[FILENAME_MAX];
            strcpy(name,find_data.cFileName);
            name[strlen(name) - 4] = '\0';

            (*list_of_names)[count] = calloc(FILENAME_MAX,sizeof(char)); // allocating the actual string
            strcpy((*list_of_names)[count],name); // assinging the data

            count++; 
        }
        
    } while (FindNextFile(h_find, &find_data) != 0);
    
    return count;
}

void freeWorkoutFolderNames(char **list_of_names, int count) {
    for (int i = 0; i < count; i++) {
        free(list_of_names[i]);
    }
    free(list_of_names);
}

int countWorkoutFolders(char ***list_of_names) {
    int count = 0;
    WIN32_FIND_DATA find_data;
    HANDLE find_handle;

    if (list_of_names == NULL) return -1;
    *list_of_names = NULL;
    find_handle = FindFirstFile("data\\workouts\\*", &find_data);
    if (find_handle == INVALID_HANDLE_VALUE) return -1;

    do {
        if (strcmp(find_data.cFileName, ".") == 0
                || strcmp(find_data.cFileName, "..") == 0
                || !(find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            continue;
        }

        char **resized_names = realloc(*list_of_names, sizeof(char *) * (count + 1));
        if (resized_names == NULL) {
            FindClose(find_handle);
            freeWorkoutFolderNames(*list_of_names, count);
            *list_of_names = NULL;
            return -1;
        }
        *list_of_names = resized_names;
        size_t name_length = strlen(find_data.cFileName) + 1;
        (*list_of_names)[count] = malloc(name_length);
        if ((*list_of_names)[count] == NULL) {
            FindClose(find_handle);
            freeWorkoutFolderNames(*list_of_names, count);
            *list_of_names = NULL;
            return -1;
        }
        memcpy((*list_of_names)[count], find_data.cFileName, name_length);
        count++;
    } while (FindNextFile(find_handle, &find_data) != 0);

    DWORD search_error = GetLastError();
    FindClose(find_handle);
    if (search_error != ERROR_NO_MORE_FILES) {
        freeWorkoutFolderNames(*list_of_names, count);
        *list_of_names = NULL;
        return -1;
    }
    return count;
}

WorkoutFolderResult createWorkoutFolder(const char *workout_name) {
    char path[512];
    size_t name_length;

    if (workout_name == NULL || workout_name[0] == '\0') {
        return WORKOUT_FOLDER_INVALID_NAME;
    }

    name_length = strlen(workout_name);
    if (workout_name[0] == ' ' || workout_name[name_length - 1] == ' '
            || workout_name[name_length - 1] == '.') {
        return WORKOUT_FOLDER_INVALID_NAME;
    }
    for (size_t i = 0; i < name_length; i++) {
        char character = workout_name[i];
        if ((unsigned char)character < 32 || strchr("<>:\"/\\|?*", character) != NULL) {
            return WORKOUT_FOLDER_INVALID_NAME;
        }
    }

    int path_length = snprintf(path, sizeof(path), "data\\workouts\\%s", workout_name);
    if (path_length < 0 || (size_t)path_length >= sizeof(path)) {
        return WORKOUT_FOLDER_INVALID_NAME;
    }
    if (!CreateDirectoryA(path, NULL)) {
        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            return WORKOUT_FOLDER_EXISTS;
        }
        return WORKOUT_FOLDER_CREATE_ERROR;
    }
    return WORKOUT_FOLDER_CREATED;
}

void writeStartingStatsData() {
    FILE *handle = fopen("data/stats.ftd","w");
    char *starting_data = malloc(sizeof(char)*50);

    time_t raw_time;
    time(&raw_time);
    struct tm *time_data = localtime(&raw_time);

    snprintf(starting_data,50,"185.00,85.50,%d-%d-%d;",
        time_data->tm_mday, time_data->tm_mon+1, time_data->tm_year+1900);

    fwrite(starting_data, sizeof(char) ,strlen(starting_data),handle);
    fclose(handle);
    free(starting_data);
}

static int resize(FILE *handle) {
    fseek(handle,0,SEEK_END);
    int size = ftell(handle);
    rewind(handle);
    return size;
}

char* loadData(char *data, const char *path) {
    FILE *handle = fopen(path,"r");
    if (handle == NULL) {
        fclose(handle);
        writeStartingStatsData();
        handle = fopen(path,"r");
    }
    // getting the size of the file
    fseek(handle,0,SEEK_END);
    int size = ftell(handle);
    rewind(handle);

    // checking if the file is empty
    if (size == 0) {
        writeStartingStatsData();
        size = resize(handle);
    }

    // writing the return value
    data = calloc(size+1,sizeof(char));
    fgets(data,size+1,handle);

    fclose(handle);

    return data;
}

void writeData(char *data, const char *path) {
    FILE *handle = fopen(path,"w");
    fwrite(data,sizeof(char),strlen(data),handle);

    fclose(handle);
}
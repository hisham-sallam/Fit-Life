#ifndef FILE_ACCESSING_H
#define FILE_ACCESSING_H

typedef enum WorkoutFolderResult {
    WORKOUT_FOLDER_CREATED,
    WORKOUT_FOLDER_EXISTS,
    WORKOUT_FOLDER_INVALID_NAME,
    WORKOUT_FOLDER_CREATE_ERROR
} WorkoutFolderResult;

void writeData(char *data, const char *path);
int countAmountOfMeals(char ***list_of_names);
int countWorkoutFolders(char ***list_of_names);
void freeWorkoutFolderNames(char **list_of_names, int count);
WorkoutFolderResult createWorkoutFolder(const char *workout_name);
void writeStartingStatsData();
char *loadData(char *data, const char *path);

#endif // FILE_ACCESSING_H
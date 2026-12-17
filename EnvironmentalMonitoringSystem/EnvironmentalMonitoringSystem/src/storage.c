#define _POSIX_C_SOURCE 200809L

#include "storage.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define CSV_DELIMITER ';'
#define LINE_BUFFER_SIZE 512
#define MAX_FIELDS 10

#define SENSORS_HEADER "id;type;name;minLimit;maxLimit;currentValue;hasMeasurement"
#define MEASUREMENTS_HEADER "measurementId;sensorId;type;value;timestamp;status"
#define ALERTS_HEADER "measurementId;sensorId;type;value;minLimit;maxLimit;timestamp;reason"



static int buildPath(char *output, size_t size, const char *directory, const char *fileName)
{
    int written = snprintf(output, size, "%s/%s", directory, fileName);
    return written >= 0 && (size_t)written < size;
}


static void stripLineEnd(char *line)
{
    size_t length = strlen(line);

    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
        line[--length] = '\0';
    }
}


static int isHeaderLine(const char *line)
{
    return isalpha((unsigned char)line[0]);
}


static int splitFields(char *line, char *fields[], int maxFields)
{
    int count = 0;
    char *current = line;

    fields[count++] = current;
    for (; *current != '\0'; current++) {
        if (*current == CSV_DELIMITER) {
            *current = '\0';
            if (count >= maxFields) {
                return -1;
            }
            fields[count++] = current + 1;
        }
    }
    return count;
}

static int parseIntField(const char *text, int *value)
{
    char *end = NULL;
    long result;

    errno = 0;
    result = strtol(text, &end, 10);
    if (text[0] == '\0' || *end != '\0' || errno == ERANGE) {
        return 0;
    }
    *value = (int)result;
    return 1;
}

static int parseDoubleField(const char *text, double *value)
{
    char *end = NULL;
    double result;

    errno = 0;
    result = strtod(text, &end);
    if (text[0] == '\0' || *end != '\0' || errno == ERANGE || result != result) {
        return 0;
    }
    *value = result;
    return 1;
}

static int parseTimestampField(const char *text, char *timestamp)
{
    if (strlen(text) != TIMESTAMP_SIZE - 1) {
        return 0;
    }
    strcpy(timestamp, text);
    return 1;
}


static FILE *openForReading(const char *path, int *status)
{
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        if (errno == ENOENT) {
            printf("Файлът %s не съществува – ще бъде създаден при първото записване.\n", path);
            *status = 0;
        } else {
            printf("Грешка: файлът %s не може да бъде отворен за четене (%s).\n",
                   path, strerror(errno));
            *status = -1;
        }
    }
    return file;
}


static FILE *openForAppend(const char *path, const char *header)
{
    FILE *file = fopen(path, "a");

    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && ftell(file) == 0) {
        fprintf(file, "%s\n", header);
    }
    return file;
}


static int closeChecked(FILE *file)
{
    int ok = !ferror(file);

    if (fclose(file) != 0) {
        ok = 0;
    }
    return ok;
}


static FILE *openTemporary(const char *path, char *temporaryPath, size_t size)
{
    int written = snprintf(temporaryPath, size, "%s.tmp", path);

    if (written < 0 || (size_t)written >= size) {
        return NULL;
    }
    return fopen(temporaryPath, "w");
}

static int commitTemporary(FILE *file, const char *temporaryPath, const char *path)
{
    if (!closeChecked(file)) {
        remove(temporaryPath);
        return 0;
    }
    if (rename(temporaryPath, path) != 0) {
        remove(temporaryPath);
        return 0;
    }
    return 1;
}

static void reportSkipped(int skipped, const char *path)
{
    if (skipped > 0) {
        printf("Внимание: пропуснати са %d невалидни реда във файла %s.\n", skipped, path);
    }
}


int initStoragePaths(StoragePaths *paths, const char *directory)
{
    if (directory == NULL || directory[0] == '\0') {
        directory = ".";
    }
    return buildPath(paths->directory, sizeof paths->directory, directory, "") &&
           buildPath(paths->sensorsFile, sizeof paths->sensorsFile, directory, "sensors.csv") &&
           buildPath(paths->measurementsFile, sizeof paths->measurementsFile, directory,
                     "measurements.csv") &&
           buildPath(paths->alertsFile, sizeof paths->alertsFile, directory, "alerts.csv");
}

int ensureDataDirectory(const StoragePaths *paths)
{
    struct stat info;

    if (stat(paths->directory, &info) == 0) {
        if (S_ISDIR(info.st_mode)) {
            return 1;
        }
        printf("Грешка: %s съществува, но не е директория.\n", paths->directory);
        return 0;
    }
    if (mkdir(paths->directory, 0755) != 0 && errno != EEXIST) {
        printf("Грешка: директорията %s не може да бъде създадена (%s).\n",
               paths->directory, strerror(errno));
        return 0;
    }
    printf("Създадена е директория за данни: %s\n", paths->directory);
    return 1;
}


static int parseSensor(char *fields[], int fieldCount, Sensor *sensor)
{
    if (fieldCount != 7) {
        return 0;
    }
    if (!parseIntField(fields[0], &sensor->id) ||
        sensor->id < MIN_SENSOR_ID || sensor->id > MAX_SENSOR_ID ||
        !parseSensorTypeCode(fields[1], &sensor->type) ||
        fields[2][0] == '\0' ||
        !parseDoubleField(fields[3], &sensor->minLimit) ||
        !parseDoubleField(fields[4], &sensor->maxLimit) ||
        !parseDoubleField(fields[5], &sensor->currentValue) ||
        !parseIntField(fields[6], &sensor->hasMeasurement) ||
        (sensor->hasMeasurement != 0 && sensor->hasMeasurement != 1) ||
        !validateLimits(sensor->type, sensor->minLimit, sensor->maxLimit, NULL)) {
        return 0;
    }

    strncpy(sensor->name, fields[2], SENSOR_NAME_SIZE - 1);
    sensor->name[SENSOR_NAME_SIZE - 1] = '\0';
    return 1;
}

int loadSensors(SensorList *list, const char *path)
{
    char line[LINE_BUFFER_SIZE];
    int status = 0;
    int lineNumber = 0;
    int loaded = 0;
    int skipped = 0;
    FILE *file = openForReading(path, &status);

    if (file == NULL) {
        return status;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        char *fields[MAX_FIELDS];
        int fieldCount;
        Sensor sensor;

        lineNumber++;
        stripLineEnd(line);
        if (line[0] == '\0' || (lineNumber == 1 && isHeaderLine(line))) {
            continue;
        }

        fieldCount = splitFields(line, fields, MAX_FIELDS);
        if (!parseSensor(fields, fieldCount, &sensor) || findSensorById(list, sensor.id) >= 0) {
            skipped++;
            continue;
        }
        if (list->count >= MAX_SENSORS) {
            printf("Внимание: достигнат е максималният брой сензори (%d) при зареждане.\n",
                   MAX_SENSORS);
            break;
        }
        list->items[list->count++] = sensor;
        loaded++;
    }

    fclose(file);
    reportSkipped(skipped, path);
    return loaded;
}

int saveSensors(const SensorList *list, const char *path)
{
    char temporaryPath[PATH_SIZE + 8];
    FILE *file = openTemporary(path, temporaryPath, sizeof temporaryPath);
    int i;

    if (file == NULL) {
        return 0;
    }

    fprintf(file, "%s\n", SENSORS_HEADER);
    for (i = 0; i < list->count; i++) {
        const Sensor *sensor = &list->items[i];
        fprintf(file, "%d;%s;%s;%.2f;%.2f;%.2f;%d\n",
                sensor->id, sensorTypeCode(sensor->type), sensor->name,
                sensor->minLimit, sensor->maxLimit, sensor->currentValue,
                sensor->hasMeasurement);
    }
    return commitTemporary(file, temporaryPath, path);
}


static int parseMeasurement(char *fields[], int fieldCount, Measurement *measurement)
{
    return fieldCount == 6 &&
           parseIntField(fields[0], &measurement->measurementId) &&
           measurement->measurementId > 0 &&
           parseIntField(fields[1], &measurement->sensorId) &&
           parseSensorTypeCode(fields[2], &measurement->type) &&
           parseDoubleField(fields[3], &measurement->value) &&
           parseTimestampField(fields[4], measurement->timestamp) &&
           parseRangeStatusCode(fields[5], &measurement->status);
}

static void writeMeasurement(FILE *file, const Measurement *measurement)
{
    fprintf(file, "%d;%d;%s;%.2f;%s;%s\n",
            measurement->measurementId, measurement->sensorId,
            sensorTypeCode(measurement->type), measurement->value,
            measurement->timestamp, rangeStatusCode(measurement->status));
}

int loadMeasurements(MeasurementList *list, const char *path)
{
    char line[LINE_BUFFER_SIZE];
    int status = 0;
    int lineNumber = 0;
    int loaded = 0;
    int skipped = 0;
    FILE *file = openForReading(path, &status);

    if (file == NULL) {
        return status;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        char *fields[MAX_FIELDS];
        int fieldCount;
        Measurement measurement;

        lineNumber++;
        stripLineEnd(line);
        if (line[0] == '\0' || (lineNumber == 1 && isHeaderLine(line))) {
            continue;
        }

        fieldCount = splitFields(line, fields, MAX_FIELDS);
        if (!parseMeasurement(fields, fieldCount, &measurement)) {
            skipped++;
            continue;
        }
        if (!addMeasurement(list, &measurement)) {
            printf("Внимание: достигнат е максималният брой измервания (%d) при зареждане.\n",
                   MAX_MEASUREMENTS);
            break;
        }
        loaded++;
    }

    fclose(file);
    reportSkipped(skipped, path);
    return loaded;
}

int saveMeasurement(const Measurement *measurement, const char *path)
{
    FILE *file = openForAppend(path, MEASUREMENTS_HEADER);

    if (file == NULL) {
        return 0;
    }
    writeMeasurement(file, measurement);
    return closeChecked(file);
}

int saveAllMeasurements(const MeasurementList *list, const char *path)
{
    char temporaryPath[PATH_SIZE + 8];
    FILE *file = openTemporary(path, temporaryPath, sizeof temporaryPath);
    int i;

    if (file == NULL) {
        return 0;
    }
    fprintf(file, "%s\n", MEASUREMENTS_HEADER);
    for (i = 0; i < list->count; i++) {
        writeMeasurement(file, &list->items[i]);
    }
    return commitTemporary(file, temporaryPath, path);
}


static int parseAlert(char *fields[], int fieldCount, Alert *alert)
{
    if (fieldCount != 8 ||
        !parseIntField(fields[0], &alert->measurementId) ||
        !parseIntField(fields[1], &alert->sensorId) ||
        !parseSensorTypeCode(fields[2], &alert->type) ||
        !parseDoubleField(fields[3], &alert->measuredValue) ||
        !parseDoubleField(fields[4], &alert->minLimit) ||
        !parseDoubleField(fields[5], &alert->maxLimit) ||
        !parseTimestampField(fields[6], alert->timestamp) ||
        !parseRangeStatusCode(fields[7], &alert->reason) ||
        alert->reason == RANGE_NORMAL) {
        return 0;
    }
    buildAlertMessage(alert);
    return 1;
}

static void writeAlert(FILE *file, const Alert *alert)
{
    fprintf(file, "%d;%d;%s;%.2f;%.2f;%.2f;%s;%s\n",
            alert->measurementId, alert->sensorId, sensorTypeCode(alert->type),
            alert->measuredValue, alert->minLimit, alert->maxLimit,
            alert->timestamp, rangeStatusCode(alert->reason));
}

int loadAlerts(AlertList *list, const char *path)
{
    char line[LINE_BUFFER_SIZE];
    int status = 0;
    int lineNumber = 0;
    int loaded = 0;
    int skipped = 0;
    FILE *file = openForReading(path, &status);

    if (file == NULL) {
        return status;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        char *fields[MAX_FIELDS];
        int fieldCount;
        Alert alert;

        lineNumber++;
        stripLineEnd(line);
        if (line[0] == '\0' || (lineNumber == 1 && isHeaderLine(line))) {
            continue;
        }

        fieldCount = splitFields(line, fields, MAX_FIELDS);
        if (!parseAlert(fields, fieldCount, &alert)) {
            skipped++;
            continue;
        }
        if (!addAlert(list, &alert)) {
            printf("Внимание: достигнат е максималният брой предупреждения (%d) при зареждане.\n",
                   MAX_ALERTS);
            break;
        }
        loaded++;
    }

    fclose(file);
    reportSkipped(skipped, path);
    return loaded;
}

int saveAlert(const Alert *alert, const char *path)
{
    FILE *file = openForAppend(path, ALERTS_HEADER);

    if (file == NULL) {
        return 0;
    }
    writeAlert(file, alert);
    return closeChecked(file);
}

int saveAllAlerts(const AlertList *list, const char *path)
{
    char temporaryPath[PATH_SIZE + 8];
    FILE *file = openTemporary(path, temporaryPath, sizeof temporaryPath);
    int i;

    if (file == NULL) {
        return 0;
    }
    fprintf(file, "%s\n", ALERTS_HEADER);
    for (i = 0; i < list->count; i++) {
        writeAlert(file, &list->items[i]);
    }
    return commitTemporary(file, temporaryPath, path);
}

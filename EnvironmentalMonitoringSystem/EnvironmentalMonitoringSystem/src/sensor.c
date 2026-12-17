
#include "sensor.h"
#include "console.h"

#include <stdio.h>
#include <string.h>


static const SensorTypeInfo SENSOR_TYPE_INFO[SENSOR_TYPE_COUNT] = {
    { "Температура",         "°C",  "TEMPERATURE", -50.0,   60.0,  15.0,   30.0 },
    { "Влажност",            "%",   "HUMIDITY",      0.0,  100.0,  30.0,   70.0 },
    { "Атмосферно налягане", "hPa", "PRESSURE",    870.0, 1085.0, 980.0, 1040.0 }
};

int isValidSensorType(int type)
{
    return type >= 0 && type < SENSOR_TYPE_COUNT;
}

const SensorTypeInfo *getSensorTypeInfo(SensorType type)
{
    if (!isValidSensorType((int)type)) {
        return &SENSOR_TYPE_INFO[0];
    }
    return &SENSOR_TYPE_INFO[type];
}

const char *sensorTypeName(SensorType type)
{
    return getSensorTypeInfo(type)->name;
}

const char *sensorTypeUnit(SensorType type)
{
    return getSensorTypeInfo(type)->unit;
}

const char *sensorTypeCode(SensorType type)
{
    return getSensorTypeInfo(type)->code;
}

int parseSensorTypeCode(const char *code, SensorType *type)
{
    int i;

    for (i = 0; i < SENSOR_TYPE_COUNT; i++) {
        if (strcmp(code, SENSOR_TYPE_INFO[i].code) == 0) {
            *type = (SensorType)i;
            return 1;
        }
    }
    return 0;
}

int findSensorById(const SensorList *list, int id)
{
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->items[i].id == id) {
            return i;
        }
    }
    return -1;
}

int validateLimits(SensorType type, double minLimit, double maxLimit, const char **errorMessage)
{
    const SensorTypeInfo *info = getSensorTypeInfo(type);

    if (minLimit >= maxLimit) {
        if (errorMessage != NULL) {
            *errorMessage = "минималната граница трябва да бъде по-малка от максималната";
        }
        return 0;
    }
    if (minLimit < info->physicalMin || maxLimit > info->physicalMax) {
        if (errorMessage != NULL) {
            *errorMessage = "границите са извън възможния диапазон за този тип сензор";
        }
        return 0;
    }
    return 1;
}

SensorResult registerSensor(SensorList *list, const Sensor *sensor)
{
    if (list->count >= MAX_SENSORS) {
        return SENSOR_ERROR_FULL;
    }
    if (sensor->id < MIN_SENSOR_ID || sensor->id > MAX_SENSOR_ID) {
        return SENSOR_ERROR_INVALID_ID;
    }
    if (findSensorById(list, sensor->id) >= 0) {
        return SENSOR_ERROR_DUPLICATE;
    }
    if (!isValidSensorType((int)sensor->type)) {
        return SENSOR_ERROR_INVALID_TYPE;
    }
    if (sensor->name[0] == '\0') {
        return SENSOR_ERROR_INVALID_NAME;
    }
    if (!validateLimits(sensor->type, sensor->minLimit, sensor->maxLimit, NULL)) {
        return SENSOR_ERROR_INVALID_LIMITS;
    }

    list->items[list->count] = *sensor;
    list->count++;
    return SENSOR_OK;
}

SensorResult setSensorLimits(Sensor *sensor, double minLimit, double maxLimit)
{
    if (!validateLimits(sensor->type, minLimit, maxLimit, NULL)) {
        return SENSOR_ERROR_INVALID_LIMITS;
    }
    sensor->minLimit = minLimit;
    sensor->maxLimit = maxLimit;
    return SENSOR_OK;
}

const char *sensorResultMessage(SensorResult result)
{
    switch (result) {
    case SENSOR_OK:
        return "операцията е успешна";
    case SENSOR_ERROR_FULL:
        return "достигнат е максималният брой сензори";
    case SENSOR_ERROR_DUPLICATE:
        return "вече съществува сензор с този идентификатор";
    case SENSOR_ERROR_INVALID_ID:
        return "невалиден идентификатор";
    case SENSOR_ERROR_INVALID_TYPE:
        return "невалиден тип на сензора";
    case SENSOR_ERROR_INVALID_NAME:
        return "името не може да бъде празно";
    case SENSOR_ERROR_INVALID_LIMITS:
        return "невалидни допустими граници";
    }
    return "неизвестна грешка";
}

void sanitizeSensorName(char *name)
{
    
    for (; *name != '\0'; name++) {
        if (*name == ';') {
            *name = ',';
        } else if ((unsigned char)*name < 0x20) {
            *name = ' ';
        }
    }
}

void formatValue(char *buffer, int size, double value, SensorType type)
{
    snprintf(buffer, (size_t)size, "%.1f %s", value, sensorTypeUnit(type));
}

void displaySensorTableHeader(void)
{
    printPadded("ID", 7);
    printPadded("Тип", 21);
    printPadded("Име", 26);
    printPadded("Текуща стойност", 17);
    printf("Допустими граници\n");
    printSeparator('-', 96);
}

void displaySensorRow(const Sensor *sensor)
{
    char idText[16];
    char valueText[32];
    char limitsText[48];

    snprintf(idText, sizeof idText, "%d", sensor->id);
    if (sensor->hasMeasurement) {
        formatValue(valueText, (int)sizeof valueText, sensor->currentValue, sensor->type);
    } else {
        snprintf(valueText, sizeof valueText, "няма измерване");
    }
    snprintf(limitsText, sizeof limitsText, "%.1f – %.1f %s",
             sensor->minLimit, sensor->maxLimit, sensorTypeUnit(sensor->type));

    printPadded(idText, 7);
    printPadded(sensorTypeName(sensor->type), 21);
    printPadded(sensor->name, 26);
    printPadded(valueText, 17);
    printf("%s\n", limitsText);
}

void displaySensors(const SensorList *list)
{
    int i;

    if (list->count == 0) {
        printf("Няма регистрирани сензори.\n");
        return;
    }

    printf("\nРегистрирани сензори: %d (максимум %d)\n\n", list->count, MAX_SENSORS);
    displaySensorTableHeader();
    for (i = 0; i < list->count; i++) {
        displaySensorRow(&list->items[i]);
    }
}

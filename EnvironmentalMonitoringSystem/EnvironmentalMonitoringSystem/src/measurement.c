
#define _POSIX_C_SOURCE 200809L

#include "measurement.h"
#include "console.h"
#include "storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MIN_OUT_OF_RANGE_STEP 0.1   

void getCurrentTimestamp(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm localTime;

    if (now == (time_t)-1 || localtime_r(&now, &localTime) == NULL ||
        strftime(buffer, size, "%Y-%m-%d %H:%M:%S", &localTime) == 0) {
        snprintf(buffer, size, "0000-00-00 00:00:00");
    }
}

RangeStatus checkMeasurementLimits(const Sensor *sensor, double value)
{
    if (value < sensor->minLimit) {
        return RANGE_BELOW_MIN;
    }
    if (value > sensor->maxLimit) {
        return RANGE_ABOVE_MAX;
    }
    return RANGE_NORMAL;
}

const char *rangeStatusText(RangeStatus status)
{
    switch (status) {
    case RANGE_BELOW_MIN:
        return "под минималната граница";
    case RANGE_ABOVE_MAX:
        return "над максималната граница";
    case RANGE_NORMAL:
        break;
    }
    return "нормално";
}

const char *rangeStatusCode(RangeStatus status)
{
    switch (status) {
    case RANGE_BELOW_MIN:
        return "BELOW_MIN";
    case RANGE_ABOVE_MAX:
        return "ABOVE_MAX";
    case RANGE_NORMAL:
        break;
    }
    return "NORMAL";
}

int parseRangeStatusCode(const char *code, RangeStatus *status)
{
    if (strcmp(code, "NORMAL") == 0) {
        *status = RANGE_NORMAL;
    } else if (strcmp(code, "BELOW_MIN") == 0) {
        *status = RANGE_BELOW_MIN;
    } else if (strcmp(code, "ABOVE_MAX") == 0) {
        *status = RANGE_ABOVE_MAX;
    } else {
        return 0;
    }
    return 1;
}

static double randomInRange(double low, double high)
{
    double fraction = (double)rand() / (double)RAND_MAX;
    return low + (high - low) * fraction;
}

static double roundToTenth(double value)
{
    long scaled = (long)(value * 10.0 + (value >= 0.0 ? 0.5 : -0.5));
    return (double)scaled / 10.0;
}

int generateSimulatedValue(const Sensor *sensor, GenerationMode mode, double *value)
{
    const SensorTypeInfo *info = getSensorTypeInfo(sensor->type);
    double minLimit = sensor->minLimit;
    double maxLimit = sensor->maxLimit;
    double margin = (maxLimit - minLimit) * 0.5;
    double result;

    if (margin < 1.0) {
        margin = 1.0;
    }

    if (mode == GENERATE_RANDOM) {
        mode = (rand() % 100 < OUT_OF_RANGE_PERCENT) ? GENERATE_OUT_OF_RANGE : GENERATE_NORMAL;
        
        if (mode == GENERATE_OUT_OF_RANGE &&
            minLimit - info->physicalMin < 2 * MIN_OUT_OF_RANGE_STEP &&
            info->physicalMax - maxLimit < 2 * MIN_OUT_OF_RANGE_STEP) {
            mode = GENERATE_NORMAL;
        }
    }

    if (mode == GENERATE_NORMAL) {
        result = roundToTenth(randomInRange(minLimit, maxLimit));
        
        if (result < minLimit) {
            result = minLimit;
        }
        if (result > maxLimit) {
            result = maxLimit;
        }
    } else {
        int canBeBelow = (minLimit - info->physicalMin) >= 2 * MIN_OUT_OF_RANGE_STEP;
        int canBeAbove = (info->physicalMax - maxLimit) >= 2 * MIN_OUT_OF_RANGE_STEP;
        int goBelow;

        if (!canBeBelow && !canBeAbove) {
            return 0;
        }
        goBelow = canBeBelow && (!canBeAbove || rand() % 2 == 0);

        if (goBelow) {
            double high = minLimit - MIN_OUT_OF_RANGE_STEP;
            double low = minLimit - margin;
            if (low < info->physicalMin) {
                low = info->physicalMin;
            }
            if (low > high) {
                low = high;
            }
            result = roundToTenth(randomInRange(low, high));
            if (result >= minLimit) {
                result = high;
            }
        } else {
            double low = maxLimit + MIN_OUT_OF_RANGE_STEP;
            double high = maxLimit + margin;
            if (high > info->physicalMax) {
                high = info->physicalMax;
            }
            if (high < low) {
                high = low;
            }
            result = roundToTenth(randomInRange(low, high));
            if (result <= maxLimit) {
                result = low;
            }
        }
    }

    *value = result;
    return 1;
}

int addMeasurement(MeasurementList *list, const Measurement *measurement)
{
    if (list->count >= MAX_MEASUREMENTS) {
        return 0;
    }
    list->items[list->count++] = *measurement;
    if (measurement->measurementId >= list->nextId) {
        list->nextId = measurement->measurementId + 1;
    }
    return 1;
}

int addAlert(AlertList *list, const Alert *alert)
{
    if (list->count >= MAX_ALERTS) {
        return 0;
    }
    list->items[list->count++] = *alert;
    return 1;
}

void buildAlertMessage(Alert *alert)
{
    const char *unit = sensorTypeUnit(alert->type);

    snprintf(alert->message, sizeof alert->message,
             "Сензор %d (%s): %.1f %s е %s (граници %.1f – %.1f %s)",
             alert->sensorId, sensorTypeName(alert->type), alert->measuredValue, unit,
             rangeStatusText(alert->reason), alert->minLimit, alert->maxLimit, unit);
}

void createAlert(Alert *alert, const Measurement *measurement, const Sensor *sensor)
{
    alert->measurementId = measurement->measurementId;
    alert->sensorId = measurement->sensorId;
    alert->type = measurement->type;
    alert->measuredValue = measurement->value;
    alert->minLimit = sensor->minLimit;
    alert->maxLimit = sensor->maxLimit;
    strcpy(alert->timestamp, measurement->timestamp);
    alert->reason = measurement->status;
    buildAlertMessage(alert);
}

int generateMeasurement(Sensor *sensor, MeasurementList *measurements, AlertList *alerts,
                        const StoragePaths *paths, GenerationMode mode)
{
    Measurement measurement;
    char valueText[32];

    if (measurements->count >= MAX_MEASUREMENTS) {
        printf("Грешка: достигнат е максималният брой измервания (%d).\n", MAX_MEASUREMENTS);
        return -1;
    }
    if (!generateSimulatedValue(sensor, mode, &measurement.value)) {
        printf("Грешка: за сензор %d не може да се генерира стойност извън границите, "
               "защото границите съвпадат с възможния диапазон.\n", sensor->id);
        return -1;
    }

    measurement.measurementId = measurements->nextId;
    measurement.sensorId = sensor->id;
    measurement.type = sensor->type;
    getCurrentTimestamp(measurement.timestamp, sizeof measurement.timestamp);
    measurement.status = checkMeasurementLimits(sensor, measurement.value);

    addMeasurement(measurements, &measurement);
    sensor->currentValue = measurement.value;
    sensor->hasMeasurement = 1;

    if (!saveMeasurement(&measurement, paths->measurementsFile)) {
        printf("Внимание: измерването не можа да бъде записано във файла %s.\n",
               paths->measurementsFile);
    }

    formatValue(valueText, (int)sizeof valueText, measurement.value, sensor->type);
    printf("Измерване №%d | сензор %d (%s) | %s | %s | %s\n",
           measurement.measurementId, sensor->id, sensorTypeName(sensor->type),
           valueText, measurement.timestamp, rangeStatusText(measurement.status));

    if (measurement.status != RANGE_NORMAL) {
        Alert alert;

        createAlert(&alert, &measurement, sensor);
        if (!addAlert(alerts, &alert)) {
            printf("Внимание: достигнат е максималният брой предупреждения (%d).\n", MAX_ALERTS);
        } else if (!saveAlert(&alert, paths->alertsFile)) {
            printf("Внимание: предупреждението не можа да бъде записано във файла %s.\n",
                   paths->alertsFile);
        }
        printf("  >>> ПРЕДУПРЕЖДЕНИЕ: %s\n", alert.message);
    }

    return (int)measurement.status;
}

void generateMeasurementsForAllSensors(SensorList *sensors, MeasurementList *measurements,
                                       AlertList *alerts, const StoragePaths *paths)
{
    int i;
    int generated = 0;
    int outOfRange = 0;

    if (sensors->count == 0) {
        printf("Няма регистрирани сензори.\n");
        return;
    }

    for (i = 0; i < sensors->count; i++) {
        int status = generateMeasurement(&sensors->items[i], measurements, alerts,
                                         paths, GENERATE_RANDOM);
        if (status < 0) {
            if (measurements->count >= MAX_MEASUREMENTS) {
                break;
            }
            continue;
        }
        generated++;
        if (status != RANGE_NORMAL) {
            outOfRange++;
        }
    }

    printf("\nГенерирани измервания: %d, от тях извън границите: %d.\n", generated, outOfRange);
}

static void sortMeasurementsChronologically(const Measurement **items, int count)
{
    int i;

    for (i = 1; i < count; i++) {
        const Measurement *current = items[i];
        int j = i - 1;

        while (j >= 0) {
            int compare = strcmp(items[j]->timestamp, current->timestamp);
            if (compare < 0 || (compare == 0 && items[j]->measurementId <= current->measurementId)) {
                break;
            }
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = current;
    }
}

void displayMeasurementHistory(const MeasurementList *list, const Sensor *sensor)
{
    static const Measurement *history[MAX_MEASUREMENTS];
    int count = 0;
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->items[i].sensorId == sensor->id) {
            history[count++] = &list->items[i];
        }
    }

    printf("\nИстория на измерванията за сензор %d – %s (%s)\n",
           sensor->id, sensor->name, sensorTypeName(sensor->type));
    printf("Текущи допустими граници: %.1f – %.1f %s\n\n",
           sensor->minLimit, sensor->maxLimit, sensorTypeUnit(sensor->type));

    if (count == 0) {
        printf("Няма регистрирани измервания за този сензор.\n");
        return;
    }

    sortMeasurementsChronologically(history, count);

    printPadded("№", 8);
    printPadded("Дата и час", 21);
    printPadded("Стойност", 14);
    printPadded("Параметър", 21);
    printf("Статус\n");
    printSeparator('-', 92);

    for (i = 0; i < count; i++) {
        char idText[16];
        char valueText[32];

        snprintf(idText, sizeof idText, "%d", history[i]->measurementId);
        formatValue(valueText, (int)sizeof valueText, history[i]->value, history[i]->type);
        printPadded(idText, 8);
        printPadded(history[i]->timestamp, 21);
        printPadded(valueText, 14);
        printPadded(sensorTypeName(history[i]->type), 21);
        printf("%s\n", history[i]->status == RANGE_NORMAL
                           ? "нормално"
                           : rangeStatusText(history[i]->status));
    }
    printf("\nОбщо измервания: %d\n", count);
}

void displayAlerts(const AlertList *list)
{
    int i;
    int belowCount = 0;

    if (list->count == 0) {
        printf("Няма регистрирани измервания извън допустимите граници.\n");
        return;
    }

    printf("\nПредупреждения за измервания извън допустимите граници: %d\n", list->count);
    printSeparator('=', 92);

    for (i = 0; i < list->count; i++) {
        const Alert *alert = &list->items[i];
        const char *unit = sensorTypeUnit(alert->type);

        if (alert->reason == RANGE_BELOW_MIN) {
            belowCount++;
        }
        printf("[%s] Измерване №%d\n", alert->timestamp, alert->measurementId);
        printf("  Сензор: %d (%s)\n", alert->sensorId, sensorTypeName(alert->type));
        printf("  Стойност: %.1f %s | Граници: %.1f – %.1f %s\n",
               alert->measuredValue, unit, alert->minLimit, alert->maxLimit, unit);
        printf("  Причина: стойността е %s\n", rangeStatusText(alert->reason));
        printSeparator('-', 92);
    }

    printf("Под минималната граница: %d | Над максималната граница: %d\n",
           belowCount, list->count - belowCount);
}

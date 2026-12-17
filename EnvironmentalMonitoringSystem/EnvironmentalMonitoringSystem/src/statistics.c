
#include "statistics.h"

#include <stdio.h>
#include <string.h>

int calculateStatistics(const MeasurementList *list, int sensorId, Statistics *statistics)
{
    double sum = 0.0;
    int i;

    memset(statistics, 0, sizeof *statistics);

    for (i = 0; i < list->count; i++) {
        const Measurement *measurement = &list->items[i];

        if (measurement->sensorId != sensorId) {
            continue;
        }

        if (statistics->count == 0) {
            statistics->minValue = measurement->value;
            statistics->maxValue = measurement->value;
            strcpy(statistics->firstTimestamp, measurement->timestamp);
            strcpy(statistics->lastTimestamp, measurement->timestamp);
        } else {
            if (measurement->value < statistics->minValue) {
                statistics->minValue = measurement->value;
            }
            if (measurement->value > statistics->maxValue) {
                statistics->maxValue = measurement->value;
            }
            if (strcmp(measurement->timestamp, statistics->firstTimestamp) < 0) {
                strcpy(statistics->firstTimestamp, measurement->timestamp);
            }
            if (strcmp(measurement->timestamp, statistics->lastTimestamp) > 0) {
                strcpy(statistics->lastTimestamp, measurement->timestamp);
            }
        }

        sum += measurement->value;
        statistics->count++;
        if (measurement->status != RANGE_NORMAL) {
            statistics->outOfRangeCount++;
        }
    }

    if (statistics->count > 0) {
        statistics->averageValue = sum / statistics->count;
    }
    return statistics->count;
}

void displayStatistics(const Sensor *sensor, const Statistics *statistics)
{
    const char *unit = sensorTypeUnit(sensor->type);

    printf("\nСтатистика за сензор %d – %s (%s)\n", sensor->id, sensor->name,
           sensorTypeName(sensor->type));
    printf("========================================\n");

    if (statistics->count == 0) {
        printf("Няма измервания за този сензор – статистиката не може да бъде изчислена.\n");
        return;
    }

    printf("Брой измервания:        %d\n", statistics->count);
    printf("Период:                 %s – %s\n", statistics->firstTimestamp,
           statistics->lastTimestamp);
    printf("Минимална стойност:     %.2f %s\n", statistics->minValue, unit);
    printf("Максимална стойност:    %.2f %s\n", statistics->maxValue, unit);
    printf("Средна стойност:        %.2f %s\n", statistics->averageValue, unit);
    printf("Извън границите:        %d (%.1f %%)\n", statistics->outOfRangeCount,
           100.0 * statistics->outOfRangeCount / statistics->count);
}


#include "sorting.h"

typedef int (*SensorCompare)(const Sensor *a, const Sensor *b, SortOrder order);

static void insertionSort(Sensor *items, int count, SensorCompare compare, SortOrder order)
{
    int i;

    for (i = 1; i < count; i++) {
        Sensor current = items[i];
        int j = i - 1;

        while (j >= 0 && compare(&items[j], &current, order) > 0) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = current;
    }
}

static int compareById(const Sensor *a, const Sensor *b, SortOrder order)
{
    int result = (a->id > b->id) - (a->id < b->id);
    return order == SORT_ASCENDING ? result : -result;
}

static int compareByCurrentValue(const Sensor *a, const Sensor *b, SortOrder order)
{
    int result;

    
    if (!a->hasMeasurement || !b->hasMeasurement) {
        if (a->hasMeasurement == b->hasMeasurement) {
            return compareById(a, b, SORT_ASCENDING);
        }
        return a->hasMeasurement ? -1 : 1;
    }

    result = (a->currentValue > b->currentValue) - (a->currentValue < b->currentValue);
    if (order == SORT_DESCENDING) {
        result = -result;
    }
    
    return result != 0 ? result : compareById(a, b, SORT_ASCENDING);
}

void sortSensorsById(SensorList *list)
{
    insertionSort(list->items, list->count, compareById, SORT_ASCENDING);
}

void sortSensorsByCurrentValue(SensorList *list, SortOrder order)
{
    insertionSort(list->items, list->count, compareByCurrentValue, order);
}

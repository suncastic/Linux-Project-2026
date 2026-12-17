
#ifndef SORTING_H
#define SORTING_H

#include "sensor.h"

typedef enum {
    SORT_ASCENDING,
    SORT_DESCENDING
} SortOrder;


void sortSensorsById(SensorList *list);


void sortSensorsByCurrentValue(SensorList *list, SortOrder order);

#endif 

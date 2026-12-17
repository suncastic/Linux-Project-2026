
#ifndef STATISTICS_H
#define STATISTICS_H

#include "measurement.h"
#include "sensor.h"

typedef struct {
    int count;              
    int outOfRangeCount;    
    double minValue;
    double maxValue;
    double averageValue;
    char firstTimestamp[TIMESTAMP_SIZE];
    char lastTimestamp[TIMESTAMP_SIZE];
} Statistics;


int calculateStatistics(const MeasurementList *list, int sensorId, Statistics *statistics);

void displayStatistics(const Sensor *sensor, const Statistics *statistics);

#endif 

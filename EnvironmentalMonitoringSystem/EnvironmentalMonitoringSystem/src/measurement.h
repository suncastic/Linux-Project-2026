
#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include <stddef.h>

#include "sensor.h"

#define MAX_MEASUREMENTS 10000
#define MAX_ALERTS 10000
#define TIMESTAMP_SIZE 20        
#define ALERT_MESSAGE_SIZE 256
#define OUT_OF_RANGE_PERCENT 20  

typedef enum {
    RANGE_NORMAL = 0,
    RANGE_BELOW_MIN = 1,
    RANGE_ABOVE_MAX = 2
} RangeStatus;

typedef enum {
    GENERATE_RANDOM = 1,        
    GENERATE_NORMAL = 2,        
    GENERATE_OUT_OF_RANGE = 3   
} GenerationMode;


typedef struct {
    int measurementId;
    int sensorId;
    SensorType type;
    double value;
    char timestamp[TIMESTAMP_SIZE];
    RangeStatus status;          
} Measurement;


typedef struct {
    int measurementId;
    int sensorId;
    SensorType type;
    double measuredValue;
    double minLimit;
    double maxLimit;
    char timestamp[TIMESTAMP_SIZE];
    RangeStatus reason;
    char message[ALERT_MESSAGE_SIZE];
} Alert;

typedef struct {
    Measurement items[MAX_MEASUREMENTS];
    int count;
    int nextId;                
} MeasurementList;

typedef struct {
    Alert items[MAX_ALERTS];
    int count;
} AlertList;


struct StoragePaths;

void getCurrentTimestamp(char *buffer, size_t size);

RangeStatus checkMeasurementLimits(const Sensor *sensor, double value);
const char *rangeStatusText(RangeStatus status);
const char *rangeStatusCode(RangeStatus status);
int parseRangeStatusCode(const char *code, RangeStatus *status);

int generateSimulatedValue(const Sensor *sensor, GenerationMode mode, double *value);

int addMeasurement(MeasurementList *list, const Measurement *measurement);
int addAlert(AlertList *list, const Alert *alert);
void createAlert(Alert *alert, const Measurement *measurement, const Sensor *sensor);
void buildAlertMessage(Alert *alert);


int generateMeasurement(Sensor *sensor, MeasurementList *measurements, AlertList *alerts,
                        const struct StoragePaths *paths, GenerationMode mode);


void generateMeasurementsForAllSensors(SensorList *sensors, MeasurementList *measurements,
                                       AlertList *alerts, const struct StoragePaths *paths);

void displayMeasurementHistory(const MeasurementList *list, const Sensor *sensor);
void displayAlerts(const AlertList *list);

#endif 

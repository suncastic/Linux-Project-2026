
#ifndef STORAGE_H
#define STORAGE_H

#include "measurement.h"
#include "sensor.h"

#define PATH_SIZE 512

typedef struct StoragePaths {
    char directory[PATH_SIZE];
    char sensorsFile[PATH_SIZE];
    char measurementsFile[PATH_SIZE];
    char alertsFile[PATH_SIZE];
} StoragePaths;

int initStoragePaths(StoragePaths *paths, const char *directory);


int ensureDataDirectory(const StoragePaths *paths);


int loadSensors(SensorList *list, const char *path);
int loadMeasurements(MeasurementList *list, const char *path);
int loadAlerts(AlertList *list, const char *path);


int saveSensors(const SensorList *list, const char *path);
int saveMeasurement(const Measurement *measurement, const char *path);     
int saveAllMeasurements(const MeasurementList *list, const char *path);    
int saveAlert(const Alert *alert, const char *path);                       
int saveAllAlerts(const AlertList *list, const char *path);                

#endif 

#ifndef APP_H
#define APP_H

#include "measurement.h"
#include "sensor.h"
#include "storage.h"

typedef struct {
    SensorList sensors;
    MeasurementList measurements;
    AlertList alerts;
    StoragePaths paths;
} AppData;

int initializeApp(AppData *app, const char *dataDirectory);

int saveAllData(const AppData *app, int verbose);

void autoSaveSensors(const AppData *app);

#endif

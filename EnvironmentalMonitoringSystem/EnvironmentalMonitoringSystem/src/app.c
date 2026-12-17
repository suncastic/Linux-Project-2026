#include "app.h"

#include <stdio.h>
#include <string.h>

int initializeApp(AppData *app, const char *dataDirectory)
{
    int sensorsLoaded;
    int measurementsLoaded;
    int alertsLoaded;

    memset(app, 0, sizeof *app);
    app->measurements.nextId = 1;

    if (!initStoragePaths(&app->paths, dataDirectory)) {
        printf("Грешка: пътят до директорията с данни е твърде дълъг.\n");
        return 0;
    }
    if (!ensureDataDirectory(&app->paths)) {
        return 0;
    }

    printf("Зареждане на данните от %s ...\n", app->paths.directory);
    sensorsLoaded = loadSensors(&app->sensors, app->paths.sensorsFile);
    measurementsLoaded = loadMeasurements(&app->measurements, app->paths.measurementsFile);
    alertsLoaded = loadAlerts(&app->alerts, app->paths.alertsFile);

    printf("Заредени: %d сензора, %d измервания, %d предупреждения.\n",
           sensorsLoaded > 0 ? sensorsLoaded : 0,
           measurementsLoaded > 0 ? measurementsLoaded : 0,
           alertsLoaded > 0 ? alertsLoaded : 0);
    return 1;
}

int saveAllData(const AppData *app, int verbose)
{
    int sensorsSaved = saveSensors(&app->sensors, app->paths.sensorsFile);
    int measurementsSaved = saveAllMeasurements(&app->measurements, app->paths.measurementsFile);
    int alertsSaved = saveAllAlerts(&app->alerts, app->paths.alertsFile);

    if (!sensorsSaved) {
        printf("Грешка при записване на %s.\n", app->paths.sensorsFile);
    }
    if (!measurementsSaved) {
        printf("Грешка при записване на %s.\n", app->paths.measurementsFile);
    }
    if (!alertsSaved) {
        printf("Грешка при записване на %s.\n", app->paths.alertsFile);
    }

    if (sensorsSaved && measurementsSaved && alertsSaved) {
        if (verbose) {
            printf("Данните са записани успешно:\n");
            printf("  %s (%d сензора)\n", app->paths.sensorsFile, app->sensors.count);
            printf("  %s (%d измервания)\n", app->paths.measurementsFile,
                   app->measurements.count);
            printf("  %s (%d предупреждения)\n", app->paths.alertsFile, app->alerts.count);
        }
        return 1;
    }
    return 0;
}

void autoSaveSensors(const AppData *app)
{
    if (!saveSensors(&app->sensors, app->paths.sensorsFile)) {
        printf("Внимание: промените не можаха да бъдат записани във файла %s.\n",
               app->paths.sensorsFile);
    }
}

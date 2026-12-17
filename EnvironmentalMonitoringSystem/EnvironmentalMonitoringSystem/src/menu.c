#include "menu.h"
#include "console.h"
#include "measurement.h"
#include "sorting.h"
#include "statistics.h"

#include <stdio.h>
#include <string.h>

typedef enum {
    MENU_EXIT = 0,
    MENU_REGISTER_SENSOR,
    MENU_DISPLAY_SENSORS,
    MENU_SET_LIMITS,
    MENU_GENERATE_ONE,
    MENU_GENERATE_ALL,
    MENU_HISTORY,
    MENU_STATISTICS,
    MENU_ALERTS,
    MENU_SORT_BY_ID,
    MENU_SORT_BY_VALUE,
    MENU_SAVE,
    MENU_HELP,
    MENU_OPTION_COUNT
} MenuOption;

void displayMenu(void)
{
    printf("\n========================================\n");
    printf(" СИСТЕМА ЗА МОНИТОРИНГ НА ОКОЛНАТА СРЕДА\n");
    printf("========================================\n");
    printf(" 1. Регистриране на нов сензор\n");
    printf(" 2. Извеждане на всички сензори\n");
    printf(" 3. Задаване/промяна на допустимите граници\n");
    printf(" 4. Генериране на измерване за избран сензор\n");
    printf(" 5. Генериране на измервания за всички сензори\n");
    printf(" 6. История на измерванията за избран сензор\n");
    printf(" 7. Статистика за избран сензор\n");
    printf(" 8. Извеждане на предупреждения\n");
    printf(" 9. Сортиране на сензорите по идентификатор\n");
    printf("10. Сортиране на сензорите по текуща измерена стойност\n");
    printf("11. Запазване на данните\n");
    printf("12. Помощ (Help)\n");
    printf(" 0. Изход\n");
    printf("========================================\n");
}

void displayHelp(void)
{
    printf("\n================ ПОМОЩ ================\n");
    printf("\nКАКВО ПРАВИ ПРОГРАМАТА\n");
    printf("  Следи температура, влажност и атмосферно налягане чрез симулирани\n");
    printf("  (случайно генерирани) измервания от сензори.\n");

    printf("\n1. РЕГИСТРИРАНЕ НА СЕНЗОР (опция 1)\n");
    printf("  Въведете уникален идентификатор (1–99999), изберете тип\n");
    printf("  (1 – температура, 2 – влажност, 3 – налягане) и име.\n");
    printf("  Можете да приемете стандартните граници или да въведете свои.\n");
    printf("  Два сензора не могат да имат един и същ идентификатор.\n");

    printf("\n2. ДОПУСТИМИ ГРАНИЦИ (опция 3)\n");
    printf("  Въведете идентификатора на сензора, после минимална и максимална\n");
    printf("  стойност. Минималната трябва да е по-малка от максималната.\n");
    printf("  Новите граници важат за всички следващи измервания.\n");
    printf("  Възможни диапазони: температура -50…60 °C, влажност 0…100 %%,\n");
    printf("  налягане 870…1085 hPa. Може да въвеждате и десетична запетая (23,5).\n");

    printf("\n3. ГЕНЕРИРАНЕ НА ИЗМЕРВАНИЯ (опции 4 и 5)\n");
    printf("  Опция 4 – за един сензор, с избор на режим:\n");
    printf("    случаен (около %d %% от стойностите са извън границите),\n", OUT_OF_RANGE_PERCENT);
    printf("    само нормална стойност или само стойност извън границите.\n");
    printf("  Опция 5 – по едно случайно измерване за всеки сензор.\n");
    printf("  Всяко измерване се записва веднага във файла с измервания.\n");

    printf("\n4. ИСТОРИЯ (опция 6)\n");
    printf("  Показва всички измервания на избран сензор в хронологичен ред:\n");
    printf("  номер, дата и час, стойност, параметър и статус.\n");

    printf("\n5. СТАТИСТИКА (опция 7)\n");
    printf("  Минимална, максимална и средна стойност от всички измервания\n");
    printf("  на избрания сензор, с мерни единици.\n");

    printf("\n6. ПРЕДУПРЕЖДЕНИЯ (опция 8)\n");
    printf("  Всяко измерване под минималната или над максималната граница\n");
    printf("  създава предупреждение. Опция 8 показва всички предупреждения.\n");

    printf("\n7. СОРТИРАНЕ (опции 9 и 10)\n");
    printf("  По идентификатор (възходящо) или по текуща стойност (възходящо\n");
    printf("  или низходящо). Сензорите без измерване се показват накрая.\n");

    printf("\n8. ЗАПАЗВАНЕ (опция 11)\n");
    printf("  Данните се записват автоматично след всяка промяна и при изход.\n");
    printf("  Опция 11 записва повторно всички файлове: sensors.csv,\n");
    printf("  measurements.csv и alerts.csv в директорията data/.\n");

    printf("\n9. КОМПИЛИРАНЕ И СТАРТИРАНЕ ПОД LINUX\n");
    printf("  sudo apt update\n");
    printf("  sudo apt install build-essential cmake\n");
    printf("  mkdir build\n");
    printf("  cd build\n");
    printf("  cmake ..\n");
    printf("  cmake --build .\n");
    printf("  ./EnvironmentalMonitoringSystem\n");
    printf("\n  При грешно въвеждане програмата показва съобщение и иска нова стойност.\n");
    printf("  При избор на сензор въведете 0, за да се откажете.\n");
}

static int selectSensor(const AppData *app)
{
    int id;
    int index;

    if (app->sensors.count == 0) {
        printf("Няма регистрирани сензори. Първо регистрирайте сензор (опция 1).\n");
        return -1;
    }

    displaySensors(&app->sensors);
    printf("\n");
    if (!readInt("Въведете идентификатор на сензора (0 за отказ): ", 0, MAX_SENSOR_ID, &id) ||
        id == 0) {
        return -1;
    }

    index = findSensorById(&app->sensors, id);
    if (index < 0) {
        printf("Грешка: сензор с идентификатор %d не съществува.\n", id);
    }
    return index;
}

static int readLimits(SensorType type, double *minLimit, double *maxLimit)
{
    const SensorTypeInfo *info = getSensorTypeInfo(type);
    char prompt[128];

    printf("Възможен диапазон за %s: %.1f – %.1f %s\n", info->name, info->physicalMin,
           info->physicalMax, info->unit);

    for (;;) {
        const char *errorMessage = NULL;

        snprintf(prompt, sizeof prompt, "Минимална допустима стойност (%s): ", info->unit);
        if (!readDouble(prompt, info->physicalMin, info->physicalMax, minLimit)) {
            return 0;
        }
        snprintf(prompt, sizeof prompt, "Максимална допустима стойност (%s): ", info->unit);
        if (!readDouble(prompt, info->physicalMin, info->physicalMax, maxLimit)) {
            return 0;
        }
        if (validateLimits(type, *minLimit, *maxLimit, &errorMessage)) {
            return 1;
        }
        printf("Грешка: %s. Въведете границите отново.\n", errorMessage);
    }
}


static void handleRegisterSensor(AppData *app)
{
    Sensor sensor;
    int typeChoice;
    int useDefaults;
    SensorResult result;
    const SensorTypeInfo *info;

    printf("\n--- Регистриране на нов сензор ---\n");
    if (app->sensors.count >= MAX_SENSORS) {
        printf("Грешка: достигнат е максималният брой сензори (%d).\n", MAX_SENSORS);
        return;
    }

    memset(&sensor, 0, sizeof sensor);
    if (!readInt("Идентификатор (1-99999): ", MIN_SENSOR_ID, MAX_SENSOR_ID, &sensor.id)) {
        return;
    }
    if (findSensorById(&app->sensors, sensor.id) >= 0) {
        printf("Грешка: вече съществува сензор с идентификатор %d.\n", sensor.id);
        return;
    }

    printf("Тип на сензора:\n  1 - Температура (°C)\n  2 - Влажност (%%)\n"
           "  3 - Атмосферно налягане (hPa)\n");
    if (!readInt("Изберете тип (1-3): ", 1, SENSOR_TYPE_COUNT, &typeChoice)) {
        return;
    }
    sensor.type = (SensorType)(typeChoice - 1);
    info = getSensorTypeInfo(sensor.type);

    if (!readText("Име/описание: ", sensor.name, sizeof sensor.name)) {
        return;
    }
    sanitizeSensorName(sensor.name);

    printf("Стандартни граници за %s: %.1f – %.1f %s\n", info->name, info->defaultMin,
           info->defaultMax, info->unit);
    if (!readInt("Използване на стандартните граници? (1 - Да, 2 - Не): ", 1, 2, &useDefaults)) {
        return;
    }
    if (useDefaults == 1) {
        sensor.minLimit = info->defaultMin;
        sensor.maxLimit = info->defaultMax;
    } else if (!readLimits(sensor.type, &sensor.minLimit, &sensor.maxLimit)) {
        return;
    }

    result = registerSensor(&app->sensors, &sensor);
    if (result != SENSOR_OK) {
        printf("Грешка: %s.\n", sensorResultMessage(result));
        return;
    }
    autoSaveSensors(app);
    printf("Сензор %d \"%s\" (%s) е регистриран успешно.\n", sensor.id, sensor.name, info->name);
}

static void handleSetLimits(AppData *app)
{
    int index;
    Sensor *sensor;
    double minLimit;
    double maxLimit;

    printf("\n--- Задаване/промяна на допустимите граници ---\n");
    index = selectSensor(app);
    if (index < 0) {
        return;
    }
    sensor = &app->sensors.items[index];

    printf("Текущи граници на сензор %d: %.1f – %.1f %s\n", sensor->id, sensor->minLimit,
           sensor->maxLimit, sensorTypeUnit(sensor->type));
    if (!readLimits(sensor->type, &minLimit, &maxLimit)) {
        return;
    }
    if (setSensorLimits(sensor, minLimit, maxLimit) != SENSOR_OK) {
        printf("Грешка: невалидни граници.\n");
        return;
    }
    autoSaveSensors(app);
    printf("Новите граници %.1f – %.1f %s са записани.\n", sensor->minLimit, sensor->maxLimit,
           sensorTypeUnit(sensor->type));

    if (sensor->hasMeasurement) {
        printf("Текущата стойност %.1f %s спрямо новите граници е: %s.\n",
               sensor->currentValue, sensorTypeUnit(sensor->type),
               rangeStatusText(checkMeasurementLimits(sensor, sensor->currentValue)));
    }
}

static void handleGenerateOne(AppData *app)
{
    int index;
    int mode;

    printf("\n--- Генериране на измерване за избран сензор ---\n");
    index = selectSensor(app);
    if (index < 0) {
        return;
    }

    printf("Режим на генериране:\n");
    printf("  1 - Случаен (обикновено нормална стойност, понякога извън границите)\n");
    printf("  2 - Нормална стойност (в границите)\n");
    printf("  3 - Стойност извън границите (за проверка на предупрежденията)\n");
    if (!readInt("Изберете режим (1-3): ", GENERATE_RANDOM, GENERATE_OUT_OF_RANGE, &mode)) {
        return;
    }

    if (generateMeasurement(&app->sensors.items[index], &app->measurements, &app->alerts,
                            &app->paths, (GenerationMode)mode) >= 0) {
        autoSaveSensors(app);
    }
}

static void handleGenerateAll(AppData *app)
{
    printf("\n--- Генериране на измервания за всички сензори ---\n");
    generateMeasurementsForAllSensors(&app->sensors, &app->measurements, &app->alerts,
                                      &app->paths);
    if (app->sensors.count > 0) {
        autoSaveSensors(app);
    }
}

static void handleHistory(const AppData *app)
{
    int index;

    printf("\n--- История на измерванията ---\n");
    index = selectSensor(app);
    if (index >= 0) {
        displayMeasurementHistory(&app->measurements, &app->sensors.items[index]);
    }
}

static void handleStatistics(const AppData *app)
{
    int index;
    Statistics statistics;

    printf("\n--- Статистика за избран сензор ---\n");
    index = selectSensor(app);
    if (index < 0) {
        return;
    }
    calculateStatistics(&app->measurements, app->sensors.items[index].id, &statistics);
    displayStatistics(&app->sensors.items[index], &statistics);
}

static void handleSortById(AppData *app)
{
    printf("\n--- Сортиране по идентификатор (възходящо) ---\n");
    if (app->sensors.count == 0) {
        printf("Няма регистрирани сензори.\n");
        return;
    }
    sortSensorsById(&app->sensors);
    autoSaveSensors(app);
    displaySensors(&app->sensors);
}

static void handleSortByValue(AppData *app)
{
    int orderChoice;

    printf("\n--- Сортиране по текуща измерена стойност ---\n");
    if (app->sensors.count == 0) {
        printf("Няма регистрирани сензори.\n");
        return;
    }
    if (!readInt("Посока (1 - възходящо, 2 - низходящо): ", 1, 2, &orderChoice)) {
        return;
    }
    sortSensorsByCurrentValue(&app->sensors, orderChoice == 1 ? SORT_ASCENDING : SORT_DESCENDING);
    autoSaveSensors(app);
    displaySensors(&app->sensors);
    printf("\nЗабележка: стойностите на различните типове сензори са в различни мерни "
           "единици;\nсензорите без измерване са поставени в края на списъка.\n");
}


static int executeMenuOption(AppData *app, MenuOption option)
{
    switch (option) {
    case MENU_REGISTER_SENSOR:
        handleRegisterSensor(app);
        break;
    case MENU_DISPLAY_SENSORS:
        displaySensors(&app->sensors);
        break;
    case MENU_SET_LIMITS:
        handleSetLimits(app);
        break;
    case MENU_GENERATE_ONE:
        handleGenerateOne(app);
        break;
    case MENU_GENERATE_ALL:
        handleGenerateAll(app);
        break;
    case MENU_HISTORY:
        handleHistory(app);
        break;
    case MENU_STATISTICS:
        handleStatistics(app);
        break;
    case MENU_ALERTS:
        displayAlerts(&app->alerts);
        break;
    case MENU_SORT_BY_ID:
        handleSortById(app);
        break;
    case MENU_SORT_BY_VALUE:
        handleSortByValue(app);
        break;
    case MENU_SAVE:
        saveAllData(app, 1);
        break;
    case MENU_HELP:
        displayHelp();
        break;
    case MENU_EXIT:
    case MENU_OPTION_COUNT:
        return 0;
    }
    return 1;
}

void runMenu(AppData *app)
{
    int running = 1;

    while (running) {
        int choice;

        displayMenu();
        if (!readInt("Изберете опция: ", 0, MENU_OPTION_COUNT - 1, &choice)) {
            printf("Входът е затворен.\n");
            break;
        }

        running = executeMenuOption(app, (MenuOption)choice);
        if (running) {
            if (isInputClosed()) {
                break;
            }
            waitForEnter();
        }
    }

    printf("Записване на данните преди изход...\n");
    if (saveAllData(app, 0)) {
        printf("Данните са записани. Довиждане!\n");
    }
}


#ifndef SENSOR_H
#define SENSOR_H

#define MAX_SENSORS 100
#define SENSOR_NAME_SIZE 64
#define MIN_SENSOR_ID 1
#define MAX_SENSOR_ID 99999


typedef enum {
    SENSOR_TEMPERATURE,
    SENSOR_HUMIDITY,
    SENSOR_PRESSURE,
    SENSOR_TYPE_COUNT
} SensorType;


typedef struct {
    int id;                       
    char name[SENSOR_NAME_SIZE];  
    SensorType type;              
    double minLimit;              
    double maxLimit;              
    double currentValue;          
    int hasMeasurement;           
} Sensor;


typedef struct {
    Sensor items[MAX_SENSORS];
    int count;
} SensorList;


typedef struct {
    const char *name;
    const char *unit;
    const char *code;         
    double physicalMin;       
    double physicalMax;       
    double defaultMin;        
    double defaultMax;       
} SensorTypeInfo;


typedef enum {
    SENSOR_OK,
    SENSOR_ERROR_FULL,
    SENSOR_ERROR_DUPLICATE,
    SENSOR_ERROR_INVALID_ID,
    SENSOR_ERROR_INVALID_TYPE,
    SENSOR_ERROR_INVALID_NAME,
    SENSOR_ERROR_INVALID_LIMITS
} SensorResult;

int isValidSensorType(int type);
const SensorTypeInfo *getSensorTypeInfo(SensorType type);
const char *sensorTypeName(SensorType type);
const char *sensorTypeUnit(SensorType type);
const char *sensorTypeCode(SensorType type);
int parseSensorTypeCode(const char *code, SensorType *type);


int findSensorById(const SensorList *list, int id);


int validateLimits(SensorType type, double minLimit, double maxLimit, const char **errorMessage);

SensorResult registerSensor(SensorList *list, const Sensor *sensor);
SensorResult setSensorLimits(Sensor *sensor, double minLimit, double maxLimit);
const char *sensorResultMessage(SensorResult result);


void sanitizeSensorName(char *name);


void formatValue(char *buffer, int size, double value, SensorType type);

void displaySensorTableHeader(void);
void displaySensorRow(const Sensor *sensor);
void displaySensors(const SensorList *list);

#endif 

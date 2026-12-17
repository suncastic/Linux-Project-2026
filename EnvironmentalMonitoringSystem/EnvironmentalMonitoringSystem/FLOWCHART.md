# Блок-схема на алгоритъма

Блок-схемите са описани с [Mermaid](https://mermaid.js.org/) и се визуализират директно в GitHub, GitLab, VS Code (с разширение за Mermaid) или на https://mermaid.live.

## 1. Основен алгоритъм
Съответства на функциите `main()` → `initializeApp()` → `runMenu()` → `executeMenuOption()`.

```mermaid
flowchart TD
    START([Начало]) --> SEED["srand(time(NULL))<br/>инициализиране на генератора"]
    SEED --> PATHS["initStoragePaths()<br/>пътища до data/"]
    PATHS --> DIR{"Директорията<br/>data/ съществува?"}
    DIR -- Не --> MKDIR["mkdir() – създаване<br/>на директорията"]
    MKDIR --> MKOK{"Успешно?"}
    MKOK -- Не --> FAIL["Съобщение за грешка"] --> STOP([Край])
    MKOK -- Да --> LOAD
    DIR -- Да --> LOAD["loadSensors()<br/>loadMeasurements()<br/>loadAlerts()"]
    LOAD --> FILES{"Файловете<br/>съществуват?"}
    FILES -- Не --> EMPTY["Съобщение: файлът ще бъде<br/>създаден при първото записване"] --> MENU
    FILES -- Да --> PARSE["Четене ред по ред,<br/>пропускане на невалидните редове"] --> MENU

    MENU["displayMenu()<br/>извеждане на менюто"] --> READ["readInt()<br/>въвеждане на избор"]
    READ --> EOF{"Край на входа<br/>(EOF)?"}
    EOF -- Да --> SAVE
    EOF -- Не --> VALID{"Цяло число<br/>от 0 до 12?"}
    VALID -- Не --> ERR["Съобщение за грешка"] --> READ
    VALID -- Да --> EXIT{"Избор = 0?"}
    EXIT -- Да --> SAVE["saveAllData()<br/>запис на трите CSV файла"]
    SAVE --> BYE["Довиждане!"] --> STOP
    EXIT -- Не --> SWITCH{"Коя опция?"}

    SWITCH -- 1 --> O1["Регистриране на сензор"]
    SWITCH -- 2 --> O2["displaySensors()"]
    SWITCH -- 3 --> O3["Промяна на границите"]
    SWITCH -- 4 --> O4["Измерване за избран сензор"]
    SWITCH -- 5 --> O5["Измервания за всички сензори"]
    SWITCH -- 6 --> O6["displayMeasurementHistory()"]
    SWITCH -- 7 --> O7["calculateStatistics()<br/>displayStatistics()"]
    SWITCH -- 8 --> O8["displayAlerts()"]
    SWITCH -- 9 --> O9["sortSensorsById()"]
    SWITCH -- 10 --> O10["sortSensorsByCurrentValue()"]
    SWITCH -- 11 --> O11["saveAllData()"]
    SWITCH -- 12 --> O12["displayHelp()"]

    O1 & O2 & O3 & O4 & O5 & O6 & O7 & O8 & O9 & O10 & O11 & O12 --> WAIT["waitForEnter()"]
    WAIT --> MENU
```

## 2. Регистриране на сензор (опция 1)

```mermaid
flowchart TD
    A([Опция 1]) --> FULL{"Брой сензори<br/>< 100?"}
    FULL -- Не --> E1["Грешка: масивът е пълен"] --> Z([Връщане към менюто])
    FULL -- Да --> ID["Въвеждане на ID (1–99999)"]
    ID --> DUP{"findSensorById()<br/>ID вече съществува?"}
    DUP -- Да --> E2["Грешка: дублиран идентификатор"] --> Z
    DUP -- Не --> TYPE["Избор на тип (1–3)"] --> NAME["Въвеждане на име"]
    NAME --> DEF{"Стандартни граници?"}
    DEF -- Да --> STD["min, max = стандартни<br/>за типа"]
    DEF -- Не --> LIM["readLimits()"]
    LIM --> CHK{"min < max и в<br/>възможния диапазон?"}
    CHK -- Не --> E3["Грешка: невалидни граници"] --> LIM
    CHK -- Да --> REG
    STD --> REG["registerSensor()"]
    REG --> AS["autoSaveSensors()<br/>запис в sensors.csv"] --> OK["Съобщение за успех"] --> Z
```

## 3. Генериране и проверка на измерване (опции 4 и 5)

Съответства на `generateMeasurement()`, `generateSimulatedValue()` и `checkMeasurementLimits()`.

```mermaid
flowchart TD
    A([Опция 4 / 5]) --> SEL{"Сензорът<br/>съществува?"}
    SEL -- Не --> E1["Грешка: несъществуващ сензор"] --> Z([Връщане към менюто])
    SEL -- Да --> CAP{"Брой измервания<br/>< 10000?"}
    CAP -- Не --> E2["Грешка: масивът е пълен"] --> Z
    CAP -- Да --> MODE{"Режим"}
    MODE -- Случаен --> RND{"rand() % 100 < 20?"}
    RND -- Да --> OUT
    RND -- Не --> NORM
    MODE -- Нормален --> NORM["Стойност в [min, max]"]
    MODE -- Извън границите --> OUT["Стойност под min<br/>или над max"]
    NORM --> ROUND["Закръгляне до 0.1"]
    OUT --> ROUND
    ROUND --> TS["getCurrentTimestamp()"]
    TS --> CHECK{"checkMeasurementLimits()"}
    CHECK -- "value < min" --> BELOW["Статус: под минималната граница"]
    CHECK -- "value > max" --> ABOVE["Статус: над максималната граница"]
    CHECK -- "min ≤ value ≤ max" --> NORMAL["Статус: нормално"]
    BELOW --> STORE
    ABOVE --> STORE
    NORMAL --> STORE["addMeasurement()<br/>обновяване на текущата стойност<br/>saveMeasurement() → measurements.csv"]
    STORE --> ISOUT{"Извън границите?"}
    ISOUT -- Да --> ALERT["createAlert()<br/>saveAlert() → alerts.csv<br/>извеждане на ПРЕДУПРЕЖДЕНИЕ"] --> SAVE
    ISOUT -- Не --> SAVE["autoSaveSensors()"]
    SAVE --> Z
```

## 4. Статистика (опция 7)

```mermaid
flowchart TD
    A([Опция 7]) --> SEL{"Сензорът<br/>съществува?"}
    SEL -- Не --> E["Грешка"] --> Z([Връщане към менюто])
    SEL -- Да --> INIT["count = 0, sum = 0"]
    INIT --> LOOP{"Има още<br/>измервания?"}
    LOOP -- Да --> MINE{"sensorId съвпада?"}
    MINE -- Не --> LOOP
    MINE -- Да --> UPD["Обновяване на min и max<br/>sum += value, count++"] --> LOOP
    LOOP -- Не --> ZERO{"count = 0?"}
    ZERO -- Да --> MSG["Съобщение: няма измервания<br/>(без деление на нула)"] --> Z
    ZERO -- Не --> AVG["average = sum / count"] --> SHOW["Извеждане на min, max,<br/>average с мерни единици"] --> Z
```

## 5. Сортиране чрез вмъкване (опции 9 и 10)

```mermaid
flowchart TD
    A([Сортиране]) --> I["i = 1"]
    I --> LOOP{"i < брой сензори?"}
    LOOP -- Не --> SHOW["displaySensors()<br/>autoSaveSensors()"] --> Z([Връщане към менюто])
    LOOP -- Да --> CUR["current = items[i]<br/>j = i - 1"]
    CUR --> CMP{"j ≥ 0 и<br/>compare(items[j], current) > 0?"}
    CMP -- Да --> SHIFT["items[j+1] = items[j]<br/>j = j - 1"] --> CMP
    CMP -- Не --> INS["items[j+1] = current<br/>i = i + 1"] --> LOOP
```


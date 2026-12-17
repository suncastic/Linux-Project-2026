cmake_minimum_required(VERSION 3.10)

project(EnvironmentalMonitoringSystem
        VERSION 1.0
        DESCRIPTION "Система за мониторинг на параметрите на околната среда"
        LANGUAGES C)

# Стандарт C11 без разширения на GCC (-std=c11)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Директория с данни – относителен път спрямо директорията, от която се стартира
# програмата. По подразбиране програмата се стартира от build/ и използва ../data
set(DATA_DIR "../data" CACHE STRING "Относителен път до директорията с CSV файловете")

add_executable(EnvironmentalMonitoringSystem
    src/main.c
    src/app.c
    src/console.c
    src/menu.c
    src/sensor.c
    src/measurement.c
    src/statistics.c
    src/storage.c
    src/sorting.c
)

target_compile_options(EnvironmentalMonitoringSystem PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(EnvironmentalMonitoringSystem PRIVATE DATA_DIR="${DATA_DIR}")

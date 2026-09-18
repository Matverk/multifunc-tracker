#pragma once
#include <Arduino.h>
#include "types_defines.h"

#define LOW_FUSE       0x0000
#define LOCK           0x0001
#define EXTENDED_FUSE  0x0002
#define HIGH_FUSE      0x0003

/// @brief Измерение напряжения питания
/// @param ref1v1 точное значение опорного напряжения 1,1V в милливольтах
/// @return напряжение питания МК в милливольтах
uint16_t readVcc(uint16_t ref1v1);

/// @brief Измерение температуры МК 328p
/// @return температура в градусах Цельсия
float getTemp();

/// @brief Чтение фьюз-байта
/// @param address 
/// @return фьюз-байт
uint8_t fuse_get(const uint16_t& address);


/// @brief Начать измерение времени
void benchBegin();

/// @brief Закончить измерение времени. Учитывает делитель системной частоты
/// @return Кол-во микросекунд, прошедших с начала измерения
float benchEnd();

/// @brief Измерить свободную ОЗУ
/// @return 
size_t getFreeHeap();
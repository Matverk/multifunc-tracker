#pragma once
#include <Arduino.h>
#include "types_defines.h"
#include <U8g2lib.h>
#include <MUIU8g2.h>
#include "utils.h"
#include "accel_algorithms.h"
#include <uButton.h>
#include <SparkFunMLX90614_custom.h>

/// @brief Настраивает OLED дисплей
/// @param u8g2 
void oled_setup(U8G2& u8g2);

/// @brief Устанавливает энергосберегающий режим
/// @param u8g2 
/// @param enable `0` - выключить дисплей, `1` - включить
void UI_MCU_ctrl(U8G2& u8g2, const bool& enable);

/// @brief Колбэк: печатает на дисплее имя устройства с ошибкой
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_err_dev(mui_t* ui, uint8_t msg);

/// @brief Колбэк для формы калибровки шагомера
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_calibrate_steps(mui_t* ui, uint8_t msg);

/// @brief Колбэк: рисует горизонтальную линию
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_hrule(mui_t* ui, uint8_t msg);

/// @brief Колбэк: рисует строку одинаковых символов
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_symbline(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_voltage(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_steps(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_distance(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_level(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_IR_temp(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_print_chip_temp(mui_t* ui, uint8_t msg);

/// @brief Вернёт минимально допустимый период обновления экрана на определённой форме в текущий момент с учётом системных флагов
/// @param form_id номер формы
/// @param sysf системные флаги (см. тип структуры)
/// @return Период в миллисекундах, от `0` до `UINT16_MAX`
uint16_t redraw_period(const int16_t& form_id, const flags8_t& sysf);

/// @brief Выбирает кнопки вперёд/назад. Курсор вперёд = 1, назад = 0
/// @param mui 
/// @param a кажущееся ускорение с акселерометра по нужной оси в масштабе g
void tilt_select(MUIU8G2& mui, const float& a);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_handle_emiss_set(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_handle_step_len_set(mui_t* ui, uint8_t msg);

/// @brief Колбэк: 
/// @param ui 
/// @param msg 
/// @return 
uint8_t mui_handle_hold_actions(mui_t* ui, uint8_t msg);
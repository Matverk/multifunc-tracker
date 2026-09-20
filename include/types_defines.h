#pragma once
#include <Arduino.h>
#include <GyverPower.h>

// #define U8G2_WITHOUT_INTERSECTION
// #define U8G2_WITHOUT_FONT_ROTATION
#include "myfont.h"

// #define TEST_SKETCH_ENABLE  // включить режим тестового скетча

#define BTN_PIN 2       // пин кнопки
#define ACCEL_CS_PIN 10 // пин chip select акселерометра

#define I2CCLK 100000   // частота I2C, Гц
#define SPS 50      // жедаемая частота обновления системы, Гц
#define WS (SPS/4)  // размер рабочего окна сглаживания
#define CALC_NOISE_WS (SPS*2)   // размер выборки для расчёта шума акселерометра
#define COR_AX 1.037    // коэфф. коррекции оси Х
#define COR_AY 1.058    // коэфф. коррекции оси Y
#define COR_AZ 1.01     // коэфф. коррекции оси Z
static_assert(SPS > 0 && SPS < 4000, "Частота работы ограничена");

#define NAV_ACCEL_THRESHOLD 0.3 // порог реакции на наклон для навигации по меню, g

#pragma region Настройки шагомера
#define STEPS_MIN_FREQ 1.3  // мин. частота шагов, Гц
#define STEPS_MAX_FREQ 3.3  // макс. частота шагов, Гц
#define STEPS_THR 0.13      // начальный порог наличия пика, отклонение от 1 g
#define STEPS_CALIB_AMT 100 // кол-во шагов для проведения калибровки
#define INIT_STEP_LEN 77    // изначальная длина шага

#pragma region Настройки кнопки uButton.h
#define UB_DEB_TIME 5       // антидребезг, мс
#define UB_HOLD_TIME 400    // время до перехода в состояние "удержание", мс
#define UB_STEP_TIME 200    // время до перехода в состояние "импульсное удержание", мс
#define UB_STEP_PRD (1000/SPS/2)    // период генерации импульсов удержания, мс
#define UB_CLICK_TIME 270   // ожидание кликов кнопки, мс

#pragma region Коды форм в FDS macro
#define MUI_ERROR_FORM 1    // форма для ошибок
#define MUI_MAIN_SELECT_FORM 30     // начальная форма выбора функции<-|->настройки
#define MUI_STEPS_CAL_PROC_FORM 40  // форма процесса калибровки шагомера (долгий процесс)

#define MUI_VOLTAGE_FORM 2  // форма напряжения аккумулятора
#define MUI_STEPS_FORM 3    // форма шагов
#define MUI_LEVEL_FORM 4    // форма уровня горизонта
#define MUI_IRTHERMO_FORM 5 // форма ИК-термометра
#define MUI_THERMO_FORM 6   // форма внутренней температуры
#define MUI_DIST_FORM 7     // форма пройденного расстояния

#define MUI_EMISS_SETTING_FORM 20   // форма коэфф. излучения
#define MUI_HORIZON_SETTING_FORM 21 // форма калибр. горизонта
#define MUI_NOISE_SETTING_FORM 22   // форма сбора шума акселерометра
#define MUI_STEPS_RST_SETTING_FORM 23   // форма сброса шагомера
#define MUI_STEPS_CAL_SETTING_FORM 24   // форма запуска калибровки шагомера
#define MUI_STEPS_LEN_SETTING_FORM 25   // форма установки длины 1 шага

#pragma region Периоды обновления форм
#define MUI_VOLT_F_UPD_PERIOD 15000 // мс
#define MUI_STEP_F_UPD_PERIOD 5000  // мс
#define MUI_LVL_F_UPD_PERIOD 70     // мс
#define MUI_IRTH_F_UPD_PERIOD 700   // мс
#define MUI_TEMP_F_UPD_PERIOD 10000 // мс

#define MUI_EMISS_SET_UPD_PERIOD 700    // мс
#define MUI_STEP_LEN_SET_UPD_PERIOD 100 // мс
#define MUI_HOLD_GO_SET_UPD_PERIOD 100  // период обновления форм с запуском особых действий, мс

#define MUI_SET_HOLD_GO (3500-UB_HOLD_TIME-UB_STEP_TIME)    // время удержания кнопки для запуска действия настроек

#define OLED_CONTRAST 20        // яркость (контрастность) дисплея, 0...255
#define DISPLAY_TIMEOUT 50000   // время бездействия (без нажатий на кнопку) для ухода в сон, мс
#define SLEEP_TIMEOUT 4000      // время бездействия для ухода в сон после прерывания кнопки во сне, мс
#define PWR_ON_BTN_HOLD 3000    // время удержания для выхода из спящего режима, мс

static_assert(SLEEP_TIMEOUT > PWR_ON_BTN_HOLD, "Время удержания для пробуждения должно быть меньше, чем время повторного засыпания");

#define ACCEL_NAME "LIS3DH"
#define IRTHERM_NAME "MLX90614"

#define G 9.8067        // ускорение свободного падения, м/с^2
#define POW_SUP_V 3.3   // напряжение питания МК, В
#define RES_DIV_K 1.31  // коэфф. делителя напряжения аккумулятора, Uвх/Uвых
#define MAX_V_BATTERY (POW_SUP_V*RES_DIV_K) // максимальное измеряемое напряжение аккумулятора, В
#define MCU1V1 1104     // напряжение питания ядра МК (INTERNAL), мВ

#define FP_CONST_DIV(_var, _const) ((_var) * (1.0 / (_const)))  // быстрое деление на константу: `_var` / `_const`. Результат - float
#define CORRECT_FREQ(_f, _prscl) ((uint32_t)(_f) << ((_prscl) & 0xF)) // скорректировать частоту `f`, используя делитель `_prscl`
#define DEFAULT_SYS_PRESCALER PRESCALER_2   // делитель системной частоты по умолчанию (активный режим МК работает на такой частоте)
#define SLEEP_SYS_PRESCALER PRESCALER_16    // делитель системной частоты во время энергосбережения с фоновой задачей
// проверка на возможность установки регистров МК нужной частотой `_f`. Формулы `Serial.begin` и `Wire.setClock`
#define CHECK_ADEQUATE(_f) (((float)F_CPU / (8*(_f)))-1) >= 8 && ((((float)F_CPU / (_f))-16) / 2) >= 2

/* Правильность функций времени вне зависимости от частоты тактирования */
#define millis() (millis() << (CLKPR & 0xF))
#define micros() (micros() << (CLKPR & 0xF))
#define delay(x) delay((x) >> (CLKPR & 0xF))
#define delayMicroseconds(x) delayMicroseconds((x) >> (CLKPR & 0xF))

#define FONT_RU_NORMAL u8g2_6x13_custom_cyrillic_minimal    // укороченный u8g2_font_6x13_t_cyrillic
#define FONT_EN_SMALL u8g2_micro_custom_minimal
#define NEXT_LINE_TIGHT 7
#define MUI_FORM_W_DEFINE(n) MUI_FORM(n)    // переопределение MUI_FORM для раскрытия дефайнов
#define MUI_XYAT_W_DEFINE(_id,_x,_y,_a,_t) MUI_XYAT(_id,_x,_y,_a,_t)    // переопределение MUI_XYAT для раскрытия дефайнов
#define FONT_LINE_H(_n) ((u8g2.getMaxCharHeight())*((_n)+1))    // подсчёт пикселей по оси `y` из номера строки

#define STRINGIFY(s) substringify(s)    // превратить значение макроса `s` в строковый литерал
#define substringify(s) #s

/// @brief Выбирает нужную доступную частоту обновления акселерометра
/// @param sps частота обновления системы
/// @return частота для конфигурации ODR акселерометра, Гц
constexpr uint16_t choose_accel_ODR(const uint16_t sps) {
#ifndef _GYVERCORE_IN_USE
    uint16_t avail_accel_ODR[] = { 0,1,10,25,50,100,200,400,1600,5000 };
    for (const auto& i : avail_accel_ODR) {
        if (i >= sps) return i;
    }
#endif
    return 50;
}

#pragma region Типы

typedef enum : uint8_t { ENONE, EACCEL, EIRTHERM } err_devs;    // код устройства с ошибкой

/// @brief содержит флаги - типы обновления экрана, состояние энергосбережения и статус фоновых задач
typedef union {
    struct {
        uint8_t UNAVI : 1;  // обновление по смене положения курсора
        uint8_t UFORM : 1;  // смена формы
        uint8_t UAUTO_DATA : 1; // автообновление данных
        uint8_t UUSR_DATA : 1;  // обновление по запросу пользователя
        uint8_t UI_OFF : 1;     // пользовательский интерфейс недоступен (дисплей выключен или нельзя обновлять)
        uint8_t NAV_DIR: 1; // направление навигации (лево/право), текущий фокус
        uint8_t ECO_UPD : 1;    // нужно последний раз обновить экран (для ограничения обновлений)
        uint8_t STEPS_COUNTING : 1; // включен подсчёт шагов
    };
    // маски для выбора (фильтрации) нужных флагов
    struct {
        uint8_t redraw_flags : 4;
        uint8_t : 3;
        uint8_t background_tasks : 1;   // есть фоновые задачи
    } mask;
    uint8_t _ival;  // 8 разрядное целое число
} flags8_t;

/// @brief Хранит 3 значения (координаты вектора) в указанном типе
struct vect3d_t {
    float x;
    float y;
    float z;
};
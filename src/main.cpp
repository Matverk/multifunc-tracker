#include <Arduino.h>
#include "types_defines.h"

#ifndef TEST_SKETCH_ENABLE
#include <U8g2lib.h>
#include <MUIU8g2.h>
#include <SparkFunLIS3DH.h>
#include <SparkFunMLX90614_custom.h>
#include <uButton.h>
#include <GyverPower.h>
#include "accel_algorithms.h"
#include "display.h"
#include "utils.h"

U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2(U8G2_R0);   // дисплей
MUIU8G2 mui;    // пользовательский интерфейс

LIS3DH accel(SPI_MODE, ACCEL_CS_PIN);   // акселерометр
IRTherm irth;   // ИК термометр
uButton bt(BTN_PIN);    // кнопка (активный уровень: низкий)

#pragma region Список MUIF

muif_t muif_list[] = {
    MUIF_U8G2_FONT_STYLE(0, FONT_RU_NORMAL),
    MUIF_U8G2_FONT_STYLE(1, FONT_EN_SMALL),
    MUIF_U8G2_LABEL(),
    MUIF_RO("HR", mui_hrule),   // горизонтальная линия на Y координате
    MUIF_RO("UL", mui_symbline),
    MUIF_RO("EC", mui_print_err_dev),
    MUIF_RO("VO", mui_print_voltage),
    MUIF_RO("ST", mui_print_steps),
    MUIF_RO("DI", mui_print_distance),
    MUIF_RO("LV", mui_print_level),
    MUIF_RO("IR", mui_print_IR_temp),
    MUIF_RO("TH", mui_print_chip_temp),
    MUIF_BUTTON("BW", mui_u8g2_btn_goto_w1_fi), // перейти к карусели функций/к настройкам
    MUIF_BUTTON("BN", mui_u8g2_btn_goto_wm_fi), // кнопка назад/вперёд
    MUIF_BUTTON("BB", mui_u8g2_btn_back_wm_fi), // кнопка назад
    MUIF_RO("HH", mui_handle_hold_actions),     // обработка действий по удержанию кнопки
    MUIF_RO("EM", mui_handle_emiss_set),
    MUIF_RO("SL", mui_handle_step_len_set),
    MUIF_RO("CS", mui_calibrate_steps)
};

#pragma region FDS

fds_t fds_data[] MUI_PROGMEM =
MUI_FORM_W_DEFINE(MUI_ERROR_FORM)       // форма ошибки MUI_ERROR_FORM
MUI_STYLE(0)
MUI_LABEL(11, 13, "Ошибка")
MUI_AUX("EC")

MUI_FORM_W_DEFINE(MUI_MAIN_SELECT_FORM) // начальная форма для выбора карусели информации/настроек
MUI_STYLE(0)
MUI_XYAT_W_DEFINE("BW", 4, 11, MUI_IRTHERMO_FORM, "Функции")
MUI_XYAT_W_DEFINE("BW", 4, 28, MUI_EMISS_SETTING_FORM, "Настройки")

MUI_FORM_W_DEFINE(MUI_STEPS_CAL_PROC_FORM)  // форма процесса калибровки шагомера
MUI_STYLE(0)
MUI_LABEL(0, 10, "Нажм. кноп-")
MUI_LABEL(0, 19, "ку после")
MUI_LABEL(0, 31, STRINGIFY(STEPS_CALIB_AMT))
MUI_LABEL(19, 31, " шагов")
MUI_XY("BB", 66, 31)
MUI_AUX("CS")

/* -------------- Формы функций -------------- */
MUI_FORM_W_DEFINE(MUI_VOLTAGE_FORM) // форма напряжения аккумулятора
MUI_STYLE(0)
MUI_LABEL(0, 9, "Напряжение")
MUI_XY("HR", 0, 12)
MUI_XY("VO", 14, 23)
MUI_STYLE(1)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_THERMO_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_STEPS_FORM, ">")

MUI_FORM_W_DEFINE(MUI_STEPS_FORM)   // форма пройденных шагов
MUI_STYLE(0)
MUI_LABEL(0, 9, "Шаги")
MUI_XY("HR", 0, 11)
MUI_XY("ST", 8, 22)
MUI_STYLE(1)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_VOLTAGE_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_DIST_FORM, ">")

MUI_FORM_W_DEFINE(MUI_DIST_FORM)   // форма пройденного расстояния
MUI_STYLE(0)
MUI_LABEL(0, 9, "Расстояние")
MUI_XY("HR", 0, 11)
MUI_XY("DI", 8, 22)
MUI_STYLE(1)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_STEPS_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_LEVEL_FORM, ">")

MUI_FORM_W_DEFINE(MUI_LEVEL_FORM)   // форма уровня
MUI_STYLE(0)
MUI_LABEL(0, 9, "Уровень")
MUI_XY("HR", 0, 12)
MUI_XY("LV", 8, 23)
MUI_STYLE(1)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_DIST_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_IRTHERMO_FORM, ">")

MUI_FORM_W_DEFINE(MUI_IRTHERMO_FORM)    // форма ИК температуры
MUI_STYLE(0)
MUI_LABEL(0, 9, "ИК темпер.")
MUI_XY("HR", 0, 12)
MUI_XY("IR", 8, 23)
MUI_STYLE(1)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_LEVEL_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_THERMO_FORM, ">")

MUI_FORM_W_DEFINE(MUI_THERMO_FORM)      // форма температуры на чипе
MUI_STYLE(0)
MUI_LABEL(0, 9, "Темпер.окр.")
MUI_XY("HR", 0, 12)
MUI_XY("TH", 14, 23)
MUI_STYLE(1)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_IRTHERMO_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_VOLTAGE_FORM, ">")

/* -------------- Формы настроек -------------- */
MUI_FORM_W_DEFINE(MUI_EMISS_SETTING_FORM)   // настройка коэффициента излучения
MUI_STYLE(0)
MUI_LABEL(0, 9, "К-т излуч.")
MUI_XY("EM", 18, 24)
MUI_STYLE(1)
MUI_XY("UL", 0, 16)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_STEPS_LEN_SETTING_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_NOISE_SETTING_FORM, ">")

MUI_FORM_W_DEFINE(MUI_NOISE_SETTING_FORM)   // калибровка шума акселерометра
MUI_STYLE(0)
MUI_LABEL(0, 9, "Сбор шума")
MUI_XYT("HH", 11, 24, "Сделать")
MUI_STYLE(1)
MUI_XY("UL", 0, 16)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_EMISS_SETTING_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_HORIZON_SETTING_FORM, ">")

MUI_FORM_W_DEFINE(MUI_HORIZON_SETTING_FORM) // калибровка горизонта
MUI_STYLE(0)
MUI_LABEL(0, 9, "Устан.гор.")
MUI_XYT("HH", 9, 24, "Горизонт")
MUI_STYLE(1)
MUI_XY("UL", 0, 16)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_NOISE_SETTING_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_STEPS_RST_SETTING_FORM, ">")

MUI_FORM_W_DEFINE(MUI_STEPS_RST_SETTING_FORM)   // сброс шагомера
MUI_STYLE(0)
MUI_LABEL(0, 9, "Сбр. шагов")
MUI_XYT("HH", 9, 24, "Сбросить")
MUI_STYLE(1)
MUI_XY("UL", 0, 16)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_HORIZON_SETTING_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_STEPS_CAL_SETTING_FORM, ">")

MUI_FORM_W_DEFINE(MUI_STEPS_CAL_SETTING_FORM)   // запуск калибровки шагомера
MUI_STYLE(0)
MUI_LABEL(0, 9, "Калиб.шаг.")
MUI_XYT("HH", 13, 24, "Пройти")
MUI_STYLE(1)
MUI_XY("UL", 0, 16)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_STEPS_RST_SETTING_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_STEPS_LEN_SETTING_FORM, ">")

MUI_FORM_W_DEFINE(MUI_STEPS_LEN_SETTING_FORM)   // установка длины шага
MUI_STYLE(0)
MUI_LABEL(0, 9, "Длина шага")
MUI_XY("SL", 14, 24)
MUI_STYLE(1)
MUI_XY("UL", 0, 16)
MUI_XYAT_W_DEFINE("BN", 4, 30, MUI_STEPS_CAL_SETTING_FORM, "<")
MUI_XYAT_W_DEFINE("BN", 61, 30, MUI_EMISS_SETTING_FORM, ">")
;

flags8_t sys_flags;     // различные флаги
err_devs edev = ENONE;  // код устройства с ошибкой
uint32_t ms_at_update = 0;  // время последнего обновления экрана по событиям перерисовки, кроме навигации
uint32_t btn_time = 0;  // когда в последний раз было взаимодействие с кнопкой
vect3d_t a = { 0 };     // текущее ускорение по всем осям
vect3d_t sigs = { 0 };  // СКО в покое по всем осям, умн. на 3
float absg;             // модуль ускорения
Steps steps;            // данные шагомера
uint8_t IRTemissivity = 0;  // коэфф. излучения тела для ИК-термометра в процентах

void btn_pin_ISR() {
    bt.pressISR();
}

/// @brief Обработка смены состояний кнопки
void handle_events() {
    uint32_t cur_ms = millis();
    if (!sys_flags.UI_OFF) {    // дисплей включён
        if (bt.hasClicks(1)) {
            mui.sendSelect();
            sys_flags.UFORM = 1;
        } else if (bt.hasClicks(2)) {
            mui.gotoForm(MUI_MAIN_SELECT_FORM, 0);
            sys_flags.UFORM = 1;
        } else if (bt.step()) {
            sys_flags.UUSR_DATA = 1;
        }
        if (bt.releaseStep()) sys_flags.UUSR_DATA = 0;
        btn_time = cur_ms;
    } else {    // дисплей выключен
        if (bt.press()) btn_time = cur_ms;
        else if (cur_ms - btn_time > PWR_ON_BTN_HOLD && bt.step()) {
            UI_MCU_ctrl(u8g2, 1);   // долго держали - включаем
            btn_time = millis();    // пересчёт, т.к. мог поменяться делитель (millis корректируется по CLKPR)
        }
    }
}

#pragma region setup()

void setup() {
    power.autoCalibrate();
    power.setSystemPrescaler(DEFAULT_SYS_PRESCALER);
#ifdef _GYVERCORE_IN_USE
    analogPrescaler(64);
#endif
    // static_assert(CHECK_ADEQUATE(CORRECT_FREQ(57600, DEFAULT_SYS_PRESCALER)), "Частота UART не может быть настроена");
    // Serial.begin(CORRECT_FREQ(57600, DEFAULT_SYS_PRESCALER));
    Wire.begin();
    oled_setup(u8g2);
    u8g2.clearBuffer();
    u8g2.setCursor(0, FONT_LINE_H(0));
    u8g2.print(F("Загрузка..."));
    u8g2.sendBuffer();
    mui.begin(u8g2, fds_data, muif_list, sizeof(muif_list) / sizeof(muif_t));
    sys_flags.UFORM = 1;

    irth.wake();
    if (accel.begin() != IMU_SUCCESS) edev = EACCEL;
    else if (!irth.begin()) edev = EIRTHERM;
    if (edev != ENONE) mui.gotoForm(MUI_ERROR_FORM, 0);
    else {
        accel.settings.adcEnabled = 0;
        accel.settings.accelSampleRate = choose_accel_ODR(SPS);
        accel.settings.accelRange = 2;
        accel.applySettings();
        irth.setUnit(TEMP_C);
        IRTemissivity = irth.readEmissivity() * 100;
        pinMode(A7, INPUT);
        attachInterrupt(digitalPinToInterrupt(BTN_PIN), btn_pin_ISR, FALLING);
        mui.gotoForm(MUI_MAIN_SELECT_FORM, 0);
    }
}

#pragma region loop()

void loop() {
    uint32_t start_loop_ms = millis();
    a = get_denoized_accel(accel, sigs);
    if (sys_flags.STEPS_COUNTING) {
        absg = sqrtf(sq(a.x) + /*sq(a.y) +*/ sq(a.z));
        steps.tick(absg);
    }
    if (!sys_flags.UI_OFF) {    // дисплей включён/не заблокирован
        if (mui.isFormActive()) {
            int16_t formid = mui.getCurrentFormId();
            uint16_t min_redraw_per = redraw_period(formid, sys_flags);
            uint32_t last_redraw_per = millis() - ms_at_update;
            if (last_redraw_per >= min_redraw_per) sys_flags.UAUTO_DATA = 1;
            if (sys_flags.UAUTO_DATA || sys_flags.UNAVI || sys_flags.UFORM) {   // обновляем экран только при смене формы, навигации и по автопериоду
                sys_flags.ECO_UPD = sys_flags.UUSR_DATA;    // запомнить требование пользователя на случай, если он отпустит во время обновления
                u8g2.clearBuffer();
                mui.draw();
                u8g2.sendBuffer();
                if (sys_flags.UNAVI) sys_flags.UNAVI = 0;
                else {
                    ms_at_update = millis();
                    sys_flags.mask.redraw_flags = 0;    // очистка флагов обновления, остаётся ECO_UPD
                }
            }
            switch (formid) {
            case MUI_MAIN_SELECT_FORM:
                tilt_select(mui, a.z);
                break;
            case MUI_STEPS_CAL_PROC_FORM: break;
            default:
                tilt_select(mui, a.x);
                break;
            }
        } else {
            /* the menu should never become inactive, but if so, then restart the menu system */
            mui.gotoForm(MUI_MAIN_SELECT_FORM, 0);
        }
    }
    int16_t loop_ms = millis() - start_loop_ms;
    uint32_t btn_timeout = start_loop_ms - btn_time;
    if (!sys_flags.UI_OFF && btn_timeout > DISPLAY_TIMEOUT
        || sys_flags.UI_OFF && btn_timeout > SLEEP_TIMEOUT) UI_MCU_ctrl(u8g2, 0);   // долго не нажимали - выключаем
    if (bt.tick()) handle_events();
    // Serial.print(">time:");
    // Serial.println(loop_ms);
    delay(constrain(1000 / SPS - loop_ms, 1, 1000));
}

#else   // =========== Тестовый скетч здесь ===========

#include "accel_algorithms.h"
#include <U8g2lib.h>
#include <SparkFunLIS3DH.h>

U8G2_SSD1306_64X32_1F_F_HW_I2C u8g2(U8G2_R0);
LIS3DH accel(SPI_MODE, ACCEL_CS_PIN);

void setup() {
    accel.begin();
    accel.settings.adcEnabled = 0;
    accel.settings.accelSampleRate = 25;
    accel.applySettings();

    u8g2.begin();
    u8g2.setFont(u8g2_font_6x10_tr);
    delay(10);
}

void loop() {
    u8g2.clearBuffer();
    u8g2.setCursor(0, FONT_LINE_H(0));
    u8g2.print(F("X="));
    u8g2.print(accel.readFloatAccelX(), 4);

    u8g2.setCursor(0, FONT_LINE_H(1));
    u8g2.print(F("Y="));
    u8g2.print(accel.readFloatAccelY(), 4);

    u8g2.setCursor(0, FONT_LINE_H(2));
    u8g2.print(F("Z="));
    u8g2.print(accel.readFloatAccelZ(), 4);
    u8g2.sendBuffer();
    delay(100);
}

#endif  // =========== Конец тестового скетча ===========
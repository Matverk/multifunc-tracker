#include "display.h"

extern err_devs edev;
extern U8G2 u8g2;
extern MUIU8G2 mui;
extern LIS3DH accel;
extern IRTherm irth;
extern uButton bt;
extern flags8_t sys_flags;
extern vect3d_t a, sigs;
extern float absg;
extern Steps steps;
extern uint8_t IRTemissivity;
int16_t zero_level = 0; // нудевой уровень горизонта по одной из осей в 10-тысячных долях
uint8_t step_len = INIT_STEP_LEN;   // длина 1 шага в сантиметрах

const char degCpgmstr[] PROGMEM = "'C";
const __FlashStringHelper* degCsym = (const __FlashStringHelper*)degCpgmstr;

/* ============= Приватные функции дисплея ============= */
#pragma region Приватные

/// @brief Создаёт интерактивный текст на экране для выполнения особого действия. Пользователь должен удерживать кнопку
/// @param ui указатель на структуру поля. Должна быть `MUI_XYT` или `MUI_XYAT`
/// @param btn_hold_time необходимое время удержания
/// @param action_cb функция действия
static void hold_user_confirmation(mui_t* ui, const uint16_t& btn_hold_time, void action_cb()) {
    static uint16_t hold_time, last_ms;
    if (sys_flags.UUSR_DATA && sys_flags.UAUTO_DATA) {
        uint32_t ms = millis();
        if (!hold_time) hold_time = 1;
        else hold_time += ms - last_ms;
        last_ms = ms;
    } else hold_time = 0;   // сброс прогресса удержания при отпускании кнопки
    if (hold_time < btn_hold_time) {
        uint8_t chh = u8g2.getMaxCharHeight();
        u8g2.setDrawColor(2);   // xor mode
        u8g2.drawBox(ui->x, ui->y - chh + 3, map(hold_time, 0, btn_hold_time, 0, u8g2.getUTF8Width(ui->text)), chh - 1);
        u8g2.drawUTF8(ui->x, ui->y, ui->text);
        u8g2.setDrawColor(1);   // default mode
    } else {    // запуск действия
        hold_time = 0;
        action_cb();
    }
}

/// @brief Показывает экран с предупреждением и собирает шум акселерометра в глобальную переменную
static void accel_noise_cb() {
    u8g2.clearBuffer();
    u8g2.setCursor(0, FONT_LINE_H(0));
    u8g2.print(F("Идёт сбор."));
    u8g2.setCursor(0, FONT_LINE_H(1));
    u8g2.print(F("Не трогай!"));
    u8g2.sendBuffer();
    sigs = calc_accel_noise(accel);
}

/// @brief Устанавливает текущий уровень как нулевой (уровень горизонта)
static void set_horizon_cb() {
    zero_level = a.x * 10000;
}

/// @brief Сбрасывает счётчики шагов
static void rst_steps_cb() {
    steps.reset_steps();
}

/// @brief Переходит на форму калибровки шагомера
static void cal_steps_cb() {
    mui.gotoForm(MUI_STEPS_CAL_PROC_FORM, 0);
    sys_flags.UFORM = 1;
}


/* ============= Публичные функции дисплея ============= */
#pragma region Публичные

void oled_setup(U8G2& u8g2) {
    u8g2.begin();
    static_assert(CHECK_ADEQUATE(CORRECT_FREQ(I2CCLK, DEFAULT_SYS_PRESCALER)), "Частота I2C не может быть настроена");
    u8g2.setBusClock(CORRECT_FREQ(I2CCLK, DEFAULT_SYS_PRESCALER));
    u8g2.enableUTF8Print();
    u8g2.setFont(FONT_RU_NORMAL);
    u8g2.setContrast(OLED_CONTRAST);
}

void UI_MCU_ctrl(U8G2& u8g2, const bool& enable) {
    switch (enable) {
    case 0:
        u8g2.setPowerSave(1);
        irth.sleep();
        sys_flags.UI_OFF = 1;
        // Serial.println(F("\n***SLEEP\n"));
        // delay(2000);
        if (!sys_flags.mask.background_tasks) power.sleep(SLEEP_FOREVER);
        else power.setSystemPrescaler(SLEEP_SYS_PRESCALER);
        break;
    case 1:
        power.setSystemPrescaler(DEFAULT_SYS_PRESCALER);
        u8g2.setPowerSave(0);
        irth.wake();
        Wire.setClock(CORRECT_FREQ(I2CCLK, DEFAULT_SYS_PRESCALER));
        sys_flags.UI_OFF = 0;
        // Serial.println(F("\n***WAKE\n"));
        // delay(2000);
        break;
    default: break;
    }
}

uint16_t redraw_period(const int16_t& form_id, const flags8_t& sysf) {
    if (form_id >= 0) {
        switch (form_id) {
        case MUI_VOLTAGE_FORM:  return MUI_VOLT_F_UPD_PERIOD;
        case MUI_LEVEL_FORM:    return MUI_LVL_F_UPD_PERIOD;
        case MUI_THERMO_FORM:   return MUI_TEMP_F_UPD_PERIOD;
        case MUI_STEPS_FORM:
        case MUI_DIST_FORM:
            return sysf.UUSR_DATA ? MUI_SET_HOLD_GO : MUI_STEP_F_UPD_PERIOD;
        case MUI_IRTHERMO_FORM:
            if (sysf.ECO_UPD || sysf.UUSR_DATA) return MUI_IRTH_F_UPD_PERIOD;
            break;
        case MUI_EMISS_SETTING_FORM:
            if (sysf.ECO_UPD || sysf.UUSR_DATA) return MUI_EMISS_SET_UPD_PERIOD;
            break;
        case MUI_STEPS_LEN_SETTING_FORM:
            if (sysf.ECO_UPD || sysf.UUSR_DATA) return MUI_STEP_LEN_SET_UPD_PERIOD;
            break;

            // Особые действия на этих формах ниже
        case MUI_NOISE_SETTING_FORM:
        case MUI_STEPS_RST_SETTING_FORM:
        case MUI_STEPS_CAL_SETTING_FORM:
        case MUI_HORIZON_SETTING_FORM:
            if (sysf.UUSR_DATA) return MUI_HOLD_GO_SET_UPD_PERIOD;
            break;
        default: break;
        }
        return (sysf.ECO_UPD ? MUI_HOLD_GO_SET_UPD_PERIOD : UINT16_MAX);
    } else return UINT16_MAX;
}

void tilt_select(MUIU8G2& mui, const float& a) {
    uint8_t cur_curs = mui.getCurrentCursorFocusPosition();
    if (a < -NAV_ACCEL_THRESHOLD) sys_flags.NAV_DIR = 0;
    else if (a > NAV_ACCEL_THRESHOLD) sys_flags.NAV_DIR = 1;

    if (cur_curs != sys_flags.NAV_DIR) {
        mui.gotoForm(mui.getCurrentFormId(), sys_flags.NAV_DIR);
        sys_flags.UNAVI = 1;
    }
}

#pragma region Рисование форм

uint8_t mui_hrule(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) u8g2.drawLine(0, ui->y, u8g2.getDisplayWidth(), ui->y);
    return 0;
}

uint8_t mui_symbline(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) {
        u8g2.setCursor(0, ui->y);
        for (uint8_t i = 0; i < 16; ++i) u8g2.print(F("^"));
    }
    return 0;
}

uint8_t mui_print_err_dev(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) {
        u8g2.setCursor(0, FONT_LINE_H(1));
        switch (edev) {
        case EACCEL:
            u8g2.print(F(ACCEL_NAME));
            break;
        case EIRTHERM:
            u8g2.print(F(IRTHERM_NAME));
            break;
        default: break;
        }
    }
    return 0;
}

uint8_t mui_print_voltage(mui_t* ui, uint8_t msg) {
    static float vbat;
    if (msg == MUIF_MSG_DRAW) { // см. loop() на условие, когда приходит DRAW
        if (sys_flags.UAUTO_DATA || sys_flags.UFORM) {  // обновление переменной только при автообн. или смене формы
            vbat = analogRead(A7) * (MAX_V_BATTERY / 1023);
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(vbat);
        u8g2.print(F(" В"));
    }
    return 0;
}

uint8_t mui_print_steps(mui_t* ui, uint8_t msg) {
    static uint32_t sum_step, last_step;
    if (msg == MUIF_MSG_DRAW) {
        if (sys_flags.UAUTO_DATA || sys_flags.UFORM) {  // обновление переменной только при автообн. или смене формы
            sum_step = steps.get_steps(1);
            last_step = steps.get_steps(0);
        }
        if (sys_flags.UUSR_DATA && sys_flags.UAUTO_DATA) {
            if (!sys_flags.STEPS_COUNTING) steps.finish_last_steps();
            sys_flags.STEPS_COUNTING = !sys_flags.STEPS_COUNTING;
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(last_step);
        u8g2.setCursor(ui->x, ui->y + NEXT_LINE_TIGHT + 3);
        u8g2.print(sum_step);
        if (sys_flags.STEPS_COUNTING) {
            u8g2.setCursor(u8g2.getDisplayWidth() - 28, 9);
            u8g2.print(F("Вкл."));
        }
    }
    return 0;
}

uint8_t mui_print_distance(mui_t* ui, uint8_t msg) {
    auto distSym = F("км");
    static float sum_dist, last_dist;   // расстояния в километрах
    if (msg == MUIF_MSG_DRAW) {
        if (sys_flags.UAUTO_DATA || sys_flags.UFORM) {  // обновление переменной только при автообн. или смене формы
            sum_dist = steps.get_steps(1) * 1e-5 * step_len;
            last_dist = steps.get_steps(0) * 1e-5 * step_len;
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(last_dist, 1);
        u8g2.print(distSym);
        u8g2.setCursor(ui->x, ui->y + NEXT_LINE_TIGHT + 3);
        u8g2.print(sum_dist, 1);
        u8g2.print(distSym);
    }
    return 0;
}

uint8_t mui_print_level(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) {
        if (sys_flags.UAUTO_DATA) {
            uint8_t width = u8g2.getDisplayWidth(), height = u8g2.getDisplayHeight();
            uint8_t x0 = width / 2, y0 = 12 + (height - 12) / 2;
            float k = -(a.x - zero_level * 0.0001);
            u8g2.setClipWindow(8, 14, 56, height);
            u8g2.drawLine(x0, y0, width, constrain(y0 + k * (width - x0), 11, height));
            u8g2.drawLine(x0, y0, 0, constrain(y0 + k * (x0 - width), 11, height));
            u8g2.setMaxClipWindow();
        }
    }
    return 0;
}

uint8_t mui_print_IR_temp(mui_t* ui, uint8_t msg) {
    static float irtemp;
    uint8_t cur_emiss;
    switch (msg) {
    case MUIF_MSG_FORM_START:
        cur_emiss = irth.readEmissivity() * 100;
        if (abs(cur_emiss - IRTemissivity) > 1) {   // допускаем отклонение коэфф. в 1 сотую (из-за представления в float с отбрасыванием знаков)
            irth.setEmissivity(IRTemissivity * 0.01);
            IRTemissivity = irth.readEmissivity() * 100;
        }
        break;
    case MUIF_MSG_DRAW:
        if (sys_flags.UUSR_DATA && sys_flags.UAUTO_DATA) {
            if (irth.read()) irtemp = irth.object();
            else irtemp = NAN;
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(irtemp, 1);
        u8g2.print(degCsym);
        u8g2.setCursor(ui->x, 32);
        u8g2.setFont(FONT_EN_SMALL);
        u8g2.print(F("E = "));
        u8g2.print(IRTemissivity * 0.01, 2);
        u8g2.setFont(FONT_RU_NORMAL);
        break;
    default: break;
    }
    return 0;
}

uint8_t mui_print_chip_temp(mui_t* ui, uint8_t msg) {
    static float /*tempMCU,*/ tempMLX;
    if (msg == MUIF_MSG_DRAW) {
        if (sys_flags.UAUTO_DATA || sys_flags.UFORM) {
            // tempMCU = getTemp();
            if (irth.read()) tempMLX = irth.ambient();
            else tempMLX = NAN;
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(tempMLX, 1);
        u8g2.print(degCsym);
        // u8g2.setCursor(ui->x, ui->y + NEXT_LINE_TIGHT + 2);
        // u8g2.print(tempMCU, 1);
        // u8g2.print(degCsym);
    }
    return 0;
}

uint8_t mui_handle_emiss_set(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) {
        if (sys_flags.UUSR_DATA && sys_flags.UAUTO_DATA) {
            IRTemissivity += 10;
            if (IRTemissivity > 100) IRTemissivity = 10;
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(IRTemissivity * 0.01, 2);
        u8g2.drawBox(10, 29, map(IRTemissivity, 0, 100, 0, 44), 4);
    }
    return 0;
}

uint8_t mui_handle_step_len_set(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) {
        if (sys_flags.UUSR_DATA && sys_flags.UAUTO_DATA) {
            if (sys_flags.NAV_DIR) step_len += 1;   // наклон вправо - увеличиваем
            else step_len -= 1; // наклон влево - уменьшаем
        }
        u8g2.setCursor(ui->x, ui->y);
        u8g2.print(step_len);
        u8g2.print(F(" см"));
        u8g2.drawBox(10, 29, map(step_len, 0, UINT8_MAX, 0, 44), 4);
    }
    return 0;
}

uint8_t mui_handle_hold_actions(mui_t* ui, uint8_t msg) {
    if (msg == MUIF_MSG_DRAW) {
        int16_t formid = mui.getCurrentFormId();
        char formatstr[12];
        switch (formid) {
        case MUI_HORIZON_SETTING_FORM:
            hold_user_confirmation(ui, MUI_SET_HOLD_GO, set_horizon_cb);
            break;
        case MUI_NOISE_SETTING_FORM:
            u8g2.setFont(FONT_EN_SMALL);
            sprintf_P(formatstr, PSTR(",%02d ,%02d ,%02d"), (int)(sigs.x * 100), (int)(sigs.y * 100), (int)(sigs.z * 100));
            u8g2.drawUTF8(ui->x, 32, formatstr);
            u8g2.setFont(FONT_RU_NORMAL);
            hold_user_confirmation(ui, MUI_SET_HOLD_GO, accel_noise_cb);
            break;
        case MUI_STEPS_RST_SETTING_FORM:
            hold_user_confirmation(ui, MUI_SET_HOLD_GO, rst_steps_cb);
            break;
        case MUI_STEPS_CAL_SETTING_FORM:
            hold_user_confirmation(ui, MUI_SET_HOLD_GO, cal_steps_cb);
            break;
        default: break;
        }
    }
    return 0;
}

uint8_t mui_calibrate_steps(mui_t* ui, uint8_t msg) {
    static uint32_t last_steps;
    switch (msg) {
    case MUIF_MSG_FORM_START:
        u8g2.setContrast(5);
        last_steps = steps.get_steps(1) + steps.get_steps(0);
        steps.reset_steps();
        sys_flags.STEPS_COUNTING = 1;
        sys_flags.ECO_UPD = 1;  // позволяет обновить форму по автопериоду (см. redraw_period())
        // Serial.print(F("------old thr:"));
        // Serial.println(steps.get_thr());
        break;
    case MUIF_MSG_FORM_END:
        steps.correct_thresh(STEPS_CALIB_AMT);
        // Serial.print(F("------new thr:"));
        // Serial.println(steps.get_thr());
        steps.reset_steps();
        steps.set_steps(last_steps);
        sys_flags.STEPS_COUNTING = 0;
        u8g2.setContrast(OLED_CONTRAST);
        break;
    default: break;
    }
    return 0;
}
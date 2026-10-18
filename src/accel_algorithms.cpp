#include "accel_algorithms.h"

vect3d_t calc_accel_noise(LIS3DH& accel) {
    vect3d_t sigs = { 0 };
    float xma = 0, yma = 0, zma = 0;
    for (uint8_t q = 0; q < 2; ++q) {   // считаем поочереди сначала матожидание, потом СКО
        float xwsum = 0, ywsum = 0, zwsum = 0;  // временные аккумуляторы
        for (uint8_t i = 0; i < CALC_NOISE_WS; ++i) {   // считаем столько отсчётов, сколько надо
            float rawx = FP_CONST_DIV(accel.readFloatAccelX(), COR_AX);
            float rawy = FP_CONST_DIV(accel.readFloatAccelY(), COR_AY);
            float rawz = FP_CONST_DIV(accel.readFloatAccelZ(), COR_AZ);
            switch (q) {
            case 0: // математическое ожидание
                xwsum += rawx;
                ywsum += rawy;
                zwsum += rawz;
                break;
            case 1: // СКО
                xwsum += sq(rawx - xma);
                ywsum += sq(rawy - yma);
                zwsum += sq(rawz - zma);
                break;
            default: break;
            }
            delay(1000 / SPS);
        }
        switch (q) {
        case 0:
            xma = FP_CONST_DIV(xwsum, CALC_NOISE_WS);
            yma = FP_CONST_DIV(ywsum, CALC_NOISE_WS);
            zma = FP_CONST_DIV(zwsum, CALC_NOISE_WS);
            break;
        case 1:
            sigs.x = 3 * sqrtf(FP_CONST_DIV(xwsum, CALC_NOISE_WS - 1));
            sigs.y = 3 * sqrtf(FP_CONST_DIV(ywsum, CALC_NOISE_WS - 1));
            sigs.z = 3 * sqrtf(FP_CONST_DIV(zwsum, CALC_NOISE_WS - 1));
            break;
        default: break;
        }
    }
    return sigs;
}

vect3d_t get_denoized_accel(LIS3DH& accel, const vect3d_t& sigs) {
    vect3d_t a;     // мгновенное ускорение
    vect3d_t ma;    // фильтрованное ускорение
    static vect3d_t wsum;   // сумма окна
    static vect3d_t win[WS];    // рабочее окно фильтра ускорения
    static uint8_t wcnt;    // счётчик окна
    a.x = FP_CONST_DIV(accel.readFloatAccelX(), COR_AX);
    a.y = FP_CONST_DIV(accel.readFloatAccelY(), COR_AY);
    a.z = FP_CONST_DIV(accel.readFloatAccelZ(), COR_AZ);
    wsum.x += a.x;
    wsum.y += a.y;
    wsum.z += a.z;
    ++wcnt;
    if (wcnt >= WS) wcnt = 0;
    wsum.x -= win[wcnt].x;
    wsum.y -= win[wcnt].y;
    wsum.z -= win[wcnt].z;
    win[wcnt] = a;
    ma.x = FP_CONST_DIV(wsum.x, WS);    // фильтрация (усреднение) завершена
    ma.y = FP_CONST_DIV(wsum.y, WS);
    ma.z = FP_CONST_DIV(wsum.z, WS);
    if (abs(a.x - ma.x) < sigs.x) a.x = ma.x;
    if (abs(a.y - ma.y) < sigs.y) a.y = ma.y;
    if (abs(a.z - ma.z) < sigs.z) a.z = ma.z;
    return a;
}

/* =========== Методы класса шагомера =========== */
#pragma region Методы шагомера

void Steps::reset_steps() {
    _prelim_steps = 0;
    _last_steps_cnt = 0;
    _steps_cnt = 0;
}

void Steps::correct_thresh(uint8_t calib_amount) {
    int16_t steps_err = calib_amount - _last_steps_cnt;
    if (steps_err > 2) _threshold = round(0.9 * _threshold);       // не хватает счёта, нужно уменьшить порог
    else if (steps_err < -2) _threshold = round(1.1 * _threshold); // нужно увеличить порог
    _threshold = constrain(_threshold, 5, 99);
}

void Steps::finish_last_steps() {
    _steps_cnt += _last_steps_cnt;
    _last_steps_cnt = 0;
}

bool Steps::tick(const float& aabs) {
    constexpr uint16_t Tmin = 1000 / STEPS_MAX_FREQ;    // минимальный период шага, мс
    constexpr uint16_t Tmax = 1000 / STEPS_MIN_FREQ;    // макс. период шага, мс
    state st = _FSMstate;
    switch (_FSMstate) {
    case IDLE:
        if (aabs > (1 + _threshold * 0.01)) _FSMstate = FIRST_PEAK;
        break;
    case FIRST_PEAK:
        if (aabs < (1 - _threshold * 0.01)) _FSMstate = SEC_PEAK;
        break;
    case SEC_PEAK:
        if (aabs > 1) {
            ++_prelim_steps;
            _fast_invalid_flag = 0;
            _FSMstate = IDLE;
            // Serial.println(F("+1 step"));
        }
        break;
    default:
        _FSMstate = IDLE;
        break;
    }
    uint16_t cur_ms = millis();
    bool state_changed = _FSMstate != st;
    if (state_changed) {
        if (_FSMstate == FIRST_PEAK) {
            if (cur_ms - _step_start_ms < Tmin) {   // слишком быстро трясём
                _FSMstate = IDLE;
                if (!_fast_invalid_flag) {
                    _fast_invalid_flag = 1;
                    _fast_invalid_ms = cur_ms;
                } else if (cur_ms - _fast_invalid_ms > Tmax) {  // игнорируем счёт быстрых шагов в течение макс. времени, потом сбрасываем предвар.счёт
                    _prelim_steps = 0;
                    _fast_invalid_flag = 0;
                }
                // Serial.println(F("too fast"));
            } else if (_prelim_steps >= 5) {
                _last_steps_cnt += _prelim_steps;
                _prelim_steps = 0;
            }
            _step_start_ms = cur_ms;
        }
    } else if (_FSMstate != IDLE && cur_ms - _step_start_ms > Tmax) {   // слишком медленно
        _FSMstate = IDLE;
        _prelim_steps = 0;
        _fast_invalid_flag = 0;
        // Serial.println(F("too slow"));
    }
    return state_changed;
}
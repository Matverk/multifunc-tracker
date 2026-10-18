#pragma once
#include <Arduino.h>
#include "types_defines.h"
#include <SparkFunLIS3DH.h>

/// @brief Рассчитывает среднеквадратическое отклонение шума по 3-м осям акселерометра. Долгая функция, блокирует выполнение
/// @param accel экземпляр класса
/// @return значения 3*СКО по каждой оси (см. тип структуры)
vect3d_t calc_accel_noise(LIS3DH& accel);

/// @brief Считает сглаженное кажущееся ускорение с акселерометра по 3 осям
/// @param accel экземпляр класса
/// @param sigs значения 3*СКО по каждой оси
/// @return значения ускорения в ед. g
vect3d_t get_denoized_accel(LIS3DH& accel, const vect3d_t& sigs);


/// @brief Класс для подсчёта шагов
class Steps {
public:
    Steps() {
        _threshold = STEPS_THR * 100;
        _prelim_steps = 0;
        _last_steps_cnt = 0;
        _steps_cnt = 118435;
        _fast_invalid_flag = 0;
        _step_start_ms = 0;
        _FSMstate = IDLE;
    };
    uint8_t get_thr() { return _threshold; }

    /// @brief 
    /// @param total `1`: выбрать суммарный счётчик, `0`: последний счётчик
    /// @return число шагов на счётчике
    uint32_t get_steps(const bool& total) { return total ? _steps_cnt : _last_steps_cnt; }

    /// @brief Устанавливает суммарный счётчик на нужное число шагов
    /// @param stps число шагов
    void set_steps(uint32_t stps) { _steps_cnt = stps; }

    /// @brief Сбрасывает счётчики шагов
    void reset_steps();

    /// @brief Пересчитать порог ускорения. Для коррекции использует счётчик последнего отрезка записи (не суммарный и не предварительный)
    /// @param calib_amount истинное число шагов
    void correct_thresh(uint8_t calib_amount = STEPS_CALIB_AMT);

    /// @brief Завершает последний отрезок записи, прибавляя число шагов в нём к суммарному счётчику
    void finish_last_steps();

    /// @brief Обновляет состояние для подсчёта. Вызывать в `loop()`
    /// @param aabs модуль текущего ускорения, ед. g
    /// @return `1`, если состояние изменилось
    bool tick(const float& aabs);

private:
    uint8_t _threshold;         // динамический порог ускорения в сотых долях g. Например, `_threshold = 42 <=>` порог: (1 +- 0,42)
    uint32_t _last_steps_cnt;   // число шагов в последнем отрезке записи
    uint32_t _steps_cnt;        // суммарное число шагов
    uint16_t _step_start_ms;    // время начала шага
    uint16_t _fast_invalid_ms;  // время начала неправильных шагов
    uint8_t _fast_invalid_flag; // флаг неправильных шагов
    uint8_t _prelim_steps : 4;  // предварительные шаги для фильтрации

    // состояние конечного автомата алгоритма
    enum state {
        IDLE,       // нет шагов, ожидание появления новых
        FIRST_PEAK, // 1 пик был, ждём второй
        SEC_PEAK    // 2 пик (отрицательный) был, ждём нуля
    } _FSMstate : 4;
};
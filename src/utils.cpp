#include "utils.h"

uint16_t readVcc(uint16_t ref1v1 = 1100) {
    uint8_t muxt = ADMUX;
#if defined(__AVR_ATmega32U4__) || defined(__AVR_ATmega1280__) || defined(__AVR_ATmega2560__)
    ADMUX = _BV(REFS0) | _BV(MUX4) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
#elif defined(__AVR_ATtiny24__) || defined(__AVR_ATtiny44__) || defined(__AVR_ATtiny84__)
    ADMUX = _BV(MUX5) | _BV(MUX0);
#elif defined(__AVR_ATtiny25__) || defined(__AVR_ATtiny45__) || defined(__AVR_ATtiny85__)
    ADMUX = _BV(MUX3) | _BV(MUX2);
#else
    ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
#endif
    delay(1);
    ADCSRA |= _BV(ADSC);
    while (bit_is_set(ADCSRA, ADSC));
    uint16_t vcc = ref1v1 * 1023ul / ADC;
    ADMUX = muxt;
    return vcc;
}

float getTemp() {
    uint8_t muxt = ADMUX;
    float t;
    // The internal temperature has to be used with the internal reference of 1.1V
    // Channel 8 can not be selected with the analogRead function
    ADMUX = (_BV(REFS1) | _BV(REFS0) | _BV(MUX3));  // Set the internal reference and mux
    ADCSRA |= _BV(ADEN);    // enable the ADC
    delay(10);              // wait for voltages to become stable
    ADCSRA |= _BV(ADSC);    // Start the ADC
    while (bit_is_set(ADCSRA, ADSC));   // Detect end-of-conversion
    t = FP_CONST_DIV(ADCW - 290, 1.22);  // The offset of 324.31 could be wrong. It is just an indication
    ADMUX = muxt;
    return t;   // The returned temperature is in degrees Celsius
}

uint8_t fuse_get(const uint16_t& address) {
    uint8_t data;
    asm volatile
        (
            "sts %[spmreg], %[spmcfg]   \n\t"
            "lpm %[data], Z             \n\t"

            : [data] "=r" (data)
            : [spmreg] "i" (_SFR_MEM_ADDR(SPMCSR)),
            [spmcfg] "r" ((1 << SPMEN) | (1 << BLBSET)),
            "z" (address)
            );
    return data;
}

#if defined(AVR)
static volatile uint16_t _ovf_count = 0;
ISR(TIMER1_OVF_vect) {
    _ovf_count++;
}
#elif defined(ESP8266) || defined(ESP32)
static volatile uint32_t _count = 0;
#else
#error "No benchmark implementation for given platform"
#endif

void benchBegin() {
#if defined(AVR)
    TCCR1A = TCCR1B = TCNT1 = _ovf_count = 0;  // Сброс таймера
    TIFR1 |= (1 << TOV1);
    TIMSK1 = (1 << TOIE0);  // Прерывание переполнения
    TCCR1B = (1 << CS10);   // Старт таймера
#elif defined(ESP8266) || defined(ESP32)
    _count = ESP.getCycleCount();
#endif
}

float benchEnd() {
#if defined(AVR)
    TCCR1B = 0;                                // остановить таймер
    uint32_t count = TCNT1 - 2;                // минус два такта на действия
    count += ((uint32_t)_ovf_count * 0xFFFF);  // с учетом переполнений
#elif defined(ESP8266) || defined(ESP32)
    uint32_t count = ESP.getCycleCount() - _count;
#endif
    float us = count * (float)(1000000.0 / (F_CPU >> (CLKPR & 0xf)));
    return us;
}

#if defined(AVR)
extern unsigned int __bss_end;
extern unsigned int __heap_start;
extern void* __brkval;
#endif

size_t getFreeHeap() {
#if defined(AVR)
    int i;
    return ((int)__brkval == 0) ? ((int)&i - (int)&__bss_end) : ((int)&i - (int)__brkval);
#elif defined(ESP8266) || defined(ESP32)
    return ESP.getFreeHeap();
#else
#error "No free heap implementation for given platform"
#endif
}
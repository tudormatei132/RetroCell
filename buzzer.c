#include "buzzer.h"

void buzzer_set_frequency(int freq) {

    if (freq < 31) {
        TCCR2B = 0;
        TCCR2A &= ~(1 << COM2B0);
        PORTD &= ~(1 << PD3);
        return;
    }

    uint32_t ocr = 0;
    uint8_t prescaler_bits = 0;

    if (freq >= 4000) {
        prescaler_bits = (1 << CS21);
        ocr = (F_CPU / (2UL * 8 * freq)) - 1;
    } else if (freq >= 500) {
        prescaler_bits = (1 << CS22);
        ocr = (F_CPU / (2UL * 64 * freq)) - 1;
    } else if (freq >= 125) {
        prescaler_bits = (1 << CS22) | (1 << CS21);
        ocr = (F_CPU / (2UL * 256 * freq)) - 1;
    } else {
        prescaler_bits = (1 << CS22) | (1 << CS21) | (1 << CS20);
        ocr = (F_CPU / (2UL * 1024 * freq)) - 1;
    }

    if (ocr > 255) ocr = 255;

    OCR2A = (uint8_t)ocr;
    OCR2B = (uint8_t)ocr;  // OCR2B must be <= OCR2A for toggle to work
    TCCR2B = prescaler_bits;
    TCCR2A |= (1 << COM2B0);
}

void buzzer_stop() {
    TCCR2A &= ~(1 << COM2B0);
    PORTD &= ~(1 << PD3);
}

void buzzer_start() {
    TCCR2A |= (1 << COM2B0);
}

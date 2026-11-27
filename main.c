#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

int main(void) {
    DDRB |= (1 << PB0);          // PB0 출력
    while (1) {
        PORTB ^= (1 << PB0);     // LED 토글
        _delay_ms(500);
    }
}

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "lcd.h"

#define STEPS_PER_CASH 10            // 10걸음당 1캐시 (테스트용)

volatile uint8_t step_flag = 0;      // ISR -> main 전달용 플래그

// 외부 인터럽트 0 (PD0): ISR은 플래그만 세우고 즉시 종료
ISR(INT0_vect) {
    step_flag = 1;
}

static void show_status(uint16_t steps, uint16_t cash) {
    lcd_goto(0, 6);
    lcd_print_num(steps, 4);
    lcd_goto(1, 6);
    lcd_print_num(cash, 4);
}

int main(void) {
    uint16_t steps = 0;
    uint16_t cash  = 0;

    DDRB  |= (1 << PB0) | (1 << PB1); // PB0: 걸음 LED, PB1: 캐시 적립 LED
    DDRD  &= ~(1 << PD0);             // PD0 입력
    PORTD |=  (1 << PD0);             // 내부 풀업

    EICRA = (1 << ISC01);             // INT0 하강 에지
    EIMSK = (1 << INT0);              // INT0 활성화

    lcd_init();
    lcd_goto(0, 0); lcd_print("STEP:");
    lcd_goto(1, 0); lcd_print("CASH:");
    show_status(steps, cash);

    sei();                            // 전역 인터럽트 허용

    while (1) {
        if (step_flag) {
            _delay_ms(20);            // 디바운스
            step_flag = 0;
            steps++;
            PORTB ^= (1 << PB0);

            if (steps % STEPS_PER_CASH == 0) {
                cash++;
                PORTB |= (1 << PB1);
                _delay_ms(300);
                PORTB &= ~(1 << PB1);
            }
            show_status(steps, cash); // 무거운 LCD 출력은 메인 루프에서
        }
    }
}

#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#define STEPS_PER_CASH 10            // 10걸음당 1캐시 (테스트용)

volatile uint8_t step_flag = 0;      // ISR -> main 전달용 플래그

// 외부 인터럽트 0 (PD0): 걸음 입력. ISR은 플래그만 세우고 바로 종료
ISR(INT0_vect) {
    step_flag = 1;
}

int main(void) {
    uint16_t steps = 0;
    uint16_t cash  = 0;

    DDRB  |= (1 << PB0) | (1 << PB1); // PB0: 걸음 LED, PB1: 캐시 적립 LED
    DDRD  &= ~(1 << PD0);             // PD0 입력
    PORTD |=  (1 << PD0);             // 내부 풀업 -> 평소 HIGH, 누르면 LOW

    EICRA = (1 << ISC01);             // INT0 하강 에지(눌리는 순간)에서 인터럽트
    EIMSK = (1 << INT0);              // INT0 활성화
    sei();                            // 전역 인터럽트 허용

    while (1) {
        if (step_flag) {
            _delay_ms(20);            // 채터링 방지(디바운스)
            step_flag = 0;
            steps++;
            PORTB ^= (1 << PB0);      // 걸음마다 LED 토글

            if (steps % STEPS_PER_CASH == 0) {
                cash++;
                PORTB |= (1 << PB1);  // 캐시 적립 알림
                _delay_ms(300);
                PORTB &= ~(1 << PB1);
            }
        }
    }
}

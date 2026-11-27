#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "lcd.h"

#define STEPS_PER_CASH 10     // 10걸음당 1캐시
#define GOAL_STEPS     30     // 목표 걸음 (테스트용)

volatile uint8_t step_flag = 0;   // INT0 -> main
volatile uint8_t sec_flag  = 0;   // Timer1 1초 tick -> main

// 외부 인터럽트 0 (PD0): 걸음 입력
ISR(INT0_vect) {
    step_flag = 1;
}

// Timer1 비교일치 A: 정확히 1초마다 발생
ISR(TIMER1_COMPA_vect) {
    sec_flag = 1;
}

// Timer1: CTC 모드, 1초 주기
// 16MHz / 256(분주) = 62,500Hz -> 62,500카운트 = 1초 -> OCR1A = 62500 - 1
static void timer1_init(void) {
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) | (1 << CS12);  // CTC(TOP=OCR1A), 분주 256
    OCR1A  = 62499;
    TIMSK |= (1 << OCIE1A);               // 비교일치 A 인터럽트 허용
}

// 부저: Timer0 CTC + OC0(PB4) 토글로 약 1kHz 구형파 출력
// f = 16MHz / (2 * 64 * (1 + 124)) = 1000Hz
static void buzzer_on(void) {
    OCR0  = 124;
    TCCR0 = (1 << WGM01) | (1 << COM00) | (1 << CS02); // CTC, OC0 토글, 분주 64
}

static void buzzer_off(void) {
    TCCR0 = 0;                // 타이머 정지 + OC0 연결 해제
    PORTB &= ~(1 << PB4);
}

static void show_status(uint16_t steps, uint16_t cash) {
    lcd_goto(0, 6);
    lcd_print_num(steps, 4);
    lcd_goto(1, 6);
    lcd_print_num(cash, 4);
}

static void show_time(uint16_t sec) {
    lcd_goto(0, 11);
    lcd_print_num(sec / 60, 2);   // 분
    lcd_data(':');
    lcd_print_num(sec % 60, 2);   // 초
}

int main(void) {
    uint16_t steps = 0;
    uint16_t cash  = 0;
    uint16_t elapsed = 0;          // 활동 시간(초)
    uint8_t  goal_done = 0;

    DDRB  |= (1 << PB0) | (1 << PB1) | (1 << PB4); // 걸음 LED, 캐시 LED, 부저
    DDRD  &= ~(1 << PD0);
    PORTD |=  (1 << PD0);          // 내부 풀업

    EICRA = (1 << ISC01);          // INT0 하강 에지
    EIMSK = (1 << INT0);

    lcd_init();
    lcd_goto(0, 0); lcd_print("STEP:");
    lcd_goto(1, 0); lcd_print("CASH:");
    show_status(steps, cash);
    show_time(elapsed);

    timer1_init();
    sei();

    while (1) {
        // 1) 걸음 처리
        if (step_flag) {
            _delay_ms(20);         // 디바운스
            step_flag = 0;
            steps++;
            PORTB ^= (1 << PB0);

            if (steps % STEPS_PER_CASH == 0) {
                cash++;
                PORTB |= (1 << PB1);   // 캐시 LED ON (다음 1초 tick에 OFF)
            }
            if (!goal_done && steps >= GOAL_STEPS) {
                goal_done = 1;
                lcd_goto(1, 11); lcd_print("GOAL!");
                buzzer_on();           // 다음 1초 tick에 OFF
            }
            show_status(steps, cash);
        }

        // 2) 1초 처리 (블로킹 delay 없이 시간 기반으로 끄기)
        if (sec_flag) {
            sec_flag = 0;
            elapsed++;
            show_time(elapsed);
            PORTB &= ~(1 << PB1);      // 캐시 LED OFF
            buzzer_off();
        }
    }
}

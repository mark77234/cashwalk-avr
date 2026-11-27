#include <avr/io.h>
#include "uart.h"

// USART0: TXD0 = PE1, RXD0 = PE0
// 9600bps, 8비트 데이터, 패리티 없음, 정지비트 1 (8N1)
// UBRR = F_CPU / (16 * BAUD) - 1 = 16,000,000 / (16 * 9600) - 1 = 103.17 -> 103 (오차 0.2%)
#define BAUD      9600
#define UBRR_VAL  ((F_CPU / (16UL * BAUD)) - 1)

void uart_init(void) {
    UBRR0H = (uint8_t)(UBRR_VAL >> 8);
    UBRR0L = (uint8_t)UBRR_VAL;
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0); // 수신/송신 활성, 수신완료 인터럽트
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);               // 8비트 데이터, 1 정지비트
}

void uart_putc(char c) {
    while (!(UCSR0A & (1 << UDRE0)));   // 송신 버퍼가 빌 때까지 대기
    UDR0 = c;
}

void uart_puts(const char *s) {
    while (*s) uart_putc(*s++);
}

// 지역 배열 대신 static 버퍼 사용 (SimulIDE 스택 프레임 문제 회피)
void uart_put_num(uint16_t num, uint8_t width) {
    static char buf[6];
    uint8_t i = 5;
    buf[5] = '\0';
    do {
        buf[--i] = '0' + (num % 10);
        num /= 10;
    } while (num && i > 0);
    while ((5 - i) < width && i > 0) buf[--i] = '0';
    uart_puts(&buf[i]);
}

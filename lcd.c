#include <avr/io.h>
#include <util/delay.h>
#include "lcd.h"

// HD44780 16x2, 8비트 모드
// 데이터 D0~D7 -> PORTA (범용 I/O, 특수기능 핀과 충돌 없음)
// RS -> PC0, E -> PC2, RW -> GND(쓰기 전용)
#define LCD_DATA_PORT PORTA
#define LCD_DATA_DDR  DDRA
#define LCD_CTRL_PORT PORTC
#define LCD_CTRL_DDR  DDRC
#define LCD_RS PC0
#define LCD_E  PC2

static void lcd_pulse(void) {
    LCD_CTRL_PORT |=  (1 << LCD_E);   // E HIGH
    _delay_us(1);
    LCD_CTRL_PORT &= ~(1 << LCD_E);   // E 하강 에지에서 LCD가 데이터 래치
}

static void lcd_write(uint8_t value, uint8_t rs) {
    if (rs) LCD_CTRL_PORT |=  (1 << LCD_RS);  // RS=1: 문자 데이터
    else    LCD_CTRL_PORT &= ~(1 << LCD_RS);  // RS=0: 명령
    LCD_DATA_PORT = value;
    lcd_pulse();
    _delay_us(50);                    // 일반 명령 실행 시간(약 40us)
}

void lcd_cmd(uint8_t cmd) {
    lcd_write(cmd, 0);
    if (cmd <= 0x02) _delay_ms(2);    // Clear/Home은 약 1.52ms 필요
}

void lcd_data(uint8_t data) {
    lcd_write(data, 1);
}

void lcd_init(void) {
    LCD_DATA_DDR  = 0xFF;                          // PORTA 전부 출력
    LCD_CTRL_DDR |= (1 << LCD_RS) | (1 << LCD_E);  // PC0, PC2 출력
    _delay_ms(50);                                 // 전원 인가 후 안정화 대기
    lcd_cmd(0x38);   // Function set: 8비트, 2줄, 5x8 폰트
    lcd_cmd(0x0C);   // Display ON, 커서 OFF
    lcd_cmd(0x01);   // 화면 지우기
    lcd_cmd(0x06);   // Entry mode: 오른쪽으로 커서 이동
}

void lcd_goto(uint8_t row, uint8_t col) {
    lcd_cmd(0x80 | ((row ? 0x40 : 0x00) + col));   // DDRAM 주소 설정
}

void lcd_print(const char *s) {
    while (*s) lcd_data(*s++);
}

// 숫자를 width 자리로 0을 채워 출력 (sprintf 없이 → 코드 크기 절약)
void lcd_print_num(uint16_t num, uint8_t width) {
    static char buf[6];
    uint8_t i = 5;
    buf[5] = '\0';
    do {
        buf[--i] = '0' + (num % 10);
        num /= 10;
    } while (num && i > 0);
    while ((5 - i) < width && i > 0) buf[--i] = '0';
    lcd_print(&buf[i]);
}

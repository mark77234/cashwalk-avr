MCU = atmega64
CFLAGS = -mmcu=$(MCU) -DF_CPU=16000000UL -Os -Wall
SRC = main.c lcd.c uart.c

all: main.hex

main.elf: $(SRC) lcd.h uart.h
	avr-gcc $(CFLAGS) -o $@ $(SRC)

main.hex: main.elf
	avr-objcopy -O ihex -R .eeprom $< $@

clean:
	rm -f main.elf main.hex

MCU = atmega64

all: main.hex

main.elf: main.c
	avr-gcc -mmcu=$(MCU) -Os -Wall -o $@ $<

main.hex: main.elf
	avr-objcopy -O ihex -R .eeprom $< $@

clean:
	rm -f main.elf main.hex

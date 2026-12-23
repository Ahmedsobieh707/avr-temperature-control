MCU := atmega32
CC := avr-gcc
OBJCOPY := avr-objcopy
CFLAGS := -mmcu=$(MCU) -Os -Wall -Wextra

.PHONY: all clean
all: build/transmitter.hex build/receiver.hex

build/transmitter.elf: $(wildcard Medo_Transm/*.c Medo_Transm/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) -DF_CPU=16000000UL -IMedo_Transm "Medo_Transm/temperature meter.c" Medo_Transm/ADC_driver.c Medo_Transm/DIO.c -o $@

build/receiver.elf: $(wildcard Sob/Sob/*.c Sob/Sob/*.h)
	mkdir -p build
	$(CC) $(CFLAGS) -ISob/Sob "Sob/Sob/temperature meter.c" Sob/Sob/LCD.c Sob/Sob/DIO.c -o $@

build/%.hex: build/%.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

clean:
	rm -rf build

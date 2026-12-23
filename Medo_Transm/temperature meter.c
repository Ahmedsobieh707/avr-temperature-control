#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <stdint.h>
#include <util/delay.h>
#include "ADC_driver.h"

/* 0..99 are valid display values. 0xff signals an out-of-range input. */
#define INVALID_TEMPERATURE 0xff
#define SEGMENT_DASH 0x40

static const uint8_t segments[10] = {
    0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f
};

static void UART_init(uint32_t baud_rate)
{
    uint16_t divisor = (uint16_t)(F_CPU / (baud_rate * 8UL) - 1UL);
    UCSRA = (1 << U2X);
    UCSRB = (1 << TXEN);
    UCSRC = (1 << URSEL) | (1 << UCSZ0) | (1 << UCSZ1);
    UBRRH = divisor >> 8;
    UBRRL = divisor;
}

static void UART_sendByte(uint8_t value)
{
    while (!(UCSRA & (1 << UDRE))) {
        /* Wait for the transmit buffer. */
    }
    UDR = value;
}

int main(void)
{
    ADC_vinit();
    UART_init(9600);
    DDRC = 0xff;
    DDRB = 0xff;

    for (;;) {
        uint16_t temperature = ADC_u16Read() / 4U;
        if (temperature > 99U) {
            UART_sendByte(INVALID_TEMPERATURE);
            PORTC = SEGMENT_DASH;
            PORTB = SEGMENT_DASH;
        } else {
            UART_sendByte((uint8_t)temperature);
            PORTC = segments[temperature / 10U];
            PORTB = segments[temperature % 10U];
        }
        /* Leave enough time for the receiver to update its LCD. */
        _delay_ms(200);
    }
}

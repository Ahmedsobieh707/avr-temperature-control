#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <stdint.h>
#include "LCD.h"

/* Timer1 runs at F_CPU / 1024. The timeout is approximately one second. */
#define UART_TIMEOUT_TICKS ((uint16_t)(F_CPU / 1024UL))
static uint16_t last_rx_tick;

static void UART_init(uint32_t baud_rate)
{
    uint16_t divisor = (uint16_t)(F_CPU / (baud_rate * 8UL) - 1UL);
    UCSRA = (1 << U2X);
    UCSRB = (1 << RXEN);
    UCSRC = (1 << URSEL) | (1 << UCSZ0) | (1 << UCSZ1);
    UBRRH = divisor >> 8;
    UBRRL = divisor;
}

static void timeout_timer_init(void)
{
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    TCCR1B = (1 << CS12) | (1 << CS10);
    last_rx_tick = TCNT1;
}

static uint8_t UART_receive(uint8_t *value)
{
    uint8_t status;
    for (;;) {
        status = UCSRA;
        if (status & (1 << RXC)) {
            *value = UDR;
            if (status & ((1 << FE) | (1 << DOR))) return 0;
            last_rx_tick = TCNT1;
            return 1;
        }
        if ((uint16_t)(TCNT1 - last_rx_tick) >= UART_TIMEOUT_TICKS) {
            last_rx_tick = TCNT1;
            return 0;
        }
    }
}

static void outputs_off(void)
{
    PORTA &= ~0x0f;
    /* Disconnect the PWM compare output and drive its pin low. */
    TCCR0 = 0;
    OCR0 = 0;
    PORTB &= ~(1 << PB3);
    DDRB |= (1 << PB3);
}

static void PWM0(uint8_t speed)
{
    OCR0 = speed;
    TCNT0 = 0;
    TCCR0 = (1 << WGM00) | (1 << WGM01) | (1 << COM01)
          | (1 << CS01) | (1 << CS00);
    DDRB |= (1 << PB3);
}

static void apply_control(uint8_t temperature)
{
    uint8_t speed;
    PORTA &= ~0x0f;
    if (temperature < 25) {
        PORTA |= (1 << PA2);
        speed = 150;
    } else {
        PORTA |= (1 << PA0);
        if (temperature < 30) speed = 25;
        else if (temperature < 35) speed = 100;
        else if (temperature < 40) speed = 150;
        else speed = 250;
    }
    PWM0(speed);
}

static void display_temperature(uint8_t temperature)
{
    LCD_movecursor(1, 13);
    LCD_vSend_char(temperature < 10 ? ' ' : '0' + temperature / 10);
    LCD_vSend_char('0' + temperature % 10);
    LCD_vSend_char(0xdf);
    LCD_vSend_char('c');
}

int main(void)
{
    uint8_t temperature, last = 0xff, fault = 0;
    outputs_off();
    DDRA |= 0x0f;
    DIO_vsetPINDir('D', 0, 0);
    UART_init(9600);
    timeout_timer_init();
    LCD_vInit();
    LCD_vSend_string("temperature=");

    for (;;) {
        if (!UART_receive(&temperature) || temperature > 99) {
            outputs_off();
            if (!fault) {
                LCD_clearscreen();
                LCD_vSend_string("Input fault");
                LCD_movecursor(2, 1);
                LCD_vSend_string("Outputs off");
                fault = 1;
            }
            continue;
        }
        apply_control(temperature);
        if (fault) {
            LCD_clearscreen();
            LCD_vSend_string("temperature=");
            fault = 0;
            last = 0xff;
        }
        if (temperature != last) {
            display_temperature(temperature);
            last = temperature;
        }
    }
}

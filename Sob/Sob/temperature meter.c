
#define F_CPU 16000000UL
#include <avr/io.h>
#include "LCD.h"
unsigned short temperatue;

void UART_init(unsigned long   baud_rate)
{
	unsigned short   ubrr_value = 0;

	UCSRA = (1<<U2X);

	UCSRB = (1<<RXEN) | (1<<TXEN);

	UCSRC = (1<<URSEL) | (1<<UCSZ0) | (1<<UCSZ1);

	/* Calculate the UBRR register value */
	ubrr_value = (unsigned short  )(((F_CPU / (baud_rate * 8UL))) - 1);

	/* First 8 bits from the BAUD_PRESCALE inside UBRRL and last 4 bits in UBRRH*/
	UBRRH = ubrr_value>>8;
	UBRRL = ubrr_value;
}


unsigned char UART_recieveByte(void)
{
	while (!(UCSRA & (1 << RXC)));

    return UDR;
}


void PWM0(unsigned char speed){

 ///Fast PWM mode
 TCCR0 |=(1<<WGM00);
 TCCR0 |=(1<<WGM01);
 ///Prescaler 64
 TCCR0 |=(1<<CS00);
 TCCR0 |=(1<<CS01);
 TCCR0 &=~(1<<CS02);
 ///NON inverting mode "OC0"
 TCCR0 |=(1<<COM01);
 TCCR0 &=~(1<<COM00);

 ///Max Duty(MAX speed)
 TCNT0=0 ;
 OCR0=speed;

 DDRB |=(1<<PB3);

}



int main(void)
{





	UART_init(9600);

	DIO_vsetPINDir('D',0,1);
	DIO_vsetPINDir('D',1,1);
	LCD_vInit();
    LCD_vSend_string("temperature=");




    // 1. Setup PA0, PA1, PA2, PA3 as OUTPUT (Direction Register)
    // Setting bits 0, 1, 2, 3 in DDRA to 1
    DDRA |= (1 << PA0) | (1 << PA1) | (1 << PA2) | (1 << PA3);

    // 2. Write LOGIC_LOW to PA0, PA1, PA2, PA3 (Port Register)
    // Clearing bits 0, 1, 2, 3 in PORTA to 0
    PORTA &= ~((1 << PA0) | (1 << PA1) | (1 << PA2) | (1 << PA3));





    while(1)
    {
		
        temperatue=UART_recieveByte();
		
		if(temperatue<10)
		{
			LCD_movecursor(1,13);
			LCD_vSend_char(30);
			LCD_vSend_char((temperatue%10)+48);
			LCD_vSend_char(0xDF);
			LCD_vSend_char('c');
		}
		else if( temperatue<100)
		{
		LCD_movecursor(1,13);
		LCD_vSend_char((temperatue/10)+48);
		LCD_vSend_char((temperatue%10)+48);
		LCD_vSend_char(0XDF);
		LCD_vSend_char('c');
		
			if(temperatue<20)
			{
				DIO_write('D',1,1);


			}
			else if (temperatue>30)
			{
				DIO_write('D',0,1);
			}
			else
			{
				DIO_write('D',0,0);
				DIO_write('D',1,0);
			}
		}		
		else
		{
		
		}
		




	         	if (temperatue < 25 ){

	         		PORTA &= ~((1 << PA0) | (1 << PA1)); ///cooler is off
	         		PORTA |= (1 << PA2);  ///Heater is on
	         		PORTA &= ~(1 << PA3);

	         		PWM0( 150 );

		        }

				else if (temperatue >= 25 && temperatue < 30)
				{
					PORTA |= (1 << PA0);  ///Cooler is on
					PORTA &= ~(1 << PA1);
					PORTA &= ~((1 << PA2) | (1 << PA3)); ///heater is off
					 PWM0( 25);
				}

				else if (temperatue >= 30 && temperatue < 35)
				{
					PORTA |= (1 << PA0);///Cooler is on
					PORTA &= ~(1 << PA1);
					PORTA &= ~((1 << PA2) | (1 << PA3)); ///heater is off
				    PWM0( 100);
				}

				else if (temperatue >= 35 && temperatue < 40)
				{
					PORTA |= (1 << PA0);///Cooler is on
					PORTA &= ~(1 << PA1);
					PORTA &= ~((1 << PA2) | (1 << PA3)); ///heater is off
				    PWM0( 150);
				}

				else
				{
					PORTA |= (1 << PA0);///Cooler is on
					PORTA &= ~(1 << PA1);
					PORTA &= ~((1 << PA2) | (1 << PA3)); ///heater is off
			    	 PWM0( 250);
				}






















    }
}

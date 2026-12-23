

#include <avr/io.h>
#include "ADC_driver.h"

char read_val;
unsigned short temperatue;


void UART_init(unsigned long  baud_rate)
{
	unsigned short  ubrr_value = 0;

	UCSRA = (1<<U2X);

	UCSRB = (1<<RXEN) | (1<<TXEN);


	UCSRC = (1<<URSEL) | (1<<UCSZ0) | (1<<UCSZ1);

	/* Calculate the UBRR register value */
	ubrr_value = (unsigned short )(((F_CPU / (baud_rate * 8UL))) - 1);

	/* First 8 bits from the BAUD_PRESCALE inside UBRRL and last 4 bits in UBRRH*/
	UBRRH = ubrr_value>>8;
	UBRRL = ubrr_value;
}


void UART_sendByte(const unsigned char data)
{

	while (!(UCSRA & (1 << UDRE)));{}


	UDR = data;

}


unsigned char  numbers[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};


void SevenSeg_Init(void) {
	    DDRC = 0xFF; // بورت الشاشة الأولى
	    DDRB = 0xFF; // بورت الشاشة الثانية
	}




int main(void)
{

        ADC_vinit();
        UART_init(9600);
        SevenSeg_Init();

		unsigned char  ten = 0;
	    unsigned char  one = 0;



    while(1)
    {
		
        temperatue=(ADC_u16Read()*0.25);

        UART_sendByte(temperatue);

		 ten = temperatue / 10;
		 one = temperatue % 10;

		         // عرض الأرقام بشكل "ثابت" (مش محتاج تبديل ولا Delay)
		 PORTC = numbers[ten]; // العشرات ثابتة على PORTC
		 PORTB = numbers[one]; // الآحاد ثابتة على PORTD

		
    }
}

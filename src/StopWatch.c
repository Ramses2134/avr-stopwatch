#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#define TRUE 1
#define FALSE 0

#define F_PCU 16000000UL   							//if not made in setting, if written here this has higher priority


typedef unsigned char bool ;

void display_Digit(int digit, int j) ;
void display_Digits() ;

volatile signed int hours = 0 ;						//volatile as it's used in the ISR so it's not erased by the compiler
volatile signed int minutes = 0 ;
volatile signed int seconds = 0 ;

bool CountUP = TRUE ;								//TRUE is CountUp
bool stop = FALSE ;


void pins_INIT()
{
	DDRB = 0;										//PB Input
	PORTB = 0xFF ;									//All Internal Pullup

	DDRD |= (1<<0) | (1<<4) | (1<<5) ;				//PD0 PD4 PD5 Output
	DDRC |= (1<<6) ;								//Added LED if multiple buttons pressed
	DDRD &=~ (0b11<<2) ;							//PD2 PD3 Input
	PORTD = 0 ;										//First All zero
	PORTD |= (1<<2) ;								//Internal Pullup PD2

	DDRA |= 0x2F ;									//PA0->PA5 Output, Control 7 Segments			CHECK
	PORTA = 0 ;										//Zero First

	DDRC |= 0xF ;									//Output For first 4 pins to the decoder
	PORTC |= 0xF ;									//Like zero as this is common anode

	MCUCR |= (1<<ISC01) ;							//Falling Edge on INT0 interrupt
	MCUCR |= (1<<ISC11) | (1<<ISC10) ;				//Rising Edge on INT1 interrupt as it's Pull down
	MCUCSR &=~ (1<<6) ;								//Falling Edge on INT2 interrupt

	GICR |= (1<<INT0) | (1<<INT1) | (1<<INT2) ;		//Mask interrupt enable INT0, INT1 and INT2
}

void Timers_INIT()
{
	TCCR1B |= (1<<WGM12) | (1<<CS12) | (1<<CS10) ;	//CTC OCR1A, and PSC 1024
	TIMSK |= (1 << OCIE1A) ;						//Enable CTC A Interrupt
	OCR1A = 15625 ;									//18Mhz/1024 -1
	TCNT1 = 0 ;

	TCCR0 |= (1<<CS02) | (1<<CS00) ;				//TM0 PSC 1024
	TCCR0 |= (1<<WGM01)  ;
	TIMSK |= (1<<OCIE0) ;							//Enable Timer 0 overflow Interrupt
	OCR0 = 156 ;
}


ISR(TIMER1_COMPA_vect)
{
	if(CountUP)
	{
		seconds++ ;
		if(seconds == 60)
		{
			seconds = 0 ;
			minutes++ ;
			if(minutes == 60)
			{
				minutes = 0 ;
				hours++ ;
				if(hours == 100)
				{
					hours = 99 ;
					minutes = 59 ;
					seconds = 59 ;
					PORTD |= 0b1 ;
				}
				else
					PORTD &=~ 0b1 ;
			}
		}
	}
	else
	{
		seconds-- ;
		if(seconds < 0)								//-1 As zero will be displayed unlike 60 will not
		{											// < 0 as if made == -1, and the variable changed to unsigned compiler will not warn
			seconds = 59 ;
			minutes-- ;
			if(minutes < 0)
			{
				minutes = 59 ;
				hours-- ;
				if(hours < 0)
				{
					hours = 0 ;
					minutes = 0 ;
					seconds = 0;
					PORTD |= 0b1 ;					//disable Timer? No as u may increment and decrement
				}
				else
					PORTD &=~ 0b1 ;
			}
		}
	}
}

ISR(TIMER0_COMP_vect)
{
	display_Digits() ;
}

ISR(INT0_vect)										//Will a problem be caused if the interrupts happens while in the TIM1 interrupt?
{
	seconds = 0 ;
	minutes = 0 ;
	hours = 0 ;
}


ISR(INT1_vect)
{
	TCCR1B &=~ 0b111 ;								//No clock source (Timer1/Counter stopped).
	PORTD &=~ 0b1 ;
	stop = TRUE ;
}


ISR(INT2_vect)
{
	TCCR1B |= (1<<CS12) | (1<<CS10) ;				//CTC OCR1A, and PSC 1024, Resume the stopwatch
	stop = FALSE ;

}


void display_Digits()
{
	int Digits[6] ;
	Digits[0] = seconds % 10 ;
	Digits[1] = seconds / 10 ;
	Digits[2] = minutes % 10 ;
	Digits[3] = minutes / 10 ;
	Digits[4] = hours % 10 ;
	Digits[5] = hours / 10 ;
	for(int j = 0 ; j < 6 ; j++)
	{
		display_Digit(Digits[j], j) ;
	}
}

void display_Digit(int digit, int j)				//Display 1 digit
{
	PORTA &=~ 0x3F ;
	switch (j)										//Enable the Digit that will be displayed
	{
		case 0 :
			PORTA |= 0b100000 ;
			break ;
		case 1 :
			PORTA |= 0b10000 ;
			break ;
		case 2 :
			PORTA |= 0b1000 ;
			break ;
		case 3 :
			PORTA |= 0b100 ;
			break ;
		case 4 :
			PORTA |= 0b10 ;
			break ;
		case 5 :
			PORTA |= 0b1 ;
			break ;
	}
	PORTC &=~ 0xF ;
	PORTC |= digit ;
	_delay_ms(1) ;									//To give time for the digits to change
}



void hours_Increment()
{
	hours++ ;
	if(hours == 100)
	{
		hours = 99 ;
		minutes = 59 ;
		seconds = 59 ;
	}
}

void hours_Decrement()
{
	hours-- ;
	if(hours < 0)
	{
		hours = 0 ;
		minutes = 0 ;
		seconds = 0;
	}
}

void minutes_Increment()
{
	minutes++ ;
	if(minutes == 60)
	{
		minutes = 0 ;
		hours_Increment() ;
	}
}

void minutes_Decrement()
{
	minutes-- ;
	if(minutes < 0)
	{
		minutes = 59 ;
		hours_Decrement() ;
	}
}

void seconds_Increment()
{
	seconds++ ;
	if(seconds == 60)
	{
		seconds = 0 ;
		minutes_Increment() ;
	}
}

void seconds_Decrement()
{
	seconds-- ;
	if(seconds < 0)
	{
		seconds = 59 ;
		minutes_Decrement() ;
	}
}

int readButtons()
{
	char ButtonNum = 0 ;
	static char PreviousNum = 0 ;
	bool ButtonPressed = FALSE ;
	for(int i = 0 ; i < 8 ; i++)
	{
		if(i == 2)
			i++ ;
		if(!(PINB & (1<<i)))
		{
			_delay_ms(30) ;
			if(!(PINB & (1<<i)))
			{
				if(ButtonPressed)
					return -1 ;
				ButtonNum = i + 1 ;					//as we made 0 case nothing state
				ButtonPressed = TRUE ;
			}
		}
	}
	if(ButtonNum == PreviousNum)
		return 0 ;
	else
	{
		PreviousNum = ButtonNum ;
		return ButtonNum ;
	}

}



int main(void)
{
	pins_INIT() ;
	Timers_INIT() ;
	PORTD |= (1<<4) ;

	SREG |= (1<<7) ;								//Golbal Interrupt enable at the end so INITS not interrupteddisplay_Digits() ;

	while(1)
	{
		int condition = readButtons() ;
		switch (condition)
		{
			case -1 :								//More than 1 button is pressed
				PORTD |= (1<<6) ;
				break ;
			case 0 :								//Do Nothing
				PORTD &=~ (1<<6) ;					//Not in zero only as i could remove my hands from both and enter other case,
				break ;								//_But actually i will go so fast and enter case 0 again right?
			case 1 :
				hours_Decrement() ;
				break ;
			case 2 :
				hours_Increment() ;
				break ;
			case 4 :								//case 3 is PB2 as we increment by one
				minutes_Decrement() ;
				break ;
			case 5 :
				minutes_Increment() ;
				break ;
			case 6 :
				seconds_Decrement() ;
				break ;
			case 7 :
				seconds_Increment() ;
				break ;
			case 8 :
				if(stop)
				{
					CountUP = !CountUP ;
					if(CountUP)
					{
						PORTD |= (1<<4) ;
						PORTD &=~ (1<<5) ;
					}
					else
					{
						PORTD &=~ (1<<4) ;
						PORTD |= (1<<5) ;
					}
				}
				break ;
		}
	}
}








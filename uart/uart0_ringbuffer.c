/* 
 *UART_interupt method
 *Recieved data or char timeout cuses interupt
*/

#include <lpc21xx.h>
#define led (1<<4)
#define size 8

volatile char buf[size];
volatile int head = 0,tail=0,next;

void uart0_isr(void) __irq
{
    int id = U0IIR & 0x0E;                 // find the cause
    if (id== 0x0c || id== 0x04)                  // received data (or timeout)
    {
			while(U0LSR & 1){
        char c = U0RBR;              // reading clears the request
        next= (head+1) % size;
			if(tail!=next){
				buf[head]=c;
				head=next;}
    }
	}
    VICVectAddr = 0;
}

int main(void)
{
    volatile int i;

    PINSEL0 |= 0x05;
    IODIR0 |= led;

    U0FCR = 0x07;                    // FIFO on, trigger at 1 byte
    U0LCR = 0x83;
    U0DLL = 98;
    U0DLM = 0;
    U0LCR = 0x03;

    VICVectAddr0 = (unsigned long)uart0_isr;
    VICVectCntl0 = 0x20 | 6;
    VICIntEnable = 1<<6;
    U0IER = 0x01;                    // enable receive interrupt
while(1)
{
    while (tail!= head)
    {
       while ((U0LSR>>5 & 1)==0) ;
			U0THR= buf[tail];
			tail=(tail+1)%size;
    }
		IOSET0 = led;                // other work: blink
        for (i = 0; i < 5000; i++);
        IOCLR0 = led;
        for (i = 0; i < 5000; i++);
}
}


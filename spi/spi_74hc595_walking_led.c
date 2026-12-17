// SPI0 master on LPC2129 driving a 74HC595 shift register (8 LEDs)
// SCK0 = P0.4 -> SRCLK, MOSI0 = P0.6 -> SER, P0.7 (GPIO) -> RCLK (latch)
// Mode 0, MSB first. PCLK = 15 MHz.
// Tested in the Keil uVision simulator (Logic Analyzer on P0.4, P0.6, P0.7).

#include <lpc21xx.h>

void delay_ms(unsigned int ms)
{
    T0PR = 15000-1;          
    T0TCR = 0x02;            
    T0TCR = 0x01;           
    while(T0TC < ms);
    T0TCR = 0x00;
}

void spi_init(void)
{
    PINSEL0 = 0x1500;        
    IODIR0 |= 1<<7;         
    IOSET0 = 1<<7;           // latch idle HIGH
    S0SPCCR = 8;             // SCK = PCLK / 8
    S0SPCR = 0x20;           // master, mode 0, 8 bits, MSB first
}

unsigned char spi_transfer(unsigned char data)
{
    unsigned char recieved;
    S0SPDR = data;                    // start 8 clock pulses
    while(((S0SPSR>>7)&1)==0);        // wait for transfer complete status
    recieved = S0SPDR;
    return recieved;
}

int main()
{
    int i, n;
    spi_init();
    while(1)
    {
        for(i=0;i<8;i++)             // going up: Q0 to Q7
        {
            IOCLR0 = 1<<7;
            spi_transfer(1<<i);
            IOSET0 = 1<<7;           
            delay_ms(200);
        }
        for(n=6;n>0;n--)             // coming back: Q6 to Q1
        {
            IOCLR0 = 1<<7;
            spi_transfer(1<<n);
            IOSET0 = 1<<7;
            delay_ms(200);
        }
    }
}

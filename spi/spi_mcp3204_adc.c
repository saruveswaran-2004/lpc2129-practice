// SPI0 master on LPC2129 reading an MCP3204 (12-bit ADC), result printed on UART0
// SCK0 = P0.4, MISO0 = P0.5, MOSI0 = P0.6, CS = P0.7 (GPIO, active low)
// UART0: TXD0 = P0.0, RXD0 = P0.1, 9600 baud. Mode 0. Assumes PCLK = 15 MHz.


#include <lpc21xx.h>

void delay_ms(unsigned int ms)
{
    T0PR = 15000-1;
    T0TCR = 0x02;
    T0TCR = 0x01;
    while(T0TC < ms);
    T0TCR = 0x00;
}

void uart0_init(void)
{
    PINSEL0 |= 0x05;        
    U0LCR = 0x83;            // 8N1, DLAB = 1
    U0DLL = 98;              
    U0DLM = 0;
    U0LCR = 0x03;            // DLAB = 0
}

void uart0_tx(char ch)
{
    while(!(U0LSR & 0x20));  // wait until THR is empty
    U0THR = ch;
}

void uart0_num(unsigned int num)
{
    char buf[5];
    int i = 0;
    if(num == 0)
    {
        uart0_tx('0');
        return;
    }
    while(num > 0)
    {
        buf[i] = (num % 10) + '0';
        num = num / 10;
        i++;
    }
    while(i > 0)
    {
        i--;
        uart0_tx(buf[i]);
    }
}

void spi_init(void)
{
    PINSEL0 |= 0x1500;       // SCK0, MISO0, MOSI0 (P0.7 stays GPIO)
    IODIR0 |= 1<<7;          // P0.7 output (chip select)
    IOSET0 = 1<<7;           // CS idle HIGH
    S0SPCCR = 16;
    S0SPCR = 0x20;           // master, mode 0, 8 bits, MSB first
}

unsigned char spi_transfer(unsigned char data)
{
    unsigned char recieved;
    S0SPDR = data;
    while(((S0SPSR>>7)&1)==0);
    recieved = S0SPDR;
    return recieved;
}

unsigned int adc_read(unsigned char channel)
{
    unsigned char r1, r2;
    unsigned int result;
    IOCLR0 = 1<<7;                    // select the ADC
    spi_transfer(0x06);              
    r1 = spi_transfer(channel<<6);    
    r2 = spi_transfer(0x00);          
    IOSET0 = 1<<7;                    // deselect
    result = (r1 & 0x0F)<<8 | r2;
    return result;
}

int main()
{
    unsigned int res;
    uart0_init();
    spi_init();
    while(1)
    {
        res = adc_read(2);
        uart0_num(res);
        uart0_tx('\r');
        uart0_tx('\n');
        delay_ms(500);
    }
}

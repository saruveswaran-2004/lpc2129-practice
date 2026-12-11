/*
Integrating RFID reader EM-18,the logic for collecting the reader details from user through uart and cross checking it with pre-determined id for access
*/

#include<lpc21xx.h>
typedef unsigned char u8;
#define lcd_d (0xff<<4)  //8 data pins for lcd-p0.4 to p0.11
#define rw    (1<<12)    //read write pin in p0.12
#define rs    (1<<13)     //register select pin in p0.13
#define en    (1<<14)   //enable/latch pin in p0.14

void delay_ms(int ms)
{
	T0PR=15000-1;
	T0TCR=0X01;
	while(T0TC<ms);
	T0TCR=0X03;
	T0TCR=0X00;
}


void lcd_cmd(u8);
void lcd_str(const char*);
void lcd_data(u8);

void lcd_init(void){
	
	PINSEL0|=0X0005;
	IODIR0|=(lcd_d|rw|rs|en);
	IOCLR0=rw;
	lcd_cmd(0x0c);
	lcd_cmd(0x01);
	lcd_cmd(0x02);
	lcd_cmd(0x38);
	lcd_cmd(0x80);
	
}

void lcd_cmd(u8 cmd){
	
	IOCLR0=lcd_d;
	IOCLR0=rs;
	IOSET0=cmd <<4;
	IOCLR0=en;
	delay_ms(20);
	IOSET0=en;
	
}

void lcd_data(u8 data){
	
	IOCLR0=lcd_d;
	IOSET0=rs;
	IOSET0=data <<4;
	IOCLR0=en;
	delay_ms(20);
	IOSET0=en;
	
}

void lcd_str(const char* ls)
{
	while(*ls){
		lcd_data((u8)*ls++);
	}
}

void uart0_init(void){
	PINSEL0|=0X05;
	U0LCR=0x83;
	U0DLL=97;
	U0DLM=0;
	U0LCR=0X03;
}

void uart0_tx(char c){
	while((U0LSR>>5 & 1)==0);
	U0THR=c;
}

u8 uart0_rx(void){
	while((U0LSR>>0 & 1)==0);
	return U0RBR;
}

void uart0_STR(char* s){
	while(*s)
		uart0_tx(*s++);
}

int id_match(char *a, char *b)
{
    int k;
    for (k = 0; k < 10; k++)
        if (a[k] != b[k])
            return 0;
    return 1;
}



int main()
{
    char id1[] = "4A00123456";
    char id2[] = "5B00654321";
    char id[13];
    char t;

    uart0_init();
    uart0_STR("READY\r\n");

    while (1)
    {
        t = 0;                          // start clean for every card
        while (t < 12)
        {
            id[t] = uart0_rx();
            uart0_tx(id[t]);
            t++;
        }
        id[12] = '\0';
        uart0_STR("\r\n");

        if (id_match(id, id1))
            uart0_STR("Card 1\r\n");
        else if (id_match(id, id2))
            uart0_STR("Card 2\r\n");
        else
            uart0_STR("Not detected\r\n");
    }
}


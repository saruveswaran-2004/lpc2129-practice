/*
I2C master for LPC2129 with a 24C02 EEPROM.
Writes and reads one byte, writes a page, reads bytes in a row,
and writes data that crosses a page boundary.
The results are printed on UART0.

I2C0 pins  : SCL0 = P0.2, SDA0 = P0.3 
UART0 pins : TXD0 = P0.0, RXD0 = P0.1
EEPROM     : 24C02-8byte
*/

#include<lpc21xx.h>
typedef unsigned char u8;


void uart0_init(void){
	PINSEL0|=0X05;
	U0LCR=0x83;
	U0DLL=97;        // 9600 baud when PCLK = 15 MHz
	U0DLM=0;
	U0LCR=0X03;
}

void uart0_tx(char c){
	while(((U0LSR>>5)&1)==0);
	U0THR=c;
}

void uart0_STR(char* s){
	while(*s)
		uart0_tx(*s++);
}

void uart0_hex(u8 v){
	u8 h;

	h=v>>4;
	if(h<10)
		uart0_tx(h+'0');
	else
		uart0_tx(h-10+'A');

	h=v&0x0F;
	if(h<10)
		uart0_tx(h+'0');
	else
		uart0_tx(h-10+'A');
}

void print_buf(u8 *b,int n){
	int i;

	for(i=0;i<n;i++){
		uart0_hex(b[i]);
		uart0_tx(' ');
	}
}

int same(u8 *a,u8 *b,int n){
	int i;

	for(i=0;i<n;i++){
		if(a[i]!=b[i])
			return 0;
	}
	return 1;
}


void i2c_init(void){
	PINSEL0|=0X50;      
	I2SCLH=75;         
	I2SCLL=75;          
	I2CONCLR=0X6C;      // clear AA, SI, STA and I2EN
	I2CONSET=0X40;      // I2EN = 1, I2C on
}

void i2c_start(void){
	I2CONSET=(1<<5);
	while((I2CONSET&(1<<3))==0);      // wait for SI
	I2CONCLR=(1<<5);                  
}

void i2c_restart(void){
	I2CONSET=(1<<5);                  
	I2CONCLR=(1<<3);                  // clear SI
	while((I2CONSET&(1<<3))==0);      
	I2CONCLR=(1<<5);                  
}

void i2c_write(u8 d){
	I2DAT=d;
	I2CONCLR=(1<<3);                  // clear SI, 
	while((I2CONSET&(1<<3))==0);      // wait for SI, ACK or NACK is back
}

u8 i2c_read_ack(void){
	I2CONSET=(1<<2);                  // AA = 1, 
	I2CONCLR=(1<<3);                  
	while((I2CONSET&(1<<3))==0);      
	return I2DAT;
}

u8 i2c_read_nack(void){
	I2CONCLR=(1<<2);                  // AA = 0 (the last one)
	I2CONCLR=(1<<3);                 
	while((I2CONSET&(1<<3))==0);      
	return I2DAT;
}

void i2c_stop(void){
	I2CONSET=(1<<4);                  // STO = 1
	I2CONCLR=(1<<3);                  // clear SI
}



// after a write the chip is busy for up to 5 ms and does not answer its address
// keep sending START + address until it answers 
void eeprom_ack_poll(u8 addr){
	u8 st;
	int tries;

	tries=0;
	do{
		i2c_start();
		i2c_write(addr);
		st=I2STAT;          // read the status before the stop
		i2c_stop();
		tries++;            //to prevent program hang on whie loop
	}while(st!=0x18 && tries<1000);
}

void eeprom_write(u8 addr,u8 word_addr,u8 data){
	i2c_start();
	i2c_write(addr);
	i2c_write(word_addr);
	i2c_write(data);
	i2c_stop();
	eeprom_ack_poll(addr);
}

u8 eeprom_read(u8 addr,u8 word_addr){
	u8 data;

	i2c_start();
	i2c_write(addr);
	i2c_write(word_addr);
	i2c_restart();
	i2c_write(addr|1);          //word address with read bit
	data=i2c_read_nack();
	i2c_stop();
	return data;
}

// n bytes in one transaction, n must not go past the end of the 8 byte page
void eeprom_write_page(u8 addr,u8 word_addr,u8 *buf,int n){
	int i;

	i2c_start();
	i2c_write(addr);
	i2c_write(word_addr);
	for(i=0;i<n;i++)
		i2c_write(buf[i]);
	i2c_stop();
	eeprom_ack_poll(addr);
}

// n bytes in a row, all ACK except the last one
void eeprom_read_n(u8 addr,u8 word_addr,u8 *buf,int n){
	int i;

	i2c_start();
	i2c_write(addr);
	i2c_write(word_addr);
	i2c_restart();
	i2c_write(addr|1);
	for(i=0;i<n-1;i++)
		buf[i]=i2c_read_ack();
	buf[n-1]=i2c_read_nack();
	i2c_stop();
}

// splits the data at the page boundary, the 24C02 page is 8 bytes
void eeprom_write_buf(u8 addr,u8 word_addr,u8 *buf,int n){
	int room;                    //remaining space in the  page
	int chunk;                   //no. of byte written in given data 

	while(n>0){
		room=8-(word_addr%8);       // bytes left in this page
		if(n<room)                  
			chunk=n;
		else
			chunk=room;

		eeprom_write_page(addr,word_addr,buf,chunk);

		word_addr+=chunk;
		buf+=chunk;
		n-=chunk;
	}
}

/* ---------------- test ---------------- */

int main(void){
	u8 value;
	u8 wr1[4]={0x11,0x22,0x33,0x44};
	u8 rd1[4];
	u8 wr2[5]={0xAA,0xBB,0xCC,0xDD,0xEE};
	u8 rd2[5];

	uart0_init();
	i2c_init();
	uart0_STR("I2C EEPROM TEST\r\n");

	// 1. one byte
	eeprom_write(0xA0,0x05,0x55);
	value=eeprom_read(0xA0,0x05);
	uart0_STR("byte 0x05  : ");
	uart0_hex(value);
	uart0_STR("\r\n");

	// 2. one page write, then read back in a row
	eeprom_write_page(0xA0,0x10,wr1,4);
	eeprom_read_n(0xA0,0x10,rd1,4);
	uart0_STR("page 0x10  : ");
	print_buf(rd1,4);
	if(same(wr1,rd1,4))
		uart0_STR("PASS\r\n");
	else
		uart0_STR("FAIL\r\n");

	// 3. five bytes from 0x2E which crosses page 
	eeprom_write_buf(0xA0,0x2E,wr2,5);
	eeprom_read_n(0xA0,0x2E,rd2,5);
	uart0_STR("cross 0x2E : ");
	print_buf(rd2,5);
	if(same(wr2,rd2,5))
		uart0_STR("PASS\r\n");
	else
		uart0_STR("FAIL\r\n");

	while(1);
}

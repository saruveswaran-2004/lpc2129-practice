/*
 *UART0_Polling
 *Echoing the strings(name) that are entered upon UART window
  
*/


#include<lpc21xx.h>
void rx0_getstr(char*,int);
void str(char*);
void tx0(char);
char uart0_rx(void);
void uart0_init(void);
char name[20];


int main(){
	uart0_init();
	str("ENTER YOUR NAME: ");
  rx0_getstr(name,sizeof(name));
	str("\nHELLO ");
	str(name);
	while(1);
	
}
void str(char* s){
	while(*s){                //Until string reaches '\0'
	  tx0(*s++);}
}
void uart0_init(){
	PINSEL0=0x05;             //p0.0 & p0.1 as TX0 & RX0
	U0FCR=0x07;
	U0LCR=0x83;               // 15 MHz / (16 x 9600) = 97.6, so 98
	U0DLL=97;                 // 8 data bits, no parity, 1 stop bit, DLAB = 1
	U0DLM=0;
	U0LCR=0x03;
}
void rx0_getstr(char*name,int size){
	int i=0;
	while(i<size-1){          //excludes '\0'
	 char c;
	c= uart0_rx();
	if(c=='\r')              //breaks upon enter
		break;
	else{
	name[i++]=c;
  tx0(c);
}
	
}
name[i]='\0';
}
void tx0(char t){
	while((U0LSR>>5 & 1)==0); //wait for U0THRE bit
	U0THR=t;
}
char uart0_rx(){
	while ((U0LSR>>0&1)==0); //wait for U0RDR bit
	return U0RBR;
}
	
	
	
	
	



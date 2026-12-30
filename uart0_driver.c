//uart0_driver
#include<lpc21xx.h>
#define THRE ((U0LSR>>5)&1)
#define RDR (U0LSR&1)

void uart0_init(unsigned int baud)
{
	int pclk,result=0;
	if(VPBDIV==0x0)
		pclk=15000000;
	else if(VPBDIV==0X1)
		pclk=60000000;
	else if(VPBDIV==0X2)
		pclk=30000000;

	result=pclk/(16*baud);

	PINSEL0 &= ~0xF;
	PINSEL0 |= 0x5;
	U0LCR=0x83;
	U0DLL=result & 0xff;
	U0DLM=(result >> 8)&0xff;
	U0LCR=0x03;
}

void uart0_tx(unsigned char data){
    while(THRE==0);
    	U0THR=data;
}
/*void uart0_tx(unsigned char data){
U0THR=data;
while(THRE==0);
}  */

unsigned char uart0_rx(){
	while(RDR==0);
		return U0RBR;
}

// for em18 

void uart0_rx_string(unsigned char *ptr, int len)
{
    int i;
    for(i=0; i<len; i++)
    {
        ptr[i] = uart0_rx();
    }
    ptr[i] = '\0';
}



// to show each char while manual entering
/*
void uart0_rx_string(unsigned char *ptr, int len)
{
    int i;

    for(i=0; i<len; i++)
    {
        while(RDR==0);

        ptr[i]=U0RBR;
    }

    ptr[i]='\0';
}  */
// needs change and understanding
/*
void uart0_rx_string(unsigned char *ptr, int len)
{
	int i;
	for(i=0;i<len;i++)
	{
		while(RDR==0);// loop run until RDR becomes 1
			ptr[i]=U0RBR;// storing received character
		if(ptr[i]=='\r') // if the received character is '\r' it means user press ENTER KEY
			break; // loop breaks, stop further reception.
	}
	ptr[i]='\0';// last position of string is set to NULL (\0)
}		  */




void uart0_tx_string(char *ptr)
{
	while(*ptr)
		uart0_tx(*ptr++);
} 

void uart0_integer(int num){
	int a[10],i;
	if(num==0)
		uart0_tx('0');
	if(num<0){
		num=-num;
		uart0_tx('-');
	}
	i=0;
	while(num>0){
		a[i]=num%10+48;
		num/=10;
		i++;
	}
	for(i=i-1;i>=0;i--){
		uart0_tx(a[i]);
	}
}







//uart0_intr
#include <LPC21xx.h>

volatile unsigned char temp[13];
volatile unsigned int count = 0;
volatile unsigned int flag = 0;

void UART0_Handler(void) __irq
{
    unsigned int num;
    unsigned char ch;

    num = U0IIR;

    if ((num & 0x0E) == 0x04)
    {
        while (U0LSR & 1)
        {
            ch = U0RBR;

            if (flag == 0 && count < 12)
            {
                temp[count++] = ch;

                if (count == 12)
                {
                    temp[12] = '\0';
                    flag = 1;
                }
            }
        }
    }

    VICVectAddr = 0;
}

void config_vic_for_uart0(void)
{
    VICIntSelect = 0;
    VICVectAddr0 = (unsigned int)UART0_Handler;
    VICVectCntl0 = 6 | (1 << 5);
    VICIntEnable |= (1 << 6);
}

void en_uart0_interrupt(void)
{
    U0IER = 1;
}




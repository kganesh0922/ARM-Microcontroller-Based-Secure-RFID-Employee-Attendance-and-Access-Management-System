//linux code
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <unistd.h>

int main()
{
int serial_port;
struct termios tty;

char read_buf[256];

char time_str[20] = "Unknown";
char date_str[20] = "Unknown";

char pending_id[13] = "";
int pending = 0;

serial_port = open("/dev/ttyUSB0", O_RDONLY);

if(serial_port < 0)
{
    printf("Error opening serial port\n");
    return 1;
}

tcgetattr(serial_port, &tty);

cfsetispeed(&tty, B9600);
cfsetospeed(&tty, B9600);

tty.c_cflag &= ~PARENB;
tty.c_cflag &= ~CSTOPB;
tty.c_cflag &= ~CSIZE;
tty.c_cflag |= CS8;
tty.c_cflag |= CREAD | CLOCAL;

tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
tty.c_iflag &= ~(IXON | IXOFF | IXANY);
tty.c_oflag &= ~OPOST;

tty.c_cc[VTIME] = 10;
tty.c_cc[VMIN] = 0;

tcsetattr(serial_port, TCSANOW, &tty);

printf("RFID ATTENDANCE SYSTEM STARTED\n");
printf("Waiting for card...\n");

char ch;
int pos = 0;

while(1)
{
    int n = read(serial_port, &ch, 1);

    if(n > 0)
    {
        if(ch == '\n')
        {
            read_buf[pos] = '\0';

            char *p;

            /* Receive RTC time */
            p = strstr(read_buf, "Time :");

            if(p != NULL)
            {
                sscanf(p + 6, "%19s", time_str);
            }

            /* Receive RTC date */
            p = strstr(read_buf, "Date :");

            if(p != NULL)
            {
                sscanf(p + 6, "%19s", date_str);

                /*
                   Process RFID only after receiving
                   the latest RTC time and date.
                */

                if(pending == 1)
                {
                    char name[50] = "";
                    char db_line[150];
                    int found = 0;

                    FILE *fp = fopen("data.txt", "r");

                    if(fp == NULL)
                    {
                        printf("Error opening data.txt\n");
                        close(serial_port);
                        return 1;
                    }

                    /* Check RFID ID in database */
                    while(fgets(db_line, sizeof(db_line), fp))
                    {
                        char db_id[13];

                        if(sscanf(db_line, "%12s %49[^\n]",
                                  db_id, name) == 2)
                        {
                            if(strcmp(db_id, pending_id) == 0)
                            {
                                found = 1;
                                break;
                            }
                        }
                    }

                    fclose(fp);

                    if(found == 1)
                    {
                        char last_status[4] = "";
                        char log_line[256];

                        char log_id[13];
                        char log_date[20];
                        char log_status[4];

                        FILE *log = fopen("attendance.log", "r");

                        /*
                           Find the last attendance status
                           for this ID on this date.
                        */

                        if(log != NULL)
                        {
                            while(fgets(log_line, sizeof(log_line), log))
                            {
                                char *id_ptr;
                                char *date_ptr;

                                id_ptr = strstr(log_line, "ID: ");
                                date_ptr = strstr(log_line, "Date: ");

                                if(id_ptr != NULL && date_ptr != NULL)
                                {
                                    if(sscanf(id_ptr + 4,
                                              "%12s | Date: %19s | Status: %3s",
                                              log_id, log_date,
                                              log_status) == 3)
                                    {
                                        if(strcmp(log_id, pending_id) == 0 &&
                                           strcmp(log_date, date_str) == 0)
                                        {
                                            strcpy(last_status, log_status);
                                        }
                                    }
                                }
                            }

                            fclose(log);
                        }

                        /* Decide IN or OUT */
                        char current_status[4];

                        if(strcmp(last_status, "IN") == 0)
                        {
                            strcpy(current_status, "OUT");
                        }
                        else
                        {
                            strcpy(current_status, "IN");
                        }

                        /* Append attendance */
                        log = fopen("attendance.log", "a");

                        if(log == NULL)
                        {
                            printf("Error opening attendance.log\n");
                        }
                        else
                        {
                            fprintf(log,
                                    "Name: %s | ID: %s | Date: %s | Status: %s | Time: %s\n",
                                    name, pending_id, date_str,
                                    current_status, time_str);

                            fclose(log);

                            printf("\nAUTHORISED\n");
                            printf("Name: %s\n", name);
                            printf("ID: %s\n", pending_id);
                            printf("Date: %s\n", date_str);

                            if(strcmp(current_status, "IN") == 0)
                            {
                                printf("IN Time: %s\n", time_str);
                            }
                            else
                            {
                                printf("OUT Time: %s\n", time_str);
                            }

                            printf("Attendance saved successfully.\n\n");
                        }
                    }
                    else
                    {
                        printf("\nUNAUTHORISED CARD\n");
                        printf("ID: %s\n\n", pending_id);
                    }

                    pending = 0;
                }
            }

            /* Receive RFID ID */
            p = strstr(read_buf, "RFID ID: ");

            if(p != NULL)
            {
                if(strlen(p + 9) >= 12)
                {
                    strncpy(pending_id, p + 9, 12);
                    pending_id[12] = '\0';

                    pending = 1;
                }
            }

            pos = 0;
        }
        else if(ch != '\r' && pos < 255)
        {
            read_buf[pos++] = ch;
        }
    }
}

close(serial_port);
return 0;

}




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



//i2c_driver
/*i2c_driver.c*/

#include <LPC21xx.H>

typedef unsigned char u8;

extern void uart0_tx_string(char *ptr);


void i2c_init(void)
{
	PINSEL0 &= ~0xF0;

	PINSEL0|=0x50;//select i2c functionality

								//on P0.2 & P0.3 pins

	I2CONSET=(1<<6);//I2EN=1, AA=0 Master Mode

	I2SCLH=I2SCLL=75;//Std speed mode		

}


#define SI ((I2CONSET>>3)&1)

void i2c_write(u8 sa,u8 mr,u8 data){

	/*step1: generate start condi*/

	I2CONSET=(1<<5);

	I2CONCLR=(1<<3);

	while(SI==0);

	I2CONCLR=(1<<5);


	/*step2: send SA+W & check ack*/

	I2DAT=sa;//SA+W

	I2CONCLR=(1<<3);//clear SI

	while(SI==0);

	if(I2STAT==0x20){

		uart0_tx_string("Err: SA+W\r\n");

		goto exit;

	}

	

	/*step3: send mr_addr & check ack*/

	I2DAT=mr;//mr addr

	I2CONCLR=(1<<3);//clear

	while(SI==0);

	if(I2STAT==0x30){

		uart0_tx_string("Err: Mr Addr\r\n");

		goto exit;

	}

	

	/*step4: send data & check ack*/

	I2DAT=data;//data

	I2CONCLR=(1<<3);//clear

	while(SI==0);

	if(I2STAT==0x30){

		uart0_tx_string("Err: Data\r\n");

		//goto exit;

	}

	/*step5: generate stop condi*/

	exit:

	I2CONSET=(1<<4);//STO=1

	I2CONCLR=(1<<3);//Clear SI flag

}


u8 i2c_read(u8 sa, u8 mr){

	u8 temp;

	/*step1: generate start condi*/

	I2CONSET=(1<<5);

	I2CONCLR=(1<<3);

	while(SI==0);

	I2CONCLR=(1<<5);

	

	/*step2: send SA+W & check ack*/

	I2DAT=sa&0xFE;//SA+W

	I2CONCLR=(1<<3);//clear SI

	while(SI==0);

		if(I2STAT==0x20){

		uart0_tx_string("Err: SA+W\r\n");

		goto exit;

	}

	

	/*step3: send mr_addr & check ack*/

	I2DAT=mr;//mr addr

	I2CONCLR=(1<<3);//clear

	while(SI==0);

		if(I2STAT==0x30){

			 uart0_tx_string("Err: Mr Addr\r\n");

		goto exit;

	}


	/*step4: start condi again*/

	I2CONSET=(1<<5);

	I2CONCLR=(1<<3);

	while(SI==0);

	I2CONCLR=(1<<5);

	

	/*step5: send SA+R & check ack*/

	I2DAT=sa;//SA+R

  	I2CONCLR=(1<<3);//clear SI

  	while(SI==0);

  		if(I2STAT==0x48){

   			uart0_tx_string("Err: SA+R\r\n");

   		goto exit;

  	}

	

	/*step6: read data & send noack*/

	I2CONCLR=(1<<3);//clear SI

	while(SI==0);//waiting for data receive

	temp=I2DAT;

	

	/*step7: generate stop condi*/

	exit:

	I2CONSET=(1<<4);//STO=1

	I2CONCLR=(1<<3);//Clear SI flag

	

	/*step8: return data*/

	return temp;

}



//lcd_driver
#include<lpc21xx.h>

void lcd_data(unsigned char data){
IOCLR1=0xfe<<16;
IOSET1=(data & 0xf0)<<16;
IOSET1= 1<<17;
IOCLR1= 1<<18; 
IOSET1= 1<<19;
delay_ms(2);
IOCLR1= 1<<19; 

IOCLR1=0xfe<<16;
IOSET1=(data & 0x0f)<<20;
IOSET1= 1<<17;
IOCLR1= 1<<18; 
IOSET1= 1<<19;
delay_ms(2);
IOCLR1= 1<<19; 
}

void lcd_cmd(unsigned char cmd){
IOCLR1=0xfe<<16;
IOSET1=(cmd & 0xf0)<<16;
IOCLR1= 1<<17;
IOCLR1= 1<<18; 
IOSET1= 1<<19;
delay_ms(2);
IOCLR1= 1<<19; 

IOCLR1=0xfe<<16;
IOSET1=(cmd & 0x0f)<<20;
IOCLR1= 1<<17;
IOCLR1= 1<<18; 
IOSET1= 1<<19;
delay_ms(2);
IOCLR1= 1<<19; 
}
void lcd_init(void){
IODIR1=0xfe<<16;
lcd_cmd(0X02);
lcd_cmd(0x28);
lcd_cmd(0x0e);
}
void lcd_string(char *ptr)
{
while(*ptr)
{
lcd_data(*ptr++);
}
}





//RTC_main

#include <LPC21xx.h>
extern void config_vic_for_uart0(void);
extern void en_uart0_interrupt(void);

extern volatile unsigned char temp[13];
extern volatile unsigned int count;
extern volatile unsigned int flag;

typedef unsigned char u8;

extern void uart0_init(unsigned int baud);
extern void uart0_tx(unsigned char data);
extern void uart0_tx_string(char *ptr);
extern void delay_ms(unsigned int ms);
extern void delay_sec(unsigned int sec);

extern void i2c_init(void);
extern void i2c_write(u8 sa, u8 mr, u8 data);
extern u8 i2c_read(u8 sa, u8 mr);

#define LED_PIN (1 << 17)

int main()
{
    unsigned char h, m, s;
    unsigned char date, month, year, day;

    int j;
    int authorized;

    char authorized_id[] = "4900C8E53F5B";

    /* Configure onboard LED */
    IODIR0 |= LED_PIN;

    /* Initially LED OFF - assuming active-low */
    IOSET0 = LED_PIN;

    /* Initialize UART0 and I2C */
    uart0_init(9600);

    uart0_tx_string("MCU UART TEST\r\n");

    config_vic_for_uart0();
    en_uart0_interrupt();

    i2c_init();

    uart0_tx_string("\r\nRTC TEST STARTED\r\n");

    /* Set initial time and date */
    i2c_write(0xD0, 0x02, 0x15);
    i2c_write(0xD0, 0x01, 0x20);
    i2c_write(0xD0, 0x00, 0x00);

    i2c_write(0xD0, 0x04, 0x13);
    i2c_write(0xD0, 0x05, 0x12);
    i2c_write(0xD0, 0x06, 0x26);
    i2c_write(0xD0, 0x03, 0x01);

    uart0_tx_string("RTC INITIALIZED\r\n");

    while(1)
    {
        /* Check RFID reception */
        if(flag == 1)
        {
            authorized = 1;

            uart0_tx_string("\r\nRFID ID: ");

            for(j = 0; j < 12; j++)
            {
                uart0_tx(temp[j]);

                if(temp[j] != authorized_id[j])
                {
                    authorized = 0;
                }
            }

            uart0_tx_string("\r\n");

            if(authorized == 1)
            {
                uart0_tx_string("AUTHORISED CARD\r\n");
            }
            else
            {
                uart0_tx_string("UNAUTHORISED CARD\r\n");

                /* Blink LED three times */
                for(j = 0; j < 3; j++)
                {
                    IOCLR0 = LED_PIN;
                    delay_ms(300);

                    IOSET0 = LED_PIN;
                    delay_ms(300);
                }
            }

            /* Reset RFID reception variables */
            count = 0;
            flag = 0;
        }

        /* Read RTC registers */
        h     = i2c_read(0xD1, 0x02);
        m     = i2c_read(0xD1, 0x01);
        s     = i2c_read(0xD1, 0x00);

        date  = i2c_read(0xD1, 0x04);
        month = i2c_read(0xD1, 0x05);
        year  = i2c_read(0xD1, 0x06);
        day   = i2c_read(0xD1, 0x03);

        s &= 0x7F;

        /* Print time */
        uart0_tx_string("\r\nTime : ");

        uart0_tx((h/16) + '0');
        uart0_tx((h%16) + '0');
        uart0_tx(':');

        uart0_tx((m/16) + '0');
        uart0_tx((m%16) + '0');
        uart0_tx(':');

        uart0_tx((s/16) + '0');
        uart0_tx((s%16) + '0');

        /* Print date */
        uart0_tx_string("\r\nDate : ");

        uart0_tx((date/16) + '0');
        uart0_tx((date%16) + '0');
        uart0_tx('/');

        uart0_tx((month/16) + '0');
        uart0_tx((month%16) + '0');
        uart0_tx('/');

        uart0_tx_string("20");

        uart0_tx((year/16) + '0');
        uart0_tx((year%16) + '0');

        /* Print weekday */
        uart0_tx_string("\r\nDay  : ");

        if(day == 1)
            uart0_tx_string("SUN");
        else if(day == 2)
            uart0_tx_string("MON");
        else if(day == 3)
            uart0_tx_string("TUE");
        else if(day == 4)
            uart0_tx_string("WED");
        else if(day == 5)
            uart0_tx_string("THU");
        else if(day == 6)
            uart0_tx_string("FRI");
        else if(day == 7)
            uart0_tx_string("SAT");

        uart0_tx_string("\r\n-------------------------");

        delay_ms(1000);
    }
}

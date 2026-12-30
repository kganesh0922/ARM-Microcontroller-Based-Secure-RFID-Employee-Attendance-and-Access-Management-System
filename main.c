#include <lpc21xx.h>
#include "header.h"

#define SET_RTC 0

// RFID card number storage
unsigned char a[13];

// Structure to store RTC information
struct RTC
{
    unsigned int h, m, s;
    unsigned int date, month, year, day;
};

// Current RTC values
struct RTC t;

// Saved employee IN date and time
struct RTC in_time;

// Attendance status
// 0 = Employee is OUT
// 1 = Employee is IN
unsigned int in_flag = 0;

// Total completed attendance sessions
unsigned int sessions = 0;

// IN and OUT time in seconds
unsigned long in_seconds = 0;
unsigned long out_seconds = 0;

// Working duration of current session
unsigned long worked_seconds = 0;

// Total working duration
unsigned long total_seconds = 0;


//------------------------------------------------
// FUNCTION 1: Convert BCD into decimal
//------------------------------------------------

unsigned int bcd_to_dec(unsigned char x)
{
    return ((x >> 4) * 10) + (x & 0x0F);
}


//------------------------------------------------
// FUNCTION 2: Read date and time from RTC
//------------------------------------------------

void read_rtc(void)
{
    // Read time registers
    t.h = bcd_to_dec(i2c_receive(0xD1, 0x02) & 0x3F);
    t.m = bcd_to_dec(i2c_receive(0xD1, 0x01) & 0x7F);
    t.s = bcd_to_dec(i2c_receive(0xD1, 0x00) & 0x7F);

    // Read calendar registers
    t.day = i2c_receive(0xD1, 0x03) & 0x07;

    t.date = bcd_to_dec(i2c_receive(0xD1, 0x04) & 0x3F);
    t.month = bcd_to_dec(i2c_receive(0xD1, 0x05) & 0x1F);
    t.year = bcd_to_dec(i2c_receive(0xD1, 0x06));
}


//------------------------------------------------
// FUNCTION 3: Display two digit number
//------------------------------------------------

void print2(unsigned int n)
{
    uart0_tx((n / 10) + 48);
    uart0_tx((n % 10) + 48);
}


//------------------------------------------------
// FUNCTION 4: Display unsigned long number
//------------------------------------------------

void print_num(unsigned long n)
{
    unsigned char b[10];
    unsigned int i = 0;

    if(n == 0)
    {
        uart0_tx('0');
        return;
    }

    // Separate individual digits
    while(n > 0)
    {
        b[i++] = (n % 10) + 48;
        n = n / 10;
    }

    // Print digits in correct order
    while(i > 0)
        uart0_tx(b[--i]);
}


//------------------------------------------------
// FUNCTION 5: Display weekday
//------------------------------------------------

void print_day(unsigned int d)
{
    switch(d)
    {
        case 1: uart0_tx_string("SUN"); break;
        case 2: uart0_tx_string("MON"); break;
        case 3: uart0_tx_string("TUE"); break;
        case 4: uart0_tx_string("WED"); break;
        case 5: uart0_tx_string("THU"); break;
        case 6: uart0_tx_string("FRI"); break;
        case 7: uart0_tx_string("SAT"); break;

        default: uart0_tx_string("INVALID"); break;
    }
}


//------------------------------------------------
// FUNCTION 6: Display complete date and time
//------------------------------------------------

void print_datetime(struct RTC x)
{
    // Display HH:MM:SS
    print2(x.h);
    uart0_tx(':');

    print2(x.m);
    uart0_tx(':');

    print2(x.s);

    uart0_tx_string("  ");

    // Display DD/MM/YY
    print2(x.date);
    uart0_tx('/');

    print2(x.month);
    uart0_tx('/');

    print2(x.year);

    uart0_tx_string("  ");

    // Display weekday
    print_day(x.day);
}


//------------------------------------------------
// FUNCTION 7: Check leap year
//------------------------------------------------

unsigned int leap_year(unsigned int y)
{
    if((y % 400 == 0) ||
       ((y % 4 == 0) && (y % 100 != 0)))
        return 1;

    return 0;
}


//------------------------------------------------
// FUNCTION 8: Find number of days in a month
//------------------------------------------------

unsigned int month_days(unsigned int m, unsigned int y)
{
    switch(m)
    {
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;

        case 4:
        case 6:
        case 9:
        case 11:
            return 30;

        case 2:
            if(leap_year(y))
                return 29;
            else
                return 28;

        default:
            return 30;
    }
}


//------------------------------------------------
// FUNCTION 9: Convert date and time into seconds
//------------------------------------------------

unsigned long to_seconds(struct RTC x)
{
    unsigned long days = 0;
    unsigned int y, m;

    // Count complete years from 2000
    for(y = 2000; y < (2000 + x.year); y++)
    {
        if(leap_year(y))
            days += 366;
        else
            days += 365;
    }

    // Count complete months
    for(m = 1; m < x.month; m++)
        days += month_days(m, 2000 + x.year);

    // Add completed days in current month
    days += x.date - 1;

    // Convert everything into seconds
    return (days * 86400UL) +
           (x.h * 3600UL) +
           (x.m * 60UL) +
           x.s;
}


//------------------------------------------------
// FUNCTION 10: Display working duration
//------------------------------------------------

void print_duration(unsigned long seconds)
{
    unsigned long hours, minutes, sec;

    // Convert seconds into hours, minutes and seconds
    hours = seconds / 3600;

    minutes = (seconds % 3600) / 60;

    sec = seconds % 60;

    print_num(hours);
    uart0_tx_string(" H ");

    print2(minutes);
    uart0_tx_string(" M ");

    print2(sec);
    uart0_tx_string(" S");
}


//------------------------------------------------
// MAIN FUNCTION
//------------------------------------------------

int main(void)
{
    // Initialize I2C and UART
    i2c_init();
    uart0_init(9600);

#if SET_RTC

    // Initialize RTC only once
    i2c_send(0xD0, 0x02, 0x15); // Hour
    i2c_send(0xD0, 0x01, 0x58); // Minute
    i2c_send(0xD0, 0x00, 0x00); // Second

    i2c_send(0xD0, 0x03, 0x02); // Monday
    i2c_send(0xD0, 0x04, 0x14); // Date
    i2c_send(0xD0, 0x05, 0x12); // Month
    i2c_send(0xD0, 0x06, 0x26); // Year

#endif

    while(1)
    {
        // Ask employee to scan RFID card
        uart0_tx_string("\r\nSCAN RFID CARD:\r\n");

        // Receive 12 character RFID number
        uart0_rx_string(a, 12);

        a[12] = '\0';

        // Read current RTC date and time
        read_rtc();


        //----------------------------------------
        // FIRST SCAN: EMPLOYEE IN
        //----------------------------------------

        if(in_flag == 0)
        {
            // Save complete IN date and time
            in_time = t;

            // Convert IN time into seconds
            in_seconds = to_seconds(t);

            // Change status to IN
            in_flag = 1;

            uart0_tx_string("\r\n--- EMPLOYEE IN ---\r\n");

            uart0_tx_string("RFID ID: ");
            uart0_tx_string(a);

            uart0_tx_string("\r\nIN TIME / DATE / DAY: ");

            // Display saved IN information
            print_datetime(in_time);

            uart0_tx_string("\r\nWAITING FOR OUT SCAN\r\n");
        }


        //----------------------------------------
        // SECOND SCAN: EMPLOYEE OUT
        //----------------------------------------

        else
        {
            // Convert OUT date and time into seconds
            out_seconds = to_seconds(t);

            // Check valid OUT time
            if(out_seconds >= in_seconds)
            {
                // Calculate working duration
                worked_seconds = out_seconds - in_seconds;

                // Add current working duration
                total_seconds += worked_seconds;

                // Increase completed session count
                sessions++;

                uart0_tx_string("\r\n--- EMPLOYEE OUT ---\r\n");

                uart0_tx_string("RFID ID: ");
                uart0_tx_string(a);

                // Display IN details
                uart0_tx_string("\r\nIN TIME / DATE / DAY: ");
                print_datetime(in_time);

                // Display OUT details
                uart0_tx_string("\r\nOUT TIME / DATE / DAY: ");
                print_datetime(t);

                // Display current working duration
                uart0_tx_string("\r\nWORKING HOURS: ");
                print_duration(worked_seconds);

                // Display completed sessions
                uart0_tx_string("\r\nCOMPLETED SESSIONS: ");
                print_num(sessions);

                // Display total working duration
                uart0_tx_string("\r\nTOTAL WORKING HOURS: ");
                print_duration(total_seconds);

                uart0_tx_string("\r\nATTENDANCE COMPLETED\r\n");
            }
            else
            {
                uart0_tx_string("\r\nRTC DATE/TIME ERROR\r\n");
            }

            // Reset attendance state
            in_flag = 0;
        }
    }
}

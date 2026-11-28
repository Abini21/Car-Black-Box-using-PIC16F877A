#include <xc.h>
#include "digital_keypad.h"
#include "clcd.h"
#include "ds1307.h"
#include "i2c.h"
#include "adc.h"
#include <string.h>
#include "external_eeprom.h"
#include "cbb.h"

char time[7];
char log[11];
unsigned char pos = 0;
int event_count = 0;

static void get_time()
{
    unsigned char clock_reg[3];

    clock_reg[0] = read_ds1307(HOUR_ADDR); // HH -> BCD
    clock_reg[1] = read_ds1307(MIN_ADDR);  // MM -> BCD
    clock_reg[2] = read_ds1307(SEC_ADDR);  // SS -> BCD

    /* To store the time in HH:MM:SS format */
    // HH
    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
    time[1] = (clock_reg[0] & 0x0F) + '0';

    clcd_putch(time[0], LINE2(0));
    clcd_putch(time[1], LINE2(1));

    clcd_putch(':', LINE2(2));

    // MM
    time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[3] = (clock_reg[1] & 0x0F) + '0';

    clcd_putch(time[2], LINE2(3));
    clcd_putch(time[3], LINE2(4));
    clcd_putch(':', LINE2(5));

    // SS
    time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[5] = (clock_reg[2] & 0x0F) + '0';

    clcd_putch(time[4], LINE2(6));
    clcd_putch(time[5], LINE2(7));

    time[6] = '\0';
}

void log_car_event(unsigned char event[], unsigned int speed)
{
    unsigned int addr;

    get_time();
    strncpy(log, time, 6);
    strncpy(&log[6], (char *)event, 2);
    log[8] = (char)((speed / 10) + '0');
    log[9] = (char)((speed % 10) + '0');
    log[10] = '\0';

    if(pos >= 10)
        pos = 0;

    addr = pos * 10; //0x00 10 20 30 40 50 60 70 80 90

    eeprom_at24c04_str_write(addr, log);

    pos++;

    if(event_count < 10)
        event_count++;
}
#include <xc.h>
#include <stdio.h>
#include <string.h>

#include "digital_keypad.h"
#include "clcd.h"
#include "ds1307.h"
#include "i2c.h"
#include "adc.h"
#include "cbb.h"
#include "external_eeprom.h"
#include "uart.h"

#pragma config WDTE = OFF

#define RESET_NOTHING       0
#define RESET_SCREEN        1

#define PASSWORD_LENGTH     4

// Global variables
char password[5] = "0000";

static unsigned char menu_index = 0;
static unsigned char star_pos = 0;
static unsigned char menu_pos = 0;

static char data[16];

extern int event_count;
extern unsigned char pos;

// Screen handling functions
static void init_config(void);
void display_dashboard(unsigned char event[], unsigned int speed);
unsigned char check_password(unsigned char key, unsigned char reset_flag);
unsigned char main_menu(unsigned char key, unsigned char reset_flag);
unsigned char view_log(unsigned char key, unsigned char reset_flag);
unsigned char set_time(unsigned char key, unsigned char reset_flag);
unsigned char clear_log(unsigned char key, unsigned char reset_flag);
unsigned char download_log(unsigned char key, unsigned char reset_flag);
unsigned char change_password(unsigned char key, unsigned char reset_flag);

static void read_data(unsigned int addr);
static void display_time(unsigned char hh, unsigned char mm, unsigned char ss);

static void init_config(void)
{
    //configure all the peripherals
    init_clcd();
    init_digital_keypad();
    init_adc();
    init_i2c(100000);
    init_ds1307();
    init_uart();
}

void main(void)
{
    init_config();

    unsigned char key, gr = 0;
    const char *gear[] = {"GN", "G1", "G2", "G3", "G4", "GR"};

    unsigned char screen_flag = DASHBOARD;
    unsigned char reset_flag = RESET_NOTHING;
    unsigned char previous_screen = 0;

    unsigned int speed;
    unsigned char event[3] = "ON";

    while (1)
    {
        speed = read_adc(CHANNEL0) / 10;

        if(speed > 99)
            speed = 99;

        key = read_digital_keypad(STATE);

        // Event detection only in dashboard
        if(screen_flag == DASHBOARD)
        {
            if(key == SW1)
            {
                //increment the gear
                if(gr < 5)
                {
                    gr++;
                    strcpy((char *)event, gear[gr]);

                    //store time and speed
                    log_car_event(event, speed);
                }
            }
            else if(key == SW2)
            {
                //decrement the gear
                if(gr > 0)
                {
                    gr--;
                    strcpy((char *)event, gear[gr]);

                    //store time and speed
                    log_car_event(event, speed);
                }
            }
            else if(key == SW3)
            {
                //collision
                strcpy((char *)event, "C ");

                //store time and speed
                log_car_event(event, speed);
            }
            else if(key == SW4 || key == SW5)
            {
                screen_flag = PASSWORD;
                clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
            }
        }

        // Check whether a new screen is entered
        if(screen_flag != previous_screen)
            reset_flag = RESET_SCREEN;
        else
            reset_flag = RESET_NOTHING;

        previous_screen = screen_flag;

        //switching between screens
        switch(screen_flag)
        {
            case DASHBOARD:
                display_dashboard(event, speed);
                break;

            case PASSWORD:
                screen_flag = check_password(key, reset_flag);
                break;

            case MAIN_MENU:
                screen_flag = main_menu(key, reset_flag);
                break;

            case VIEW_LOG:
                screen_flag = view_log(key, reset_flag);
                break;

            case SET_TIME:
                screen_flag = set_time(key, reset_flag);
                break;

            case CLEAR_LOG:
                screen_flag = clear_log(key, reset_flag);
                break;

            case DOWNLOAD_LOG:
                screen_flag = download_log(key, reset_flag);
                break;

            case CHANGE_PASSWORD:
                screen_flag = change_password(key, reset_flag);
                break;
        }

        // Menu selection is retained while moving between screens
        menu_pos = menu_index + star_pos;
    }
}

// Display dashboard
void display_dashboard(unsigned char event[], unsigned int speed)
{
    unsigned char clock_reg[3];
    unsigned char hh, mm, ss;

    clcd_print("TIME      EVT SP", LINE1(0));

    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);

    hh = ((clock_reg[0] >> 4) & 0x03) * 10 +
          (clock_reg[0] & 0x0F);

    mm = ((clock_reg[1] >> 4) & 0x07) * 10 +
          (clock_reg[1] & 0x0F);

    ss = ((clock_reg[2] >> 4) & 0x07) * 10 +
          (clock_reg[2] & 0x0F);

    display_time(hh, mm, ss);

    clcd_print((char *)event, LINE2(10));

    clcd_putch((speed / 10) + '0', LINE2(14));
    clcd_putch((speed % 10) + '0', LINE2(15));
}

static void display_time(unsigned char hh, unsigned char mm, unsigned char ss)
{
    clcd_putch((hh / 10) + '0', LINE2(0));
    clcd_putch((hh % 10) + '0', LINE2(1));
    clcd_putch(':', LINE2(2));

    clcd_putch((mm / 10) + '0', LINE2(3));
    clcd_putch((mm % 10) + '0', LINE2(4));
    clcd_putch(':', LINE2(5));

    clcd_putch((ss / 10) + '0', LINE2(6));
    clcd_putch((ss % 10) + '0', LINE2(7));
}

// Password screen
unsigned char check_password(unsigned char key, unsigned char reset_flag)
{
    static unsigned char index = 0;
    static char entered_password[5];

    if(reset_flag == RESET_SCREEN)
    {
        index = 0;
        memset(entered_password, '\0', sizeof(entered_password));

        clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
        clcd_print("ENTER PASSWORD", LINE1(0));
        clcd_print("____", LINE2(5));
    }

    if(key == SW1 && index < PASSWORD_LENGTH)
    {
        entered_password[index] = '1';
        clcd_putch('*', LINE2(5 + index));
        index++;
    }
    else if(key == SW2 && index < PASSWORD_LENGTH)
    {
        entered_password[index] = '0';
        clcd_putch('*', LINE2(5 + index));
        index++;
    }

    if(index == PASSWORD_LENGTH)
    {
        entered_password[4] = '\0';

        if(strcmp(entered_password, password) == 0)
        {
            clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
            clcd_print("LOGIN SUCCESS", LINE1(0));

            return MAIN_MENU;
        }
        else
        {
            clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
            clcd_print("WRONG PASSWORD", LINE1(0));
            clcd_print("TRY AGAIN", LINE2(0));

            index = 0;
            memset(entered_password, '\0', sizeof(entered_password));

            return PASSWORD;
        }
    }

    if(key == SW5)
    {
        index = 0;
        return DASHBOARD;
    }

    return PASSWORD;
}

// Main menu
unsigned char main_menu(unsigned char key, unsigned char reset_flag)
{
    char *menu[] = {
        "View Log       ",
        "Clear Log      ",
        "Download Log   ",
        "Set Time       ",
        "Change Password"
    };

    if(reset_flag == RESET_SCREEN)
    {
        menu_index = 0;
        star_pos = 0;
    }

    clcd_print(menu[menu_index], LINE1(1));

    if(menu_index < MENU_COUNT - 1)
        clcd_print(menu[menu_index + 1], LINE2(1));
    else
        clcd_print("                ", LINE2(0));

    if(star_pos == 0)
    {
        clcd_putch('*', LINE1(0));
        clcd_putch(' ', LINE2(0));
    }
    else
    {
        clcd_putch(' ', LINE1(0));
        clcd_putch('*', LINE2(0));
    }

    if(key == SW1)
    {
        if(star_pos == 1)
            star_pos = 0;
        else if(menu_index > 0)
            menu_index--;
    }
    else if(key == SW2)
    {
        if(star_pos == 0 && menu_index < MENU_COUNT - 1)
            star_pos = 1;
        else if(menu_index < MENU_COUNT - 2)
            menu_index++;
    }
    else if(key == SW4)
    {
        menu_pos = menu_index + star_pos;

        switch(menu_pos)
        {
            case 0:
                return VIEW_LOG;

            case 1:
                return CLEAR_LOG;

            case 2:
                return DOWNLOAD_LOG;

            case 3:
                return SET_TIME;

            case 4:
                return CHANGE_PASSWORD;
        }
    }
    else if(key == SW5)
    {
        return DASHBOARD;
    }

    return MAIN_MENU;
}

// Read one EEPROM record and format it for LCD
static void read_data(unsigned int addr)
{
    unsigned char log_data[LOG_SIZE];
    unsigned char i;

    for(i = 0; i < LOG_SIZE; i++)
        log_data[i] = read_external_eeprom(addr + i);

    data[0] = log_data[0];
    data[1] = log_data[1];
    data[2] = ':';
    data[3] = log_data[2];
    data[4] = log_data[3];
    data[5] = ':';
    data[6] = log_data[4];
    data[7] = log_data[5];
    data[8] = ' ';
    data[9] = log_data[6];
    data[10] = log_data[7];
    data[11] = ' ';
    data[12] = log_data[8];
    data[13] = log_data[9];
    data[14] = '\0';
}

// View Log
unsigned char view_log(unsigned char key, unsigned char reset_flag)
{
    static unsigned char index = 0;
    unsigned int addr;

    if(reset_flag == RESET_SCREEN)
    {
        index = 0;
        clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
        clcd_print("#  TIME     EV SP", LINE1(0));
    }

    if(event_count == 0)
    {
        clcd_print("NO LOGS AVAILABLE", LINE1(0));
        clcd_print("SW5 TO EXIT", LINE2(0));

        if(key == SW5)
            return MAIN_MENU;

        return VIEW_LOG;
    }

    addr = index * LOG_SIZE;
    read_data(addr);

    clcd_putch(index + '0', LINE2(0));
    clcd_putch(' ', LINE2(1));
    clcd_print(data, LINE2(2));

    if(key == SW1)
    {
        index++;

        if(index >= event_count)
            index = 0;
    }
    else if(key == SW2)
    {
        if(index == 0)
            index = event_count - 1;
        else
            index--;
    }
    else if(key == SW4)
    {
        return MAIN_MENU;
    }
    else if(key == SW5)
    {
        return DASHBOARD;
    }

    return VIEW_LOG;
}

// Clear Log
unsigned char clear_log(unsigned char key, unsigned char reset_flag)
{
    if(reset_flag == RESET_SCREEN)
    {
        clcd_write(CLEAR_DISP_SCREEN, INST_MODE);

        if(event_count == 0)
        {
            clcd_print("NO LOGS TO CLEAR", LINE1(0));
        }
        else
        {
            event_count = 0;
            pos = 0;

            clcd_print("LOGS CLEARED", LINE1(0));
        }
    }

    if(key == SW4 || key == SW5)
        return MAIN_MENU;

    return CLEAR_LOG;
}

// Download Log
unsigned char download_log(unsigned char key, unsigned char reset_flag)
{
    unsigned char i;

    if(reset_flag == RESET_SCREEN)
    {
        clcd_write(CLEAR_DISP_SCREEN, INST_MODE);

        if(event_count == 0)
        {
            clcd_print("NO LOGS AVAILABLE", LINE1(0));
        }
        else
        {
            clcd_print("OPEN TERA TERM", LINE1(0));
            clcd_print("DOWNLOADING...", LINE2(0));

            uart_puts("S.No TIME     EV SP\r\n");
            uart_puts("-------------------\r\n");

            for(i = 0; i < event_count; i++)
            {
                read_data(i * LOG_SIZE);

                uart_putch(i + '1');
                uart_puts("   ");
                uart_puts(data);
                uart_puts("\r\n");
            }

            uart_puts("-------------------\r\n");
        }
    }

    if(key == SW4 || key == SW5)
        return MAIN_MENU;

    return DOWNLOAD_LOG;
}

// Set Time
unsigned char set_time(unsigned char key, unsigned char reset_flag)
{
    static unsigned char hh, mm, ss;
    static unsigned char field = 0;

    unsigned char clock_reg;

    if(reset_flag == RESET_SCREEN)
    {
        clock_reg = read_ds1307(HOUR_ADDR);
        hh = ((clock_reg >> 4) & 0x03) * 10 +
             (clock_reg & 0x0F);

        clock_reg = read_ds1307(MIN_ADDR);
        mm = ((clock_reg >> 4) & 0x07) * 10 +
             (clock_reg & 0x0F);

        clock_reg = read_ds1307(SEC_ADDR);
        ss = ((clock_reg >> 4) & 0x07) * 10 +
             (clock_reg & 0x0F);

        field = 0;

        clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
        clcd_print("SET TIME", LINE1(0));
    }

    display_time(hh, mm, ss);

    if(key == SW1)
    {
        if(field == 0)
        {
            hh++;
            if(hh > 23)
                hh = 0;
        }
        else if(field == 1)
        {
            mm++;
            if(mm > 59)
                mm = 0;
        }
        else
        {
            ss++;
            if(ss > 59)
                ss = 0;
        }
    }
    else if(key == SW2)
    {
        field++;

        if(field > 2)
            field = 0;
    }
    else if(key == SW4)
    {
        write_ds1307(HOUR_ADDR, ((hh / 10) << 4) | (hh % 10));
        write_ds1307(MIN_ADDR, ((mm / 10) << 4) | (mm % 10));
        write_ds1307(SEC_ADDR, ((ss / 10) << 4) | (ss % 10));

        return MAIN_MENU;
    }
    else if(key == SW5)
    {
        return MAIN_MENU;
    }

    return SET_TIME;
}

// Change Password
unsigned char change_password(unsigned char key, unsigned char reset_flag)
{
    static char new_password[5];
    static char confirm_password[5];
    static unsigned char index = 0;
    static unsigned char confirm_flag = 0;

    if(reset_flag == RESET_SCREEN)
    {
        index = 0;
        confirm_flag = 0;

        memset(new_password, '\0', sizeof(new_password));
        memset(confirm_password, '\0', sizeof(confirm_password));

        clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
        clcd_print("NEW PASSWORD", LINE1(0));
        clcd_print("____", LINE2(5));
    }

    if(key == SW1 || key == SW2)
    {
        if(index < PASSWORD_LENGTH)
        {
            if(confirm_flag == 0)
            {
                new_password[index] = (key == SW1) ? '1' : '0';
            }
            else
            {
                confirm_password[index] = (key == SW1) ? '1' : '0';
            }

            clcd_putch('*', LINE2(5 + index));
            index++;
        }
    }

    if(index == PASSWORD_LENGTH)
    {
        index = 0;

        if(confirm_flag == 0)
        {
            confirm_flag = 1;

            clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
            clcd_print("CONFIRM PASSWORD", LINE1(0));
            clcd_print("____", LINE2(5));
        }
        else
        {
            confirm_password[4] = '\0';
            new_password[4] = '\0';

            if(strcmp(new_password, confirm_password) == 0)
            {
                strcpy(password, new_password);

                clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
                clcd_print("PASSWORD CHANGED", LINE1(0));
            }
            else
            {
                clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
                clcd_print("PASSWORD MISMATCH", LINE1(0));
            }

            return MAIN_MENU;
        }
    }

    if(key == SW5)
        return MAIN_MENU;

    return CHANGE_PASSWORD;
}

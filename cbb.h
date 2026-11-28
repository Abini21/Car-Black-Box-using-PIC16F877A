#ifndef CBB_H
#define CBB_H

#define DASHBOARD       0x01
#define PASSWORD        0x02
#define MAIN_MENU       0x03
#define VIEW_LOG        0x04
#define CLEAR_LOG       0x05
#define DOWNLOAD_LOG    0x06
#define SET_TIME        0x07
#define CHANGE_PASSWORD 0x08

#define MENU_COUNT      5
#define LOG_SIZE        10

extern char time[7];
extern int event_count;
extern unsigned char pos;

void display_dashboard(unsigned char event[], unsigned int speed);
void log_car_event(unsigned char event[], unsigned int speed);

unsigned char main_menu(unsigned char key, unsigned char reset_flag);
unsigned char view_log(unsigned char key, unsigned char reset_flag);
unsigned char clear_log(unsigned char key, unsigned char reset_flag);
unsigned char download_log(unsigned char key, unsigned char reset_flag);
unsigned char set_time(unsigned char key, unsigned char reset_flag);
unsigned char change_password(unsigned char key, unsigned char reset_flag);

#endif
/*
 * File:   cbb.h
 * Author: VS
 *
 * Created on 26 November, 2026, 12:10 PM
 */

#ifndef CBB_H
#define	CBB_H

#define     DASHBOARD_SCREEN           0x01
#define     PASSWORD_SCREEN            0x02
#define     MENU_SCREEN                0x03
#define     VIEW_LOG_SCREEN            0x04
#define     CHANGE_PWD_SCREEN          0x05
#define     SET_TIME_SCREEN            0x06

#define     RESET_NOTHING              0xF1
#define     RESET_PASSWORD             0xF2
#define     RESET_MENU                 0xF3
#define     RESET_VIEW_LOG             0xF4
#define     RESET_CHANGE_PWD           0xF5
#define     RESET_SET_TIME             0xF6

#define     RETURN_SUCCESS              0xFF
#define     RETURN_BACK                 0x00
#define     RETURN_NOTHING              0x01

/* eeprom map */
#define     LOG_POS_ADDR                0x68
#define     LOG_COUNT_ADDR              0x69
#define     PWD_ADDR                    0x70    // 0x70 - 0x73

#define     BLINK_RATE                  10      // loops per blink

void display_dashboard(char event[], unsigned int speed);
void log_event(char event[], unsigned int speed);
unsigned char check_password(unsigned char key,unsigned char reset_flag);
unsigned char display_menu(unsigned char key, unsigned char reset_flag);
void load_log_info(void);
unsigned char view_log(unsigned char key, unsigned char reset_flag);
void download_log(void);
void clear_log(void);
unsigned char change_password(unsigned char key, unsigned char reset_flag);
unsigned char set_time(unsigned char key, unsigned char reset_flag);
#endif	/* CBB_H */
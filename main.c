/*
 * File:   main.c
 * Author: VS
 *
 * Created on 25 November, 2026, 1:23 PM
 */


#include <xc.h>
#include "adc.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "cbb.h"
#include "clcd.h"
#include "i2c.h"
#include "external_eeprom.h"
#include"timers.h"
#include<string.h>
// wdt off
#pragma config WDTE = OFF

void init_config() {
    // init peripherals
    init_adc();
    init_digital_keypad();
    init_clcd();
    init_i2c(100000);
    init_ds1307();
    init_timer2();
    load_log_info();    // load log info

    PEIE =1;
    GIE =1;
}

void main(void) {
    init_config();
    const char gear[][3] = {"GN","GR","G1","G2","G3","G4"};
    unsigned int speed =0, key ;
    char event[3] = "ON";
    unsigned char gr =0;
    unsigned char menu_pos = 0;
    unsigned char screen_flag = DASHBOARD_SCREEN;
    unsigned char reset_flag = RESET_NOTHING;
    while (1) {
        // speed from pot
        speed = read_adc(CHANNEL0) / 10; // 0 to 99
        if(speed > 99)
            speed = 99;
        // gear and collision keys
        key = read_digital_keypad(STATE);
        if(key == SW1)
        {
            if(gr < 5)
            {
                gr++;
                strcpy(event, gear[gr]);
                log_event(event,speed);
            }
        }
        else if(key == SW2)
        {
            if(gr > 0)
            {
                gr--;
                strcpy(event, gear[gr]);
                log_event(event,speed);
            }
        }
        else if(key == SW3)
        {
            strcpy(event, "C");
            log_event(event,speed);
        }
        if(screen_flag == DASHBOARD_SCREEN && (key == SW4 || key ==SW5))
        {
            screen_flag = PASSWORD_SCREEN;
            reset_flag = RESET_PASSWORD;
            clear_display();
            clcd_print("ENTER PASSWORD",LINE1(0));
            // cursor on
            clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
            TMR2ON = 1;
        }

        // open selected item
        if(screen_flag == MENU_SCREEN && key == LPSW4)
        {
            switch(menu_pos)
            {
                case 0:
                    screen_flag = VIEW_LOG_SCREEN;
                    reset_flag = RESET_VIEW_LOG;
                    break;
                case 1:
                    download_log();
                    clear_display();
                    reset_flag = RESET_MENU;
                    break;
                case 2:
                    clear_log();
                    clear_display();
                    reset_flag = RESET_MENU;
                    break;
                case 3:
                    screen_flag = CHANGE_PWD_SCREEN;
                    reset_flag = RESET_CHANGE_PWD;
                    break;
                case 4:
                    screen_flag = SET_TIME_SCREEN;
                    reset_flag = RESET_SET_TIME;
                    break;
            }
        }
        // back to dashboard
        else if(screen_flag == MENU_SCREEN && key == LPSW5)
        {
            screen_flag = DASHBOARD_SCREEN;
            clear_display();
        }
        // back to menu
        else if((screen_flag == VIEW_LOG_SCREEN || screen_flag == CHANGE_PWD_SCREEN || screen_flag == SET_TIME_SCREEN) && key == LPSW5)
        {
            screen_flag = MENU_SCREEN;
            reset_flag = RESET_MENU;
            clear_display();
        }



        // screens
        switch(screen_flag)
        {
            case DASHBOARD_SCREEN:
                display_dashboard(event, speed);
                break;
            case PASSWORD_SCREEN :
                                switch(check_password(key,reset_flag))
                                {
                                    case RETURN_BACK :
                                        screen_flag = DASHBOARD_SCREEN;
                                        clear_display();
                                        clcd_print("ENTER PASSWORD",LINE1(0));
                                        // cursor off
                                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                                        TMR2ON = 0;
                                        break;

                                    case RETURN_SUCCESS :
                                        screen_flag = MENU_SCREEN;
                                        reset_flag = RESET_MENU;
                                        clear_display();
                                        clcd_print("ENTER PASSWORD",LINE1(0));
                                        // cursor off
                                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                                        TMR2ON = 0;
                                        clear_display();
                                        continue;   // keep RESET_MENU

                                 break;
                                }
                break;
            case MENU_SCREEN :
                menu_pos = display_menu(key, reset_flag);
                break;
            case VIEW_LOG_SCREEN :
                if(view_log(key, reset_flag) == RETURN_BACK)
                {
                    screen_flag = MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    clear_display();
                    continue;   // keep RESET_MENU
                }
                break;
            case CHANGE_PWD_SCREEN :
                if(change_password(key, reset_flag) != RETURN_NOTHING)
                {
                    screen_flag = MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    clear_display();
                    continue;
                }
                break;
            case SET_TIME_SCREEN :
                if(set_time(key, reset_flag) != RETURN_NOTHING)
                {
                    screen_flag = MENU_SCREEN;
                    reset_flag = RESET_MENU;
                    clear_display();
                    continue;
                }
                break;
        }

        reset_flag = RESET_NOTHING;
    }
}
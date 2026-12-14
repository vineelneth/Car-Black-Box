#include <xc.h>
#include "adc.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "cbb.h"
#include "clcd.h"
#include "i2c.h"
#include "external_eeprom.h"
#include<string.h>
#include"timers.h"

unsigned char time[7];  // HHMMSS
unsigned char log[11];

unsigned char pos = 0;
unsigned char log_count = 0;   // logs stored
extern unsigned char return_time;
extern volatile unsigned char sec;

unsigned char* menu[] = {"View Log    ", "Download Log", "Clear Log    ", "Change_pwd ", "Set_time   "};
static void display_time()
{

    unsigned char clock_reg[3];

    clock_reg[0] = read_ds1307(HOUR_ADDR); // hour bcd
    clock_reg[1] = read_ds1307(MIN_ADDR); // min bcd
    clock_reg[2] = read_ds1307(SEC_ADDR); // sec bcd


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
    time[6] = '\0';

    clcd_putch(time[4], LINE2(6));
    clcd_putch(time[5], LINE2(7));

}


void display_dashboard(char event[], unsigned int speed)
{
    clcd_print("TIME    EV    SP",LINE1(0));
    display_time();
    clcd_print(event, LINE2(9));

    clcd_putch((char)((speed/10) + '0') , LINE2(14));
    clcd_putch((char)((speed%10) + '0') , LINE2(15));


}


// call after i2c init
void load_log_info(void)
{
    pos = read_external_eeprom(LOG_POS_ADDR);
    log_count = read_external_eeprom(LOG_COUNT_ADDR);

    // eeprom empty first time
    if(pos > 9)
        pos = 0;
    if(log_count > 10)
        log_count = 0;
}


void log_event(char event[], unsigned int speed)
{
    unsigned char addr;

    // time + ev + sp

    display_time();
    strncpy((char *)log, (const char *)time, 6);
    log[6] = (unsigned char)event[0];
    log[7] = (event[1] != '\0') ? (unsigned char)event[1] : ' ';
    log[8] = (unsigned char)((speed / 10) + '0');
    log[9] = (unsigned char)((speed % 10) + '0');
    log[10] = '\0';

    // 10 bytes per log
    addr = (unsigned char)(pos * 10);
    eeprom_at24c04_str_write(addr, (char *)log);

    // next pos
    pos++;
    if(pos == 10)
        pos = 0;

    if(log_count < 10)
        log_count++;

    // save pos and count
    write_external_eeprom(LOG_POS_ADDR, pos);
    write_external_eeprom(LOG_COUNT_ADDR, log_count);
}


unsigned char check_password(unsigned char key,unsigned char reset_flag)
{

    static unsigned char user_pwd[4], saved_pwd[4];
    static unsigned char i, attempt;

    if(reset_flag == RESET_PASSWORD)
    {
        // read saved pwd
        saved_pwd[0] = read_external_eeprom(PWD_ADDR);
        saved_pwd[1] = read_external_eeprom(PWD_ADDR + 1);
        saved_pwd[2] = read_external_eeprom(PWD_ADDR + 2);
        saved_pwd[3] = read_external_eeprom(PWD_ADDR + 3);

        // default pwd 1111
        if(saved_pwd[0] == 0xFF)
        {
            saved_pwd[0] = '1';
            saved_pwd[1] = '1';
            saved_pwd[2] = '1';
            saved_pwd[3] = '1';
        }

        user_pwd[0] = '\0';
        user_pwd[1] = '\0';
        user_pwd[2] = '\0';
        user_pwd[3] = '\0';

        attempt = 3;
        i=0;
    }
    // read 4 digits
    if(key==SW4 && i<4)
    {
        user_pwd[i] = '0';
        i++;
        clcd_putch('*',LINE2(i + 4));
        return_time = 5;
    }
    else if(key==SW5 && i<4)
    {
        user_pwd[i] = '1';
        i++;
        clcd_putch('*',LINE2(i+4));
        return_time = 5;
    }


    // 5 sec timeout
    if(return_time == 0)
    {
        return RETURN_BACK;
    }

    // compare
    if(i==4)
    {
        if(strncmp(user_pwd, saved_pwd, 4) == 0)
        {
            TMR2ON = 0; // timer off
            clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
            clear_display();
            clcd_print("Login Success",LINE1(0));
            __delay_ms(1500);
            return RETURN_SUCCESS;
        }
        else
        {
            attempt--;
            if(attempt==0)
            {
                // blocked
                clear_display();
                clcd_write(DISP_ON_AND_CURSOR_OFF,INST_MODE);
                clcd_print("You are blocked ", LINE1(0));
                clcd_print("Wait for    sec ", LINE2(0));
                sec = 60;
                while(sec!=0)
                {
                    clcd_putch(sec/10+'0',LINE2(9));
                    clcd_putch(sec%10+'0',LINE2(10));

                    clcd_print("secs",LINE2(12));
                }
                attempt=3; // reset attempts
            }
            else
            {
                // try again
                clear_display();
                clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                clcd_print("Wrong password",LINE1(0));
                clcd_print("Attempt left ",LINE2(0));

                clcd_putch(attempt+'0',LINE2(14));
                __delay_ms(1500);
            }

            clear_display();
            clcd_print("ENTER PASSWORD",LINE1(0));
            // cursor on
            clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);
            i=0;
            return_time = 5;

        }
    }

    return RETURN_NOTHING;
}
unsigned char display_menu(unsigned char key, unsigned char reset_flag)
{
    static unsigned char menu_pos, select_pos; // 1 or 2

    if(reset_flag == RESET_MENU)
    {
        menu_pos   = 0;
        select_pos = 1;
    }

    if(key == SW4 && menu_pos <4)
    {
        menu_pos++;
        if(select_pos<2)
        {
            select_pos++;
        }
    }
    else if(key == SW5 && menu_pos > 0)
    {
        menu_pos--;
        if(select_pos > 1)
            select_pos--;
    }

    if(select_pos == 1)
    {
        clcd_putch('*',LINE1(0));
        clcd_putch(' ',LINE2(0));
        clcd_print(menu[menu_pos], LINE1(2));
        clcd_print(menu[menu_pos + 1], LINE2(2));
    }
    else
    {
        clcd_putch(' ',LINE1(0));
        clcd_putch('*',LINE2(0));
        clcd_print(menu[menu_pos - 1], LINE1(2));
        clcd_print(menu[menu_pos], LINE2(2));
    }

    return menu_pos;

}


// index 0 is oldest
static void read_log(unsigned char index, unsigned char rec[])
{
    unsigned char start, addr, i;

    // full, oldest at pos
    if(log_count == 10)
        start = pos;
    else
        start = 0;

    addr = (unsigned char)(((start + index) % 10) * 10);

    for(i = 0; i < 10; i++)
    {
        rec[i] = read_external_eeprom(addr + i);
    }
}


/* view log */
unsigned char view_log(unsigned char key, unsigned char reset_flag)
{
    static unsigned char index;
    unsigned char rec[10];
    unsigned char redraw = 0;
    if(reset_flag == RESET_VIEW_LOG)
    {
        index = 0;
        redraw = 1;
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        clear_display();

        if(log_count == 0)
        {
            clcd_print("No logs found", LINE1(0));
            __delay_ms(1500);
            return RETURN_BACK;
        }
        clcd_print("# TIME     EV SP", LINE1(0));
    }

    if(log_count == 0)
        return RETURN_BACK;

    if(key == SW4 && index < log_count - 1)
    {
        index++;
        redraw = 1;
    }
    else if(key == SW5 && index > 0)
    {
        index--;
        redraw = 1;
    }

    // redraw on change
    if(redraw)
    {
        read_log(index, rec);

        clcd_putch(index + '0', LINE2(0));
        clcd_putch(' ', LINE2(1));
        clcd_putch(rec[0], LINE2(2));
        clcd_putch(rec[1], LINE2(3));
        clcd_putch(':', LINE2(4));
        clcd_putch(rec[2], LINE2(5));
        clcd_putch(rec[3], LINE2(6));
        clcd_putch(':', LINE2(7));
        clcd_putch(rec[4], LINE2(8));
        clcd_putch(rec[5], LINE2(9));
        clcd_putch(' ', LINE2(10));
        clcd_putch(rec[6], LINE2(11));
        clcd_putch(rec[7], LINE2(12));
        clcd_putch(' ', LINE2(13));
        clcd_putch(rec[8], LINE2(14));
        clcd_putch(rec[9], LINE2(15));
    }

    return RETURN_NOTHING;
}



void download_log(void)
{
    unsigned char i;
    unsigned char rec[10];

    clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
    clear_display();

    if(log_count == 0)
    {
        clcd_print("No logs found", LINE1(0));
        __delay_ms(1500);
        return;
    }

    clcd_print("Downloading...", LINE1(0));
    
    clcd_print("Download done ", LINE1(0));
    __delay_ms(1500);
}


/* clear log */
void clear_log(void)
{
    pos = 0;
    log_count = 0;
    write_external_eeprom(LOG_POS_ADDR, pos);
    write_external_eeprom(LOG_COUNT_ADDR, log_count);

    clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
    clear_display();
    clcd_print("Logs cleared", LINE1(0));
    __delay_ms(1500);
}


/* change pwd, SW4=0 SW5=1 */
unsigned char change_password(unsigned char key, unsigned char reset_flag)
{
    static unsigned char new_pwd[4], re_pwd[4];
    static unsigned char i, stage;   // 0 new, 1 confirm

    if(reset_flag == RESET_CHANGE_PWD)
    {
        i = 0;
        stage = 0;
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        clear_display();
        clcd_print("Enter new pwd", LINE1(0));
    }

    if(key == SW4 && i < 4)
    {
        if(stage == 0)
            new_pwd[i] = '0';
        else
            re_pwd[i] = '0';
        i++;
        clcd_putch('*', LINE2(i + 4));
    }
    else if(key == SW5 && i < 4)
    {
        if(stage == 0)
            new_pwd[i] = '1';
        else
            re_pwd[i] = '1';
        i++;
        clcd_putch('*', LINE2(i + 4));
    }

    if(i == 4)
    {
        if(stage == 0)
        {
            stage = 1;
            i = 0;
            clear_display();
            clcd_print("Re-enter pwd", LINE1(0));
        }
        else
        {
            clear_display();
            if(strncmp(new_pwd, re_pwd, 4) == 0)
            {
                write_external_eeprom(PWD_ADDR, new_pwd[0]);
                write_external_eeprom(PWD_ADDR + 1, new_pwd[1]);
                write_external_eeprom(PWD_ADDR + 2, new_pwd[2]);
                write_external_eeprom(PWD_ADDR + 3, new_pwd[3]);

                clcd_print("Pwd changed", LINE1(0));
                __delay_ms(1500);
                return RETURN_SUCCESS;
            }
            else
            {
                clcd_print("Pwd mismatch", LINE1(0));
                clcd_print("Not changed", LINE2(0));
                __delay_ms(1500);
                return RETURN_BACK;
            }
        }
    }

    return RETURN_NOTHING;
}

/* set time, SW4 inc, SW5 next */
unsigned char set_time(unsigned char key, unsigned char reset_flag)
{
    static unsigned char hh, mm, ss, field;   // 0 HH, 1 MM, 2 SS
    static unsigned char blink;
    unsigned char reg;

    if(reset_flag == RESET_SET_TIME)
    {
        reg = read_ds1307(HOUR_ADDR);
        hh = ((reg >> 4) & 0x03) * 10 + (reg & 0x0F);
        reg = read_ds1307(MIN_ADDR);
        mm = ((reg >> 4) & 0x07) * 10 + (reg & 0x0F);
        reg = read_ds1307(SEC_ADDR);
        ss = ((reg >> 4) & 0x07) * 10 + (reg & 0x0F);

        field = 0;
        blink = 0;
        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
        clear_display();
        clcd_print("HH:MM:SS", LINE1(0));
        clcd_putch(':', LINE2(2));
        clcd_putch(':', LINE2(5));
    }

    if(key == SW4)
    {
        if(field == 0)
            hh = (hh + 1) % 24;
        else if(field == 1)
            mm = (mm + 1) % 60;
        else
            ss = (ss + 1) % 60;
        blink = 0;
    }
    else if(key == SW5)
    {
        field++;
        blink = 0;
        if(field == 3)
        {
            // save as bcd
            write_ds1307(HOUR_ADDR, ((hh / 10) << 4) | (hh % 10));
            write_ds1307(MIN_ADDR, ((mm / 10) << 4) | (mm % 10));
            write_ds1307(SEC_ADDR, ((ss / 10) << 4) | (ss % 10));

            clear_display();
            clcd_print("Time updated", LINE1(0));
            __delay_ms(1500);
            return RETURN_SUCCESS;
        }
    }
    blink++;
    if(blink == BLINK_RATE)
        blink = 0;

    // HH
    if(field == 0 && blink >= BLINK_RATE / 2)
    {
        clcd_putch(' ', LINE2(0));
        clcd_putch(' ', LINE2(1));
    }
    else
    {
        clcd_putch(hh / 10 + '0', LINE2(0));
        clcd_putch(hh % 10 + '0', LINE2(1));
    }
    // MM
    if(field == 1 && blink >= BLINK_RATE / 2)
    {
        clcd_putch(' ', LINE2(3));
        clcd_putch(' ', LINE2(4));
    }
    else
    {
        clcd_putch(mm / 10 + '0', LINE2(3));
        clcd_putch(mm % 10 + '0', LINE2(4));
    }
    // SS
    if(field == 2 && blink >= BLINK_RATE / 2)
    {
        clcd_putch(' ', LINE2(6));
        clcd_putch(' ', LINE2(7));
    }
    else
    {
        clcd_putch(ss / 10 + '0', LINE2(6));
        clcd_putch(ss % 10 + '0', LINE2(7));
    }

    return RETURN_NOTHING;
}
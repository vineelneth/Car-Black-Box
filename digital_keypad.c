#include <xc.h>
#include "digital_keypad.h"

#ifndef _XTAL_FREQ
#define _XTAL_FREQ 20000000
#endif

void init_digital_keypad(void)
{
    /* keypad as input */
    KEYPAD_PORT_DDR = KEYPAD_PORT_DDR | INPUT_LINES;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once = 1;
    unsigned char key;
    unsigned int count;

    if (mode == LEVEL_DETECTION)
    {
        return KEYPAD_PORT & INPUT_LINES;
    }
    else
    {
        if (((KEYPAD_PORT & INPUT_LINES) != ALL_RELEASED) && once)
        {
            once = 0;
            key = KEYPAD_PORT & INPUT_LINES;

            /* SW4, SW5 long press */
            if (key == SW4 || key == SW5)
            {
                count = 0;
                while ((KEYPAD_PORT & INPUT_LINES) == key)
                {
                    __delay_ms(10);
                    count++;
                    if (count > 100)
                    {
                        return key | 0x80;   // held 1 sec
                    }
                }
            }

            return key;
        }
        else if ((KEYPAD_PORT & INPUT_LINES) == ALL_RELEASED)
        {
            once = 1;
        }
    }

    return ALL_RELEASED;
}
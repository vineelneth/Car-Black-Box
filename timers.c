#include <xc.h>

void init_timer0(void)
{
    /* internal clock */
    T0CS = 0;
    
    /* prescaler to wdt */
    PSA = 1;

    TMR0 = 6;
    
    /* interrupt on */
    TMR0IE = 1;
}

void init_timer2(void)
{
    /* prescale 1:16 */
    T2CKPS0 = 1;
    T2CKPS1 = 1;

    /* period 250 */
    PR2 = 250;
    
    /* interrupt on */
    TMR2IE = 1;
       
    /* timer2 off for now */
    TMR2ON = 0;
    
    TMR2IF = 0;
}
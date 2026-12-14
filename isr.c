#include <xc.h>


unsigned char return_time;
volatile unsigned char sec = 0;

void __interrupt() isr(void)
{
    static unsigned int count = 0;
    
    if (TMR2IF == 1)
    {
        if (++count == 2000)
        {
            count = 0;
            
            if(return_time  > 0)
            {
                return_time--;
            }
            if(sec>0)
            {
                sec--;
            }
        }
        
        TMR2IF = 0;
    }
}
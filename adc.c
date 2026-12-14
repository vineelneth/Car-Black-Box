#include <xc.h>

void init_adc(void)
{
    /* right justified */
    ADFM = 1;
    
    /* adc on */
    ADON = 1;
}

unsigned short read_adc(unsigned char channel)
{
    unsigned short adc_reg_val;
    
    /* select channel */
    ADCON0 = (ADCON0 & 0xC7) | (channel << 3);
    
    /* start conversion */
    GO = 1;
    /* wait till done */
    while (nDONE);
    
    adc_reg_val = (ADRESH << 8) | ADRESL; // 10 bit
    
    return adc_reg_val;
}

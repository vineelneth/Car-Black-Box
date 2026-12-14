#include <xc.h>
#include "i2c.h"
#include "external_eeprom.h"

unsigned char read_external_eeprom(unsigned char addr)
{
    unsigned char data;
    
    i2c_start();
    i2c_write(EEPROM_SLAVE_WRITE);
    i2c_write(addr);
    i2c_rep_start();
    i2c_write(EEPROM_SLAVE_READ);
    data = i2c_read(0);
    i2c_stop();
    
    return data;
}

void write_external_eeprom(unsigned char addr, unsigned char data)
{
    i2c_start();
    i2c_write(EEPROM_SLAVE_WRITE);
    i2c_write(addr);
    i2c_write(data);
    i2c_stop();
    
    for(unsigned int i=3000;i--;);
}

void eeprom_at24c04_str_write(unsigned char memory_loc, char* data)
{
    while(*data!='\0')
    {
        write_external_eeprom(memory_loc,*data);
        data++;
        memory_loc++;
    }
}
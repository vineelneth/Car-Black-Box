/* 
 * File:   external_eeprom.h
 */

#ifndef EXTERNAL_EEPROM_H
#define	EXTERNAL_EEPROM_H

#define EEPROM_SLAVE_WRITE            0b10100000 // 0xA0
#define EEPROM_SLAVE_READ             0b10100001 // 0xA1


unsigned char read_external_eeprom(unsigned char addr);
void write_external_eeprom(unsigned char addr, unsigned char data);
void eeprom_at24c04_str_write(unsigned char addr, char* log);
#endif	/* EXTERNAL_EEPROM_H */


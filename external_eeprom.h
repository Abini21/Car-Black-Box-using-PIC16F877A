#ifndef EXTERNAL_EEPROM_H
#define EXTERNAL_EEPROM_H

#define SLAVE_READ_E    0xA1
#define SLAVE_WRITE_E   0xA0

void write_external_eeprom(unsigned int address, unsigned char data);
unsigned char read_external_eeprom(unsigned int address);
void eeprom_at24c04_str_write(unsigned int memory_loc, const char *data);

#endif

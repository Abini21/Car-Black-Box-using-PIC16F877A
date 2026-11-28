#include <xc.h>
#include "main.h"
#include "external_eeprom.h"
#include "i2c.h"

void write_external_eeprom(unsigned int address, unsigned char data)
{
    unsigned char slave_address = SLAVE_WRITE_E;

    if (address > 255)
        slave_address = SLAVE_WRITE_E | 0x02;

    if (address > 511)
        return;

    i2c_start();
    i2c_write(slave_address);
    i2c_write((unsigned char)address);
    i2c_write(data);
    i2c_stop();

    for (unsigned int wait = 3000; wait--;);
}

unsigned char read_external_eeprom(unsigned int address)
{
    unsigned char data;
    unsigned char slave_address = SLAVE_WRITE_E;

    if (address > 255)
        slave_address = SLAVE_WRITE_E | 0x02;

    if (address > 511)
        return 0;

    i2c_start();
    i2c_write(slave_address);
    i2c_write((unsigned char)address);
    i2c_start();
    i2c_write(slave_address | 1);
    data = i2c_read(0);
    i2c_stop();

    return data;
}

void eeprom_at24c04_str_write(unsigned int memory_loc, const char *data)
{
    while (*data != '\0' && memory_loc <= 511)
    {
        write_external_eeprom(memory_loc, *data);
        data++;
        memory_loc++;
    }
}

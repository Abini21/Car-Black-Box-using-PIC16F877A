#include <xc.h>
#include "uart.h"

void init_uart(void)
{
    // 9600 Baud
    TRISC6 = 0;  // TX as output
    TRISC7 = 1;  // RX as input

    BRGH = 1;
    SPBRG = 129;

    SYNC = 0;
    SPEN = 1;

    TXEN = 1;
    CREN = 1;
}

void uart_putch(unsigned char data)
{
    while(!TXIF);
    TXREG = data;
}

void uart_puts(const char *str)
{
    while(*str)
    {
        uart_putch(*str++);
    }
}
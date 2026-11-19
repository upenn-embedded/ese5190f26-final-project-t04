#include <stdio.h>

#include "uart.h"

int main(void)
{
    uart_init();
    printf("READY,OFF\r\n");

    for (;;) {
        /* UART bring-up only. */
    }
}

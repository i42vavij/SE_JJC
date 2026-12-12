#include <stdint.h>
#include "lpc2378.h" 
#include "uart.h"


volatile uint8_t flags;


const char* uint8_tToString(uint8_t number)
{
    static char sNumber[3];
    if(number >= 100)
    {
        sNumber[0] = (number / 100) + '0';
        number %= 100;
        if(number >= 10)
            sNumber[1] = (number / 10) + '0';
        else
            sNumber[1] = '0'; 
        number %= 10;
        sNumber[2] = number + '0'; 
    }
    else if(number >= 10)
    {
        sNumber[0] = (number / 10) + '0';
        number %= 10;
        sNumber[1] = number + '0';
        sNumber[2] = 0;
    }
    else
    {
        sNumber[0] = number + '0';
        sNumber[1] = 0;
        sNumber[2] = 0;
    }

    return sNumber;
}

void delay_ms(uint32_t ms)
{
    if (ms == 0u)
        return;

    T0TCR = 2u;
    T0TCR = 1u;
    while (T0TC < ms)
    {
        // Espera activa
    }
    T0TCR = 0u;
}

/* Required by startup.S */
void irq_handler_c(void)
{
    if (VICIRQStatus & (1u << 14))
    {
        flags |= (1u << 0);
        T0TC = 0;
        EXTINT = (1u << 0);
    }
    else if(VICIRQStatus & (1u << 4))
    {
        if(T0IR & (1u << 0))
        {
            flags |= (1u << 1);
            T0IR = (1u << 0);
        }   
    }
}

/* Required by startup.S */
void fiq_handler_c(void)
{
    for (;;) {
    }
}

int main(void)
{
    // configuramos el puerto como GPIO, valor 00. Página:
    PINSEL4 &= ~(0b1100001111111111111111);
    // habrá que configurar el pin 2.10 no como GPIO si no como EINT0!! (valor 01)
    PINSEL4 |= (1u << 20);

    // 8 bits bajos como salidas
    FIO2DIR0 = 255u;
    // bit 10 como entrada
    FIO2DIR1 &= ~(1 << 2);

    // vamos a fijar la entrada con resistencia pull-up
    // página  156!
    PINMODE4 &= ~(3u << 20);

    lpc_uart myUart1;
    uint8_t err = uart_init(1, 9600, &myUart1);
    if(err == ERR_UART_OK)
    {
        FIO2SET0 = (1u << 0);
    }
    else if (err == ERR_UART_INVALID_UART)
    {
        FIO2SET0 = (1u << 1);
    }
    else if (err == ERR_UART_INVALID_BAUDS)
    {
        FIO2SET0 = (1u << 2);
    }
    else
        FIO2SET0 = (1u << 3);
    if(myUart1.configured)
        uart_print(&myUart1, "hola, versión 2!\r\n");

    EXTMODE |= (1u << 0);
    EXTPOLAR &= ~(1u << 0);
    EXTINT = (1u << 0);
    VICIntSelect &= ~(1u << 14);
    
    PCLKSEL0 &= ~(1u << 3);
    PCLKSEL0 |= (1u << 2);
    T0PR = 3999u;
    T0MR0 = 5000;
    T0MCR = 3u;
    T0IR = 0xFFu;
    VICIntSelect &= ~(1u << 4);

    uint8_t counter = 0;
    flags = 0;

    VICIntEnable |=(1u << 14);
    VICIntEnable |=(1u << 4);
    T0TCR = 1u;
    while(1)
    {
        uart_print(&myUart1, "me voy a dormir! \r\n");
        PCON |= (1u << 0);
        if(flags)
        {
            if (flags & (1u << 0))
                uart_print(&myUart1, "botón pulsado!\r\n ");
            else
                uart_print(&myUart1, "tiempo expirado!\r\n "); 
            counter++;
            FIO2CLR0 = ~counter; 
            FIO2SET0 = counter;
            uart_print(&myUart1, "printing number: ");
            uart_print(&myUart1, uint8_tToString(counter));
            uart_print(&myUart1, "\r\n");
            flags = 0;
        }
    }
    return 0;
}
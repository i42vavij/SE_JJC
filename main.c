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
    // configuramos el puerto como GPIO, valor 00. Pagina: 162
    PINSEL4 &= ~(0b1100001111111111111111);
    // habra que configurar el pin 2.10 no como GPIO si no como EINT0!! (valor 01)
    PINSEL4 |= (1u << 20);

    // 8 bits bajos como salidas
    FIO2DIR0 = 255u;
    // bit 10 como entrada
    FIO2DIR1 &= ~(1 << 2);

    // vamos a fijar la entrada con resistencia pull-up
    // pagina  156!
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

    // interrupcion EINT0 por flanco y no por nivel, pag 37
    EXTMODE |= (1u << 0);
    // como flanco de bajada, pag 37
    EXTPOLAR &= ~(1u << 0);
    // reset causa de disparo, limpiamos cualquier interrupcion pendiente, pag 35
    EXTINT = (1u << 0);
    // EINT0 como IRQ no FIQ, pag 90
    VICIntSelect &= ~(1u << 14);

    // timer0
    // fuente de reloj: bits 3:2 de PCLKSEL0 a 01, no dividimos el oscilador de 4MHz, pag 62
    PCLKSEL0 &= ~(1u << 3);
    PCLKSEL0 |= (1u << 2);

    // prescaler: Ftc = PCLKSEL_timer / (T0PR + 1) = 4MHz / 4000 = 1000Hz
    // asi T0TC (pag 556) se incrementa cada 1ms
    T0PR = 3999u;

    // cada cuantos ms quiero interrupcion, empezamos con 1 segundo
    T0MR0 = 1000u;
    // MR0I y MR0R a 1: al llegar a T0MR0 dispara interrupcion y resetea el timer
    T0MCR = 3u;
    // resetea interrupciones, al completo y no solo el bit del canal match 0
    T0IR = 255u;
    // timer0 como IRQ no FIQ, pag 90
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
        if(flags & (1u << 0))
        {
            T0MR0 = T0MR0 * 2u;
            if(T0MR0 > 32000u)
                T0MR0 = 1000u;
            uart_print(&myUart1, "botón pulsado! nuevo periodo: ");
            uart_print(&myUart1, uint8_tToString(T0MR0 / 1000u));
            uart_print(&myUart1, " s\r\n");
        }

        // bit 1 de flags: lo marca irq_handler_c() cuando salta el timer0
        if(flags & (1u << 1))
        {
            // el timer ha saltado: ahora es el unico que incrementa el contador
            counter++;
            // apagamos los LEDs que deben estar a 0
            FIO2CLR0 = ~counter;
            // y encendemos los que deben estar a 1
            FIO2SET0 = counter;
            uart_print(&myUart1, "tiempo expirado! printing number: ");
            uart_print(&myUart1, uint8_tToString(counter));
            uart_print(&myUart1, "\r\n");
        }
        
        flags = 0;
    }
    return 0;
}
/* timer0_eint0.c
 * Timer0 interrupt toggles P0.3 every 500 ms (VIC slot 0).
 * EINT0 (P0.1, falling edge) toggles P0.4 (VIC slot 1).
 * Assumes PCLK = 15 MHz 
 */
#include <lpc21xx.h>

#define LED1            (1<<3)          /* P0.3 */
#define LED2            (1<<4)          /* P0.4 */
#define SLOT_ENABLE     (1<<5)
#define CH_TIMER0       4
#define CH_EINT0        14

void exint0_isr(void) __irq
{
    EXTINT = 1<<0;                      /* clear EINT0 flag */
    if (IOPIN0 & LED2) IOCLR0 = LED2;
    else               IOSET0 = LED2;
    VICVectAddr = 0;                    /* end of interrupt */
}

void timer0_isr(void) __irq
{
    if (IOPIN0 & LED1) IOCLR0 = LED1;
    else               IOSET0 = LED1;
    T0IR = 1<<0;                        /* clear MR0 flag */
    VICVectAddr = 0;
}

int main(void)
{
    IODIR0 |= LED1 | LED2;

    
    EXTMODE  |= 1<<0;                   /* edge triggered */
    EXTPOLAR &= ~(1<<0);                /* falling edge */
    PINSEL0  |= 3<<2;                   /* P0.1 = EINT0 */
    EXTINT    = 1<<0;                   /* clear any false flag */

    
    T0TCR = 2;                          /* hold in reset */
    T0PR  = 15000 - 1;
    T0MR0 = 500 - 1;
    T0MCR = 3;                          /* interrupt and reset on MR0 */
    T0IR  = 1<<0;

    
    VICIntSelect = 0;                   /* all sources are IRQ */
    VICVectAddr0 = (unsigned long)timer0_isr;
    VICVectCntl0 = SLOT_ENABLE | CH_TIMER0;
    VICVectAddr1 = (unsigned long)exint0_isr;
    VICVectCntl1 = SLOT_ENABLE | CH_EINT0;
    VICIntEnable = (1<<CH_TIMER0) | (1<<CH_EINT0);

    T0TCR = 1;                          /* start the timer last */
    while (1);
}

# lpc2129-practice

Practice programs for the LPC2129 (ARM7), written in embedded C and tested in the Keil uVision simulator.

## Programs:

**interrupts/timer0_eint0.c**
Timer0 interrupt toggles an LED on P0.3 every 500 ms. An external interrupt (EINT0 on P0.1, falling edge) toggles an LED on P0.4. Timer0 is in VIC slot 0 and EINT0 in slot 1, so Timer0 gets served first if both come together.

**uart/uart0_polling.c**
Asks for a name over UART0 (9600 baud, 8N1), echoes each character as it is typed, and then prints "HELLO" with the name. It waits for data by checking the U0LSR status bits (polling).

**uart/uart0_ringbuffer.c**
UART0 receive interrupt with a small ring buffer (size 8). The ISR stores each received byte in the buffer, and the main loop sends them back (echo) while an LED keeps blinking. This shows the CPU is free to do other work instead of waiting for input.

## Notes:
P0.1 is used as RxD0 in the UART programs and as EINT0 in the interrupt program, so these are separate programs and are not meant to be combined.
Assumes PCLK = 15 MHz, which comes from the default Keil Startup.s settings.

## Tools:
Keil uVision4 (simulator), Git

## What I learned:
-  In the ISR I must clear the peripheral flag and write 0 to VICVectAddr.
- UART baud divisor = PCLK / (16 x baud), so 98 for 9600 baud at 15 MHz. The DLAB bit decides whether I am writing the divisor or the data registers.
- The hardware FIFO covers the ISR being late, and the ring buffer covers the main loop being slow.
  

## Bugs I fixed:
- **Interrupts never ran in Keil.** CPSR showed IRQ was disabled, and address 0 held - (__scatterload) instead of the vector table. The linker was not placing Startup.s first. I fixed it by ticking "Use Memory Layout from Target Dialog" in the linker options.
- **UART receive ISR never read the byte.** I masked U0IIR with 0x0E but compared it with the unmasked values (0xC4 and 0xCC), so the condition was never true. The fix was to compare with 0x04 and 0x0C.

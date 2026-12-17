# \# lpc2129-practice

# 

# Practice programs for the LPC2129 (ARM7), written in embedded C and tested in the Keil uVision simulator.

# 

# \## Programs

# 

# \*\*`interrupts/timer0\_eint0.c`\*\*

# Timer0 interrupt toggles an LED on P0.3 every 500 ms. An external interrupt (EINT0 on P0.1, falling edge) toggles an LED on P0.4. Timer0 is in VIC slot 0 and EINT0 in slot 1, so Timer0 gets served first if both come together.

# 

# \*\*`uart/uart0\_polling.c`\*\*

# Asks for a name over UART0 (9600 baud, 8N1), echoes each character as it is typed, and then prints "HELLO" with the name. It waits for data by checking the U0LSR status bits (polling).

# 

# \*\*`uart/uart0\_ringbuffer.c`\*\*

# UART0 receive interrupt with a small ring buffer (size 8). The ISR stores each received byte in the buffer, and the main loop sends them back (echo) while an LED keeps blinking. This shows the CPU is free to do other work instead of waiting for input.

# 

# \*\*`rfid/RFD\_UART.c`\*\*

# Reads a 12-character ID from an EM-18 RFID reader on UART0, compares the first 10 characters with a stored ID and shows "ID detected" or the failure message on an 8-bit LCD. Tested in the Keil simulator by typing the ID into the UART #1 window.

# 

# \*\*`i2c\_eeprom/i2c\_eeprom.c`\*\*

# I2C master on LPC2129 talking to a 24C02 EEPROM: start, stop, restart, byte write and random read. There is no EEPROM chip in the Keil simulator, so it was checked by stepping through the I2C registers (I2STAT, I2CONSET, I2DAT) and not on real hardware yet.

# 

# \*\*`spi/spi\_74hc595\_walking\_led.c`\*\*

# SPI0 master (mode 0) sending bytes to a 74HC595 shift register. One LED moves from Q0 to Q7 and back. The latch pin is driven from P0.7, so the LEDs only change after all 8 bits have shifted in. In the Keil simulator I checked the latch pin (P0.7) in the Logic Analyzer and the SPIF flag setting and clearing after each byte. The simulator does not draw the SCK and MOSI pins, so a real hardware test is still to do.

# 

# \*\*`spi/spi\_mcp3204\_adc.c`\*\*

# SPI0 master reading an MCP3204 12-bit ADC (channel 2) and printing the result on UART0. The read is 3 SPI bytes (start/channel bits, then the 12-bit result comes back); SCK is about 937 kHz to stay under the 1 MHz limit at 3.3 V. The simulator has no MCP3204, so it was not tested against a real chip. The SPI transfer itself was checked through the SPIF flag.

# 

# \## Notes

# 

# Assumes PCLK = 15 MHz (set through the PLL settings in Startup.s).

# 

# \## Tools

# 

# Keil uVision4 (simulator), Git

# 

# \## What I learned

# 

# \- In the ISR, I must clear the peripheral flag and write 0 to `VICVectAddr`.

# \- UART baud divisor = PCLK / (16 x baud), so 98 for 9600 baud at 15 MHz. The DLAB bit decides whether I am writing the divisor or the data registers.

# \- The hardware FIFO covers the ISR being late, and the ring buffer covers the main loop being slow.

# \- \*\*I2C\*\* has only 2 wires: SCL and SDA. Both lines are open-drain, so any device (master or slave) can only pull a line low or release it, and the pull-up resistor takes it high. Nobody drives a line high, so devices can share the bus without shorting. That is why it supports multiple masters and multiple slaves, with each slave accessed by its address. Multiple masters are handled by arbitration (a master that sends 1 but reads 0 on SDA loses and backs off) and by clock synchronisation on SCL. A slave pulls SCL low only when it needs clock stretching. The speed is limited (100 kHz standard, 400 kHz fast) because a released line rises slowly through the pull-up resistor. It is half-duplex, and it has addresses, ACK/NACK and START/STOP.

# \- \*\*SPI\*\* has 4 wires: SCK, MISO, MOSI and SS. Each slave has its own SS line, and a slave is selected by pulling its SS low. Only the selected slave drives MISO. The other slaves keep MISO in high-impedance, which prevents shorting and corruption on the shared wire. SPI is much faster than I2C (several MHz up to tens of MHz) because its pins are push-pull, so both edges are driven actively and no pull-up resistor slows the rise. It is full duplex: every write is also a read, so to read a slave you must send something (dummy bytes). It has no addresses and no ACK, so the master can't tell whether a slave is connected. Each extra slave needs one extra SS pin, and the master and slave must use the same mode (CPOL/CPHA).

# 

# \## Bugs I fixed

# 

# \- Interrupts never ran in Keil. CPSR showed IRQ was disabled, and address 0 held `- (\_\_scatterload)` instead of the vector table. The linker was not placing Startup.s first. I fixed it by ticking "Use Memory Layout from Target Dialog" in the linker options.

# \- UART receive ISR never read the byte. I masked U0IIR with 0x0E but compared it with the unmasked values (0xC4 and 0xCC), so the condition was never true. The fix was to compare with 0x04 and 0x0C.


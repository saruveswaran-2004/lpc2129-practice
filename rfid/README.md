# RFID card check (EM-18) on LPC2129

A small program that reads a card ID from an EM-18 RFID reader over UART0 and checks it against stored IDs. It prints the result back on UART.

## What it does

1. Sets up UART0 at 9600 baud and prints `READY`.
2. Waits for 12 characters. The EM-18 sends 12 bytes for every card: 10 characters of ID and 2 characters of checksum.
3. Echoes each character back as it arrives.
4. Compares only the first 10 characters with the stored IDs. The 2 checksum characters are not checked.
5. Prints `Card 1`, `Card 2` or `Not detected`.
6. Goes back and waits for the next card.

## Hardware

* LPC2129
* EM-18 RFID reader (125 kHz), TX pin to P0.1 (RXD0)
* 125 kHz card or key tag 

## Files

* `rfid\_uart\_id\_detect.c` - the program

## How I tested it

I have not tried it on a real EM-18 yet. I tested it in the Keil uVision simulator by typing 12 characters into the UART #1 window, as if I were the reader.

|Typed|Output|
|-|-|
|`4A00123456AB`|Card 1|
|`4A00123457AB`|Not detected|

Pressing Enter in the UART #1 window sends an extra character, so I type exactly 12 characters.

## Things I learned

* A string like `"4A00123456"` takes 11 bytes, because the compiler adds a `'\\0'` at the end. The array I read into (`id\[13]`) needs 13 for the same reason.
* `id == "..."` compares addresses, not text. The characters have to be compared one by one.
* Declarations must be at the top of the block in Keil's C, or it gives error #268.
* The UART baud and `delay\_ms` use PCLK = 15 MHz in the numbers. The Keil UART window showed PCLK as 3 MHz, because I have not set up the PLL in this program. It works in the simulator, but needs fixing before using the real reader.

## To do

* Set up the PLL so the baud rate is really 9600
* Try it on a real EM-18
* Show the result on the LCD
* Use the result to drive a relay or servo


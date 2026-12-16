# I2C master with a 24C02 EEPROM on LPC2129

I2C master code for the LPC2129 using its I2C0 block. It talks to a 24C02 EEPROM (256 bytes) and prints the results on UART0.

## What it does

- Writes one byte and reads it back
- Writes a page (several bytes) and reads them back in a row
- Writes data that crosses a page boundary, by splitting it at the boundary
- Prints the values on UART0 and says PASS or FAIL

## Hardware

| SCL0 | P0.2 |
| SDA0 | P0.3 |
| UART0 TXD0 | P0.0 |

- 4.7k pull-up resistors from SCL and SDA to 3.3V. The LPC2129 pins do not have them, so they are needed.
- 24C02 with A0, A1 and A2 connected to GND, so the address byte is 0xA0 for write and 0xA1 for read.

## Functions

| Function | What it does |
|---|---|
| `i2c_init` | Sets the pins, the speed (100 kHz) and switches I2C on |
| `i2c_start`, `i2c_restart`, `i2c_stop` | START, repeated START and STOP |
| `i2c_write` | Sends one byte (address or data) |
| `i2c_read_ack`, `i2c_read_nack` | Receives a byte. NACK is used for the last byte |
| `eeprom_write`, `eeprom_read` | One byte |
| `eeprom_write_page`, `eeprom_read_n` | Many bytes in one transaction |
| `eeprom_write_buf` | Splits data at the 8 byte page boundary |
| `eeprom_ack_poll` | Waits until the chip finishes its internal write (up to 5 ms) |

## How it works

- Every step of the I2C block ends with the SI flag. I wait for SI, then I2STAT tells what happened (0x08 START, 0x18 address and write ACKed, 0x28 data ACKed, 0x10 repeated START, 0x40 address and read ACKed, 0x50 data received with ACK, 0x58 data received with NACK).
- A read needs a write first, to tell the EEPROM which location to read. Then a repeated START and the address with the read bit.
- The master sends NACK after the last byte it wants. Then the EEPROM lets go of SDA and the STOP works.
- After a write the EEPROM is busy for about 5 ms and does not answer. So I keep sending START and the address until it ACKs (0x18) instead of using a fixed delay.
- A page of the 24C02 is 8 bytes (0x00-0x07, 0x08-0x0F, ...). If a page write goes past the end of a page, the address wraps to the start of the same page and old data is overwritten. `eeprom_write_buf` avoids this.

## Output expected if it works

```
I2C EEPROM TEST
byte 0x05  : 55
page 0x10  : 11 22 33 44 PASS
cross 0x2E : AA BB CC DD EE PASS
```

## Status

Tested in the Keil simulator only. The program builds, UART0 prints, and I stepped
through the I2C functions and checked I2STAT: 0x20 after the address(word_addr+w sent,no chip replied), because the simulator has no EEPROM.

Not tested on a real 24C02 yet, so the PASS / FAIL lines are not verified.


## Things I learned

- A device only pulls the I2C lines LOW. The pull-up resistor makes them HIGH. That is why many devices share two wires.
- The EEPROM address byte is 1010 A2 A1 A0 R/W. Bigger EEPROMs (24C04, 08, 16) use P bits in place of the A pins to reach more memory.
- Clearing SI is the "go" signal for the I2C hardware. I2DAT can be read only while SI is 1.
- STA is cleared first, so the hardware does not send another START when SI is cleared.
- `&= ~(1<<n)` clears a bit and `|= (1<<n)` sets it.

## To do

- Test on a real board with a 24C02
- Try a bigger EEPROM (24C16) using the P bits

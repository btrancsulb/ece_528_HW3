# ECE 528/L Homework 3

Answers for the eUSCI UART and SPI review. The C functions are in `eusci.c`. Register bit positions follow the eUSCI chapter of the MSP432 Technical Reference Manual. Pin functions follow the MSP432P401R datasheet (SLAS826E). SMCLK is 12 MHz.

## 1. eUSCI_A UART registers

`UCAxBRW` holds `UCBRx`, the 16-bit prescaler of the baud-rate generator. In oversampling mode the bit clock is built from `BRCLK / (16 * UCBRx)`, with the fractional part supplied by `UCAxMCTLW`. The register can be changed only while `UCSWRST = 1`.

`UCAxMCTLW` holds the modulation that corrects the fractional part of the divider.

| Field | Bits | Mask | Function |
|---|---|---|---|
| `UCBRSx` | 15–8 | `0xFF00` | Second modulation stage |
| `UCBRFx` | 7–4 | `0x00F0` | First modulation stage, used when oversampling |
| `UCOS16` | 0 | `0x0001` | 1 enables 16-times oversampling |

`UCAxCTLW0` selects the character format and the BRCLK source. Configuration bits are written while `UCSWRST` (bit 0, `0x0001`) is set.

| Field | Bits | Mask | Function |
|---|---|---|---|
| `UCPEN` | 15 | `0x8000` | 1 enables parity |
| `UCPAR` | 14 | `0x4000` | 0 odd parity, 1 even parity |
| `UCMSB` | 13 | `0x2000` | 1 sends the MSB first |
| `UC7BIT` | 12 | `0x1000` | 0 is 8-bit data, 1 is 7-bit data |
| `UCSPB` | 11 | `0x0800` | 0 is one stop bit, 1 is two |
| `UCMODEx` | 10–9 | `0x0600` | UART mode when `UCSYNC = 0` |
| `UCSYNC` | 8 | `0x0100` | 0 is asynchronous UART |
| `UCSSELx` | 7–6 | `0x00C0` | BRCLK source |
| `UCSWRST` | 0 | `0x0001` | 1 holds the module in reset |

`UCAxRXBUF` is the receive buffer. Reading it returns the received character and clears `UCRXIFG` together with the receive-error flags.

`UCAxTXBUF` is the transmit buffer. Writing a byte loads the transmitter. The byte is moved into the shift register when the previous character has finished, and `UCTXIFG` is set when the buffer can accept another byte.

## 2. UCAxSTATW

`UCAxSTATW` reports whether the module is busy, whether the latest received character had an error, and whether loopback is enabled.

| Condition | Bit | Mask |
|---|---|---|
| Transmitting or receiving | `UCBUSY`, bit 0 | `0x0001` |
| Framing error (stop bit was low) | `UCFE`, bit 6 | `0x0040` |
| Overrun (new byte arrived before `UCAxRXBUF` was read) | `UCOE`, bit 5 | `0x0020` |
| Parity error | `UCPE`, bit 4 | `0x0010` |
| Any of those receive errors | `UCRXERR`, bit 2 | `0x0004` |

`UCBUSY` is set for either a transmit or a receive in progress. There is no status bit that means "transmitting only."

Unread data in the RX buffer is not a `UCAxSTATW` bit. It is `UCRXIFG`, bit 0 (`0x0001`) of `UCAxIFG`. Reading `UCAxRXBUF` clears it.

## 3. UCAxBRW for 115200 baud

```
N = fBRCLK / baud = 12,000,000 / 115200 = 104.1666...
```

`N` is greater than 16, so oversampling is required:

```
UCBRx  = INT(N / 16) = INT(6.5104) = 6
UCBRFx = INT((6.5104 - 6) * 16) = INT(8.1666) = 8
```

The fractional part of `N` is `0.1666`. In the `UCBRSx` table that value falls in the row starting at `0.1430`, whose setting is `0x20`.

`UCAxBRW` receives only the prescaler:

```
UCAxBRW = 0x0006
```

## 4a. UART2_Init

`UART2_Init` in `eusci.c` configures eUSCI_A2 for 115200 baud, 8 data bits, no parity, one stop bit, MSB first, and SMCLK. The resulting words are:

```
UCAxCTLW0 = 0x2081   while held in reset, then UCSWRST is cleared
UCAxBRW   = 0x0006
UCAxMCTLW = 0x2081
```

On the MSP432P401R, P3.2 is `UCA2RXD` and P3.3 is `UCA2TXD`. The homework prompt names those pins in the other order. The module function is fixed by the silicon, so the code selects both pins (`0x000C` on `P3SEL0`) and maps them from the datasheet: port-map value `0x0D` on P3.2 and `0x0E` on P3.3. That mapping is also the reset default.

## 4b. UART waveform for 0xF1, then 0x55

The line idles high. Each byte is a low start bit, eight data bits with the MSB first, and a high stop bit. One bit is `1/115200`, about 8.68 µs. The line then stays idle for 50 ms before the next start bit.

`0xF1` is `1111 0001`. `0x55` is `0101 0101`.

```
        start                          stop          50 ms idle           start                          stop
0xF1:  0  1  1  1  1  0  0  0  1  1     ...............................  0  0  1  0  1  0  1  0  1  1
       |  D7 D6 D5 D4 D3 D2 D1 D0 |                                      |  D7 D6 D5 D4 D3 D2 D1 D0 |
```

Levels, high as `1` and low as `0`:

- `0xF1`: `1` (idle), `0`, `1`, `1`, `1`, `1`, `0`, `0`, `0`, `1`, `1`, then high for 50 ms
- `0x55`: `0`, `0`, `1`, `0`, `1`, `0`, `1`, `0`, `1`, `1`, then idle high

## 5. eUSCI_B and SPI versus UART

eUSCI_B is the synchronous serial module. It is used for SPI and I2C. It does not implement UART. eUSCI_A is the module that implements UART, and it can also be switched into SPI.

| | UART | SPI |
|---|---|---|
| Synchronization | Asynchronous. There is no shared clock. | Synchronous. The master produces the bit clock. |
| Clocking | Each side generates its own baud clock from its BRCLK. | `fSCLK = fBRCLK / UCBRx`. The slave uses the incoming clock. |
| Signaling | TX and RX, idle high. | SCLK, MOSI, MISO, and chip select. Full duplex. |
| Data framing | Each byte has a start bit and one or two stop bits, plus optional parity. | A transfer is a burst of clock pulses while chip select is asserted. There are no start or stop bits. |

## 6a. SPI signals

- `SCLK` is the serial clock from the master. Both devices shift one bit on each clock cycle.
- `CS` (chip select, `UCxSTE` or a GPIO) enables one peripheral. Active-low select means the peripheral responds only while the line is low.
- `MOSI` (`SIMO`: slave in, master out) carries data from the master to the peripheral.
- `MISO` (`SOMI`: slave out, master in) carries data from the peripheral back to the master.

## 6b. Several chip-select lines asserted together

Each selected peripheral drives MISO at the same time. The lines contend, the received byte is meaningless, and the output drivers can be damaged. The MSP432 does not choose among those peripherals. One eUSCI has a single `STE` pin, and any extra chip selects are ordinary GPIO pins that software must assert one at a time.

## 7a. UCBxCTLW0

`UCBxCTLW0` is the master control word for eUSCI_B. It chooses SPI or I2C, clock phase and polarity, character length, bit order, master or slave, the BRCLK source, and software reset. The configuration fields are changed only while `UCSWRST = 1`.

## 7b. Bits that select SPI

SPI, rather than I2C, is selected by:

| Bit | Mask | SPI setting |
|---|---|---|
| `UCSYNC` | `0x0100` | Set. Synchronous mode. |
| `UCMODEx` | `0x0600` | Not `11b`. `00b` is 3-pin SPI, `01b` is 4-pin with `STE` active high, `10b` is 4-pin with `STE` active low. `11b` is I2C. |

The remaining fields shape that SPI link: `UCCKPH` (`0x8000`) and `UCCKPL` (`0x4000`) set the phase and polarity, `UCMSB` (`0x2000`) sets the bit order, `UC7BIT` (`0x1000`) sets 7- or 8-bit characters, and `UCMST` (`0x0800`) selects master or slave.

## 7c. Clock-source field

`UCSSELx` is bits 7–6, mask `0x00C0`.

| Value | Mask | Clock |
|---|---|---|
| `00b` | `0x0000` | `UCxCLK` from the external master. Slave mode only. |
| `01b` | `0x0040` | ACLK. Master mode only. |
| `10b` | `0x0080` | SMCLK. Master mode only. |
| `11b` | `0x00C0` | SMCLK. Master mode only. |

## 8a. EUSCI_B0_SPI_Init

`EUSCI_B0_SPI_Init` in `eusci.c` configures eUSCI_B0 as an SPI mode 0 master: 8 bits, MSB first, 3-wire, SMCLK divided to a 1 MHz SCLK. Mode 0 captures on the first edge and idles the clock low, so `UCCKPH = 1` and `UCCKPL = 0`.

```
UCBxCTLW0 = 0xA981   while held in reset, then UCSWRST is cleared
UCBxBRW   = 0x000C   12 MHz / 12 = 1 MHz
```

`P1.5`, `P1.6`, and `P1.7` are selected with mask `0x00E0` (`UCB0CLK`, `UCB0SIMO`, `UCB0SOMI`). `P9.0` stays a GPIO output and idles high because the chip select is active low.

## 8b. Waveforms for transmitting 0x57

`0x57` is `0101 0111`. MSB first, the MOSI bits are `0 1 0 1 0 1 1 1`.

Mode 0 keeps SCLK low while idle. The master places each MOSI bit before the rising edge, and the peripheral samples it on that rising edge. The bit may change on the falling edge. Chip select goes low before the first rising edge and returns high after the eighth falling edge.

```
CS    ‾‾‾‾‾\______________________________________________/‾‾‾‾‾
              (active low for all 8 bits)

SCLK  _______/‾‾\___/‾‾\___/‾‾\___/‾‾\___/‾‾\___/‾‾\___/‾‾\___/‾‾\___
              1     2     3     4     5     6     7     8

MOSI  ______0000___1111___0000___1111___0000___1111___1111___1111___
              0     1     0     1     0     1     1     1
```

The sampled MOSI sequence is `0, 1, 0, 1, 0, 1, 1, 1`.

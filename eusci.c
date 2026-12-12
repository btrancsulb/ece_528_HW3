#include "msp.h"

/*
 * eUSCI_A2 UART and eUSCI_B0 SPI initialization for the MSP432.
 * Bit masks are hexadecimal. Register layouts follow the eUSCI chapter
 * of the MSP432 Technical Reference Manual. Pin functions follow
 * MSP432P401R datasheet SLAS826E.
 *
 * SMCLK is assumed to be 12 MHz before these functions are called.
 */

void UART2_Init(void)
{
    /* Hold eUSCI_A2 in reset while the baud rate and format are programmed.
     * UCSWRST is bit 0, mask 0x0001. */
    EUSCI_A2->CTLW0 = 0x0001;

    /* UCAxCTLW0 = 0x2081
     * 0x2000  UCMSB   = 1   MSB first
     * 0x0080  UCSSEL  = 10b SMCLK
     * 0x0001  UCSWRST = 1   stay in reset
     * These stay clear:
     * UCPEN (0x8000) parity disabled
     * UC7BIT (0x1000) 8-bit characters
     * UCSPB (0x0800) one stop bit
     * UCMODEx (0x0600) 00b UART
     * UCSYNC (0x0100) asynchronous mode */
    EUSCI_A2->CTLW0 = 0x2081;

    /* N = 12,000,000 / 115200 = 104.1666..., and N > 16, so use oversampling.
     * UCBRx = INT(N / 16) = 6. */
    EUSCI_A2->BRW = 0x0006;

    /* UCAxMCTLW = 0x2081
     * 0x2000  UCBRSx = 0x20  fractional part of N is 0.1666, table row 0.1430
     * 0x0080  UCBRFx = 8     INT((N/16 - 6) * 16) = INT(8.1666) = 8
     * 0x0001  UCOS16 = 1     oversampling enabled */
    EUSCI_A2->MCTLW = 0x2081;

    /* Datasheet default mapping, opposite the labels in the homework prompt:
     * P3.2 is UCA2RXD (port-map value 0x0D) and P3.3 is UCA2TXD (0x0E).
     * SEL1 = 0 and SEL0 = 1 selects that module function. 0x000C is bits 2 and 3. */
    PMAP->KEYID = 0x2D52;
    P3MAP->PMAP_REGISTER2 = 0x000D;
    P3MAP->PMAP_REGISTER3 = 0x000E;
    PMAP->KEYID = 0x0000;

    P3->SEL0 |= 0x000C;
    P3->SEL1 &= (uint8_t)~0x000C;

    EUSCI_A2->CTLW0 &= (uint16_t)~0x0001;
}

void EUSCI_B0_SPI_Init(void)
{
    EUSCI_B0->CTLW0 = 0x0001;

    /* UCBxCTLW0 = 0xA981, SPI mode 0, 3-wire master.
     * 0x8000  UCCKPH  = 1   capture on the first edge (mode 0 phase)
     * 0x2000  UCMSB   = 1   MSB first
     * 0x0800  UCMST   = 1   master
     * 0x0100  UCSYNC  = 1   synchronous SPI, not UART
     * 0x0080  UCSSEL  = 10b SMCLK
     * 0x0001  UCSWRST = 1   stay in reset
     * These stay clear:
     * UCCKPL (0x4000) clock idles low
     * UC7BIT (0x1000) 8-bit characters
     * UCMODEx (0x0600) 00b 3-pin SPI */
    EUSCI_B0->CTLW0 = 0xA981;

    /* fSCLK = fSMCLK / UCBRx = 12 MHz / 12 = 1 MHz. */
    EUSCI_B0->BRW = 0x000C;

    /* P1.5 UCB0CLK, P1.6 UCB0SIMO, P1.7 UCB0SOMI. 0x00E0 is bits 5, 6, and 7. */
    P1->SEL0 |= 0x00E0;
    P1->SEL1 &= (uint8_t)~0x00E0;

    /* P9.0 is a GPIO chip select, active low, so it idles high. */
    P9->SEL0 &= (uint8_t)~0x0001;
    P9->SEL1 &= (uint8_t)~0x0001;
    P9->DIR |= 0x0001;
    P9->OUT |= 0x0001;

    EUSCI_B0->CTLW0 &= (uint16_t)~0x0001;
}

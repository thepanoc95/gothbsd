#ifndef _RP2_USB_UART_H_
#define _RP2_USB_UART_H_

/*
 * USB CDC-ACM console (TinyUSB device stack).
 */
void usb_uart_init(void);
void usb_uart_task(void);
void usb_uart_putc(char c);
int  usb_uart_getc(void);
int  usb_uart_rcv(void);

#endif

#ifndef _RP2_UART_H_
#define _RP2_UART_H_

#define UART_MAJOR  6

void uartinit(int unit);
void uartputc(int unit, char c);
int uartgetc(int unit);
int uartrcv(int unit);
void uartflush(int unit);

#endif

#include <stdint.h>
#include <stdarg.h>

#define UART_BASE        0x80000100u
#define UART_RBR_THR_DLL ((volatile uint8_t *)(UART_BASE + 0u))
#define UART_IER_DLM     ((volatile uint8_t *)(UART_BASE + 1u))
#define UART_IIR_FCR     ((volatile uint8_t *)(UART_BASE + 2u))
#define UART_LCR         ((volatile uint8_t *)(UART_BASE + 3u))
#define UART_MCR         ((volatile uint8_t *)(UART_BASE + 4u))
#define UART_LSR         ((volatile uint8_t *)(UART_BASE + 5u))
#define UART_MSR         ((volatile uint8_t *)(UART_BASE + 6u))

void uart_init(void);
void uart_putc(char c);
int  uart_try_getc(char *c);
char uart_getc(void);
void uart_puts(const char *text);
void print_unsigned(uint32_t value, uint32_t base);
void mini_printf(const char *format, ...);
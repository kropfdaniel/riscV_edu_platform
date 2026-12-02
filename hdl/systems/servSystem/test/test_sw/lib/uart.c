#include "uart.h"

void uart_init(void)
{
    // 1. Clear DLAB (bit 7) so offset 1 maps to IER instead of DLM
    *UART_LCR = 0x00u;

    // 2. Disable all UART interrupts (clears ETBEI / TX-empty, RX-data, line, and modem IRQs)
    *UART_IER_DLM = 0x00u;

    // 3. Reset modem control (clears OUT2, which gates the external INTR line on standard 16550s)
    *UART_MCR = 0x00u;

    // 4. Set DLAB = 1 and load baud rate divisor = 27 (115200 baud @ 50 MHz)
    *UART_LCR = 0x80u;
    *UART_RBR_THR_DLL = 27u;
    *UART_IER_DLM = 0x00u;

    // 5. Set DLAB = 0 and configure 8N1 framing (8 data bits, no parity, 1 stop bit)
    *UART_LCR = 0x03u;

    // 6. Enable FIFOs and flush both RX and TX FIFOs
    *UART_IIR_FCR = 0x07u;

    // 7. Dummy reads to clear any latched internal interrupt sources
    (void)*UART_LSR;
    (void)*UART_RBR_THR_DLL;
    (void)*UART_IIR_FCR;
    (void)*UART_MSR;
}

void uart_putc(char c)
{
    while ((*UART_LSR & (1u << 5)) == 0u) {
    }
    *UART_RBR_THR_DLL = (uint8_t)c;
}

int uart_try_getc(char *c)
{
    if ((*UART_LSR & 1u) == 0u) {
        return 0;
    }
    *c = (char)*UART_RBR_THR_DLL;
    return 1;
}

char uart_getc(void)
{
    char c;
    while (!uart_try_getc(&c)) {
    }
    return c;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            uart_putc('\r');
        }
        uart_putc(*text++);
    }
}

void print_unsigned(uint32_t value, uint32_t base)
{
    char digits[10];
    uint32_t count = 0u;

    do {
        uint32_t digit = value % base;
        digits[count++] = (char)(digit < 10u ? '0' + digit : 'a' + digit - 10u);
        value /= base;
    } while (value != 0u);

    while (count != 0u) {
        uart_putc(digits[--count]);
    }
}

void mini_printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    while (*format != '\0') {
        if (*format != '%') {
            uart_putc(*format++);
            continue;
        }

        ++format;
        switch (*format++) {
        case '%':
            uart_putc('%');
            break;
        case 'c':
            uart_putc((char)va_arg(args, int));
            break;
        case 's': {
            const char *text = va_arg(args, const char *);
            uart_puts(text != 0 ? text : "(null)");
            break;
        }
        case 'd': {
            int32_t value = va_arg(args, int32_t);
            uint32_t magnitude;
            if (value < 0) {
                uart_putc('-');
                magnitude = 0u - (uint32_t)value;
            } else {
                magnitude = (uint32_t)value;
            }
            print_unsigned(magnitude, 10u);
            break;
        }
        case 'u':
            print_unsigned(va_arg(args, uint32_t), 10u);
            break;
        case 'x':
            print_unsigned(va_arg(args, uint32_t), 16u);
            break;
        default:
            uart_putc('?');
            break;
        }
    }

    va_end(args);
}
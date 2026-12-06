#ifndef PIC_H
#define PIC_H

#include <stdint.h>
#include <stdbool.h>

#define PIC_BASE                (0x80000200u)
#define PIC                     (*(volatile uint32_t *)PIC_BASE)


/* --- Bit Positions & Masks --- */
#define PIC_UART_IRQ_Pos        (0U)
#define PIC_UART_IRQ_Msk        (1UL << PIC_UART_IRQ_Pos)

#define PIC_TIMER_IRQ_Pos       (1U)
#define PIC_TIMER_IRQ_Msk       (1UL << PIC_TIMER_IRQ_Pos)

inline bool pic_uart_irq_is_pending(void) {
    return (PIC & PIC_UART_IRQ_Msk) != 0U;
}

inline bool pic_timer_irq_is_pending(void) {
    return (PIC & PIC_TIMER_IRQ_Msk) != 0U;
}

inline uint32_t pic_get_cause(void) {
    return PIC;
}

#endif // PIC_H
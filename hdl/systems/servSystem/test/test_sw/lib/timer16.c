#include "timer16.h"

/* Sub-word register accessors (little-endian: byte 0 = CTRL, byte 1 = IRQ, bytes 2..3 = RELOAD) */
#define REG_CTRL(t)   (((volatile uint8_t  *)(t))[0])
#define REG_IRQ(t)    (((volatile uint8_t  *)(t))[1])
#define REG_RELOAD(t) (((volatile uint16_t *)(t))[1])

/* Single 32-bit atomic store: configure, clear stale IRQ, and optionally start */
void timer16_init(timer16_t *tim, const timer16_config_t *cfg) {
    tim->TIMER = ((uint32_t)cfg->reload << TIMER16_RELOAD_Pos)
               | TIMER16_IRQ_PEND_Msk
               | (((uint32_t)cfg->prescale << TIMER16_PRESCALE_Pos) & TIMER16_PRESCALE_Msk)
               | (cfg->irq_enable ? TIMER16_IRQ_EN_Msk : 0U)
               | (cfg->mode       ? TIMER16_MODE_Msk   : 0U)
               | (cfg->start      ? TIMER16_EN_Msk     : 0U);
}

/* 8-bit access on CTRL only */
void timer16_start(timer16_t *tim) {
    REG_CTRL(tim) |= (uint8_t)TIMER16_EN_Msk;
}

void timer16_stop(timer16_t *tim) {
    REG_CTRL(tim) &= (uint8_t)~TIMER16_EN_Msk;
}

/* Single 16-bit store to RELOAD */
void timer16_set_reload(timer16_t *tim, uint16_t reload) {
    REG_RELOAD(tim) = reload;
}

/* 8-bit access on CTRL only */
void timer16_irq_enable(timer16_t *tim, bool enable) {
    if (enable) {
        REG_CTRL(tim) |= (uint8_t)TIMER16_IRQ_EN_Msk;
    } else {
        REG_CTRL(tim) &= (uint8_t)~TIMER16_IRQ_EN_Msk;
    }
}

/* Single 8-bit load of byte 1 (bit 0 = IRQ_PEND) */
bool timer16_irq_is_pending(const timer16_t *tim) {
    return (((const volatile uint8_t *)tim)[1] & 1U) != 0U;
}

/* Single 8-bit store to byte 1 (W1C on IRQ_PEND) */
void timer16_irq_clear(timer16_t *tim) {
    REG_IRQ(tim) = 1U;
}
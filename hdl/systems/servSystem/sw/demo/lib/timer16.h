#ifndef TIMER16_H
#define TIMER16_H

#include <stdint.h>
#include <stdbool.h>

/* --- Hardware Register Map --- */
typedef struct {
    volatile uint32_t TIMER; // 0x00: Control, reload, prescaler, and IRQ status
} timer16_t;

#define TIMER16_BASE         (0x80000300u)
#define TIMER16              ((timer16_t *)TIMER16_BASE)

/* --- Bit Positions & Masks --- */
#define TIMER16_EN_Pos       (0U)
#define TIMER16_EN_Msk       (1UL << TIMER16_EN_Pos)

#define TIMER16_MODE_Pos     (1U)
#define TIMER16_MODE_Msk     (1UL << TIMER16_MODE_Pos)

#define TIMER16_IRQ_EN_Pos   (2U)
#define TIMER16_IRQ_EN_Msk   (1UL << TIMER16_IRQ_EN_Pos)

#define TIMER16_PRESCALE_Pos (4U)
#define TIMER16_PRESCALE_Msk (0xFUL << TIMER16_PRESCALE_Pos)

#define TIMER16_IRQ_PEND_Pos (8U)
#define TIMER16_IRQ_PEND_Msk (1UL << TIMER16_IRQ_PEND_Pos)

#define TIMER16_RELOAD_Pos   (16U)
#define TIMER16_RELOAD_Msk   (0xFFFFUL << TIMER16_RELOAD_Pos)

/* --- Driver Types --- */
typedef enum {
    TIMER16_MODE_ONESHOT  = 0U,
    TIMER16_MODE_PERIODIC = 1U
} timer16_mode_t;

typedef enum {
    TIMER16_DIV_1     = 0U,
    TIMER16_DIV_2     = 1U,
    TIMER16_DIV_4     = 2U,
    TIMER16_DIV_8     = 3U,
    TIMER16_DIV_16    = 4U,
    TIMER16_DIV_32    = 5U,
    TIMER16_DIV_64    = 6U,
    TIMER16_DIV_128   = 7U,
    TIMER16_DIV_256   = 8U,
    TIMER16_DIV_512   = 9U,
    TIMER16_DIV_1024  = 10U,
    TIMER16_DIV_2048  = 11U,
    TIMER16_DIV_4096  = 12U,
    TIMER16_DIV_8192  = 13U,
    TIMER16_DIV_16384 = 14U,
    TIMER16_DIV_32768 = 15U
} timer16_prescale_t;

typedef struct {
    uint16_t           reload;
    timer16_prescale_t prescale;
    timer16_mode_t     mode;
    bool               irq_enable;
    bool               start;
} timer16_config_t;

/* --- Public API --- */
void timer16_init(timer16_t *tim, const timer16_config_t *cfg);
void timer16_start(timer16_t *tim);
void timer16_stop(timer16_t *tim);
void timer16_set_reload(timer16_t *tim, uint16_t reload);
void timer16_irq_enable(timer16_t *tim, bool enable);
bool timer16_irq_is_pending(const timer16_t *tim);
void timer16_irq_clear(timer16_t *tim);

#endif /* TIMER16_H */
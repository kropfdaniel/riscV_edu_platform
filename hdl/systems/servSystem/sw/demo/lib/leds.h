#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>
#include <stdbool.h>

/* --- Hardware Geometry (from leds.vhdl: 10 lines x 12 LEDs = 120 RGB LEDs) --- */
#define LEDS_NUM_LINES          (10U)
#define LEDS_LEDS_PER_LINE      (12U)
#define LEDS_NUM_PIXELS         (LEDS_NUM_LINES * LEDS_LEDS_PER_LINE) /* 120 */

/* --- Hardware Register Map (32-bit single-word access ONLY; byte/short/burst -> bus error) --- */
typedef struct {
    volatile uint32_t LINE[256];     /* 0x000 - 0x3FC: Line-based control (8-bit word offset) */
    volatile uint32_t PIXEL[128];    /* 0x400 - 0x5FC: Pixel-based control (7-bit word offset)*/
    volatile uint32_t RESERVED[127]; /* 0x600 - 0x7F8: Unused                                 */
    volatile uint32_t BASE_ADDR;     /* 0x7FC (word 0x1FF): Relocatable base address register */
} leds_t;

#define LEDS_BASE               (0x80000800UL)
#define LEDS                    ((leds_t *)LEDS_BASE)

/* --- Line-Based Word Offset Bit Positions & Masks --- */
#define LEDS_LINE_COLOR_Pos     (0U)
#define LEDS_LINE_COLOR_Msk     (0x3U << LEDS_LINE_COLOR_Pos)

#define LEDS_LINE_INDEX_Pos     (2U)
#define LEDS_LINE_INDEX_Msk     (0xFU << LEDS_LINE_INDEX_Pos)

#define LEDS_LINE_ACCESS_Pos    (6U)
#define LEDS_LINE_ACCESS_Msk    (0x3U << LEDS_LINE_ACCESS_Pos)

/* Data masks */
#define LEDS_LINE_DATA_Msk      (0xFFFUL) /* Bits 11..0: 12 LEDs per line (bit 11=left .. bit 0=right) */
#define LEDS_PIXEL_RGB_Msk      (0x7UL)   /* Bit 2 = R, Bit 1 = G, Bit 0 = B                            */

/* --- Driver Types --- */
typedef enum {
    LEDS_COLOR_BLUE  = 0U,
    LEDS_COLOR_GREEN = 1U,
    LEDS_COLOR_RED   = 2U,
    LEDS_COLOR_WHITE = 3U  /* R + G + B simultaneously */
} leds_line_color_t;

typedef enum {
    LEDS_ACCESS_WRITE = 0U, /* Direct write: 1 = on, 0 = off           */
    LEDS_ACCESS_OR    = 1U, /* OR-mask:      1 = on, 0 = unchanged     */
    LEDS_ACCESS_AND   = 2U, /* AND-mask:     0 = off, 1 = unchanged    */
    LEDS_ACCESS_XOR   = 3U  /* XOR-mask:     1 = invert, 0 = unchanged */
} leds_access_mode_t;

/* Pixel RGB bitmask values (Bit 2 = Red, Bit 1 = Green, Bit 0 = Blue) */
typedef enum {
    LEDS_RGB_OFF     = 0x0U,
    LEDS_RGB_BLUE    = 0x1U,
    LEDS_RGB_GREEN   = 0x2U,
    LEDS_RGB_CYAN    = 0x3U,
    LEDS_RGB_RED     = 0x4U,
    LEDS_RGB_MAGENTA = 0x5U,
    LEDS_RGB_YELLOW  = 0x6U,
    LEDS_RGB_WHITE   = 0x7U
} leds_rgb_t;

/* --- Public API --- */

/* Line-based control (line: 0 = top .. 9 = bottom; bit 11 = leftmost .. bit 0 = rightmost) */
void     leds_line_access(leds_t *leds, uint8_t line, leds_line_color_t color,
                          leds_access_mode_t mode, uint32_t pattern);
void     leds_line_write(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t pattern);
void     leds_line_set(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t mask);
void     leds_line_clear(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t mask);
void     leds_line_toggle(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t mask);
uint32_t leds_line_read(const leds_t *leds, uint8_t line, leds_line_color_t color);
void     leds_clear_all(leds_t *leds);

/* Pixel-based control (pixel: 0 = top-left .. 119 = bottom-right) */
void       leds_pixel_write(leds_t *leds, uint8_t pixel, leds_rgb_t rgb);
leds_rgb_t leds_pixel_read(const leds_t *leds, uint8_t pixel);

/* Relocate controller base address (bits 10..0 must be 0 -> 2 KB aligned) */
leds_t *leds_relocate(leds_t *leds, uint32_t new_base_addr);

#endif /* LEDS_H */
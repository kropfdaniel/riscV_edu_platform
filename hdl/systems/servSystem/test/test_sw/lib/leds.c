#include "leds.h"

static inline uint32_t leds_line_offset(uint8_t line, leds_line_color_t color,
                                        leds_access_mode_t mode) {
    return (((uint32_t)mode  << LEDS_LINE_ACCESS_Pos) & LEDS_LINE_ACCESS_Msk)
         | (((uint32_t)line  << LEDS_LINE_INDEX_Pos)  & LEDS_LINE_INDEX_Msk)
         | (((uint32_t)color << LEDS_LINE_COLOR_Pos)  & LEDS_LINE_COLOR_Msk);
}

/* Reverse bottom 12 bits so readback matches write bit-ordering (bit 11 = left .. bit 0 = right) */
static inline uint32_t leds_reverse12(uint32_t v) {
    uint32_t r = 0U;
    for (uint8_t i = 0U; i < LEDS_LEDS_PER_LINE; i++) {
        r = (r << 1) | (v & 1U);
        v >>= 1;
    }
    return r;
}

/* --- Line-Based Control --- */

void leds_line_access(leds_t *leds, uint8_t line, leds_line_color_t color,
                      leds_access_mode_t mode, uint32_t pattern) {
    if (line >= LEDS_NUM_LINES) {
        return;
    }
    leds->LINE[leds_line_offset(line, color, mode)] = pattern & LEDS_LINE_DATA_Msk;
}

void leds_line_write(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t pattern) {
    leds_line_access(leds, line, color, LEDS_ACCESS_WRITE, pattern);
}

void leds_line_set(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t mask) {
    leds_line_access(leds, line, color, LEDS_ACCESS_OR, mask);
}

void leds_line_clear(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t mask) {
    /* Hardware AND-mode turns off LEDs where bit = 0 and leaves bit = 1 unchanged */
    leds_line_access(leds, line, color, LEDS_ACCESS_AND, ~mask);
}

void leds_line_toggle(leds_t *leds, uint8_t line, leds_line_color_t color, uint32_t mask) {
    leds_line_access(leds, line, color, LEDS_ACCESS_XOR, mask);
}

uint32_t leds_line_read(const leds_t *leds, uint8_t line, leds_line_color_t color) {
    if (line >= LEDS_NUM_LINES) {
        return 0U;
    }
    uint32_t raw = leds->LINE[leds_line_offset(line, color, LEDS_ACCESS_WRITE)] & LEDS_LINE_DATA_Msk;
    return leds_reverse12(raw);
}

void leds_clear_all(leds_t *leds) {
    for (uint8_t line = 0U; line < LEDS_NUM_LINES; line++) {
        leds->LINE[leds_line_offset(line, LEDS_COLOR_WHITE, LEDS_ACCESS_WRITE)] = 0U;
    }
}

/* --- Pixel-Based Control --- */

void leds_pixel_write(leds_t *leds, uint8_t pixel, leds_rgb_t rgb) {
    if (pixel >= LEDS_NUM_PIXELS) {
        return;
    }
    leds->PIXEL[pixel] = (uint32_t)rgb & LEDS_PIXEL_RGB_Msk;
}

leds_rgb_t leds_pixel_read(const leds_t *leds, uint8_t pixel) {
    if (pixel >= LEDS_NUM_PIXELS) {
        return LEDS_RGB_OFF;
    }
    return (leds_rgb_t)(leds->PIXEL[pixel] & LEDS_PIXEL_RGB_Msk);
}

/* --- Base Address Relocation --- */

leds_t *leds_relocate(leds_t *leds, uint32_t new_base_addr) {
    uint32_t aligned = new_base_addr & ~0x7FFUL; /* Bits 10..0 must be 0 (2 KB aligned) */
    leds->BASE_ADDR = aligned;
    return (leds_t *)aligned;
}
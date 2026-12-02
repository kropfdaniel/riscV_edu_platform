#include <stdbool.h>
#include <stdint.h>

#include "leds.h"
#include "spi.h"
#include "timer16.h"
#include "uart.h"
#include "pic.h"

#define TIMER_CLOCK_HZ       (50000000u)
#define TIMER_PRESCALE_DIV   (32768u)
#define DEFAULT_INTERVAL_MS  (1000u)
#define MIN_INTERVAL_MS      (1u)
#define MAX_INTERVAL_MS      (42949u)

#define GYRO_WHO_AM_I        (0x0Fu)
#define GYRO_WHO_AM_I_VALUE  (0xD3u)
#define GYRO_CTRL_REG1       (0x20u)
#define GYRO_CTRL_REG4       (0x23u)
#define GYRO_OUT_X_L         (0x28u)
#define GYRO_READ            (0x80u)
#define GYRO_AUTO_INCREMENT  (0x40u)

#define MATRIX_ROW           (LEDS_NUM_LINES / 2u)
#define MATRIX_MIDDLE_PIXEL  (MATRIX_ROW * LEDS_LEDS_PER_LINE + LEDS_LEDS_PER_LINE / 2u)

static volatile uint8_t selected_axis;

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} gyro_sample_t;

static void gyro_select(bool selected)
{
    const spi_ncs_config_t cs = {
        .ncs1 = !selected,
        .ncs2 = true
    };
    spi_set_ncs(SPI0, &cs);
}

static uint8_t gyro_read_register(uint8_t address)
{
    uint8_t tx[2] = {(uint8_t)(address | GYRO_READ), 0u};
    uint8_t rx[2] = {0u, 0u};

    gyro_select(true);
    spi_transfer(SPI0, tx, rx, 2u);
    gyro_select(false);
    return rx[1];
}

static void gyro_write_register(uint8_t address, uint8_t value)
{
    uint8_t tx[2] = {(uint8_t)(address & (uint8_t)~GYRO_READ), value};
    uint8_t rx[2] = {0u, 0u};

    gyro_select(true);
    spi_transfer(SPI0, tx, rx, 2u);
    gyro_select(false);
}

static gyro_sample_t gyro_read_sample(void)
{
    uint8_t tx[7] = {
        (uint8_t)(GYRO_OUT_X_L | GYRO_READ | GYRO_AUTO_INCREMENT),
        0u, 0u, 0u, 0u, 0u, 0u
    };
    uint8_t rx[7] = {0u, 0u, 0u, 0u, 0u, 0u, 0u};
    gyro_sample_t sample;

    gyro_select(true);
    spi_transfer(SPI0, tx, rx, 7u);
    gyro_select(false);

    sample.x = (int16_t)((uint16_t)rx[1] | ((uint16_t)rx[2] << 8));
    sample.y = (int16_t)((uint16_t)rx[3] | ((uint16_t)rx[4] << 8));
    sample.z = (int16_t)((uint16_t)rx[5] | ((uint16_t)rx[6] << 8));
    return sample;
}

static void gyro_init(void)
{
    const spi_config_t config = {
        .clk_div = 4u,
        .lsb_first = false,
        .cpol = true,
        .cpha = true,
        .enable = true
    };
    const spi_ncs_config_t deselected = {
        .ncs1 = true,
        .ncs2 = true
    };

    spi_init(SPI0, &config);
    spi_set_ncs(SPI0, &deselected);

    if (gyro_read_register(GYRO_WHO_AM_I) != GYRO_WHO_AM_I_VALUE) {
        uart_puts("Error: gyro not detected on SPI CS0 (expected WHO_AM_I 0xD3).\n");
        while (1) {
        }
    }

    gyro_write_register(GYRO_CTRL_REG1, 0x0Fu);
    gyro_write_register(GYRO_CTRL_REG4, 0x80u);
}

static uint16_t interval_ms_to_reload(uint32_t interval_ms)
{
    uint32_t counts = (interval_ms * (TIMER_CLOCK_HZ / 1000u)
                       + TIMER_PRESCALE_DIV / 2u) / TIMER_PRESCALE_DIV;
    if (counts == 0u) {
        counts = 1u;
    }
    return (uint16_t)(counts - 1u);
}

static bool parse_interval_ms(const char *text, uint32_t *interval_ms)
{
    uint32_t value = 0u;

    if (*text == '\0') {
        return false;
    }

    while (*text != '\0') {
        uint32_t digit;
        if (*text < '0' || *text > '9') {
            return false;
        }
        digit = (uint32_t)(*text - '0');
        if (value > (MAX_INTERVAL_MS - digit) / 10u) {
            return false;
        }
        value = value * 10u + digit;
        ++text;
    }

    if (value < MIN_INTERVAL_MS || value > MAX_INTERVAL_MS) {
        return false;
    }

    *interval_ms = value;
    return true;
}

static void handle_uart_input(void)
{
    static char line[8];
    static uint8_t length;
    static bool invalid;
    char ch;

    while (uart_try_getc(&ch)) {
        if (ch == '\r' || ch == '\n') {
            if (length != 0u || invalid) {
                uint32_t interval_ms;
                line[length] = '\0';
                uart_puts("\n");
                if (!invalid && parse_interval_ms(line, &interval_ms)) {
                    timer16_set_reload(TIMER16, interval_ms_to_reload(interval_ms));
                    mini_printf("Timer interval set to %u ms (takes effect after the current period).\n\r",
                                interval_ms);
                } else {
                    uart_puts("Invalid interval. Enter a number from 1 to 42949 ms.\n");
                }
                uart_puts("> ");
                length = 0u;
                invalid = false;
            }
        } else if (ch == '\b' || ch == 127) {
            if (length != 0u) {
                --length;
                uart_puts("\b \b");
            } else {
                invalid = false;
            }
        } else if (ch >= '0' && ch <= '9' && length < sizeof(line) - 1u) {
            line[length++] = ch;
            uart_putc(ch);
        } else {
            invalid = true;
        }
    }
}

static int16_t selected_value(const gyro_sample_t *sample, uint8_t axis)
{
    if (axis == 0u) {
        return sample->x;
    }
    if (axis == 1u) {
        return sample->y;
    }
    return sample->z;
}

static uint8_t value_to_column(int16_t value)
{
    uint32_t shifted = (uint32_t)((int32_t)value + 32768);
    return (uint8_t)((shifted * (LEDS_LEDS_PER_LINE - 1u)) / 65535u);
}

static leds_rgb_t axis_color(uint8_t axis)
{
    if (axis == 0u) {
        return LEDS_RGB_RED;
    }
    if (axis == 1u) {
        return LEDS_RGB_GREEN;
    }
    return LEDS_RGB_BLUE;
}

static void display_value(int16_t value, uint8_t axis)
{
    static uint8_t previous_pixel = MATRIX_MIDDLE_PIXEL;
    static uint8_t previous_axis = 0xFFu;
    uint8_t pixel = (uint8_t)(MATRIX_ROW * LEDS_LEDS_PER_LINE + value_to_column(value));

    if (previous_axis != axis || previous_pixel != pixel) {
        if (previous_axis != 0xFFu) {
            leds_pixel_write(LEDS, previous_pixel, LEDS_RGB_OFF);
        }
        leds_pixel_write(LEDS, pixel, axis_color(axis));
        previous_pixel = pixel;
        previous_axis = axis;
    }
}

void trap_handler(uint32_t mcause)
{
    uint32_t pic_cause = pic_get_cause();

    if (mcause == 0x80000007u) {
        if ((pic_cause & PIC_TIMER_IRQ_Msk) != 0u) {
            timer16_irq_clear(TIMER16);
            selected_axis = (uint8_t)((selected_axis + 1u) % 3u);
        }
        if ((pic_cause & PIC_UART_IRQ_Msk) != 0u) {
            (void)*UART_IIR_FCR;
        }
        if ((pic_cause & (PIC_TIMER_IRQ_Msk | PIC_UART_IRQ_Msk)) != 0u) {
            return;
        }
    }

    leds_pixel_write(LEDS, 0u, LEDS_RGB_BLUE);
    mini_printf("Unexpected trap: mcause = 0x%x\n\r", mcause);
    mini_printf("pic at trap entry = 0x%x\n\r", pic_cause);
    mini_printf("uart bool: %u\n\r", (uint32_t)((pic_cause & PIC_UART_IRQ_Msk) != 0u));
    mini_printf("timer bool: %u\n\r", (uint32_t)((pic_cause & PIC_TIMER_IRQ_Msk) != 0u));

    while (1) {
    }
}

extern void enable_interrupts(void);

int main(void)
{
    const timer16_config_t timer_config = {
        .reload = interval_ms_to_reload(DEFAULT_INTERVAL_MS),
        .prescale = TIMER16_DIV_32768,
        .mode = TIMER16_MODE_PERIODIC,
        .irq_enable = true,
        .start = true
    };
    uart_init();
    uart_puts("\nPmod GYRO position display\n");

    leds_clear_all(LEDS);
    gyro_init();

    timer16_init(TIMER16, &timer_config);

    uart_puts("Axes cycle X/Y/Z every timer period (red/green/blue).\n");
    uart_puts("Enter a new timer interval in milliseconds, then press Enter (1-42949).\n");
    uart_puts("> ");

    enable_interrupts();

    while (1) {
        uint8_t axis;
        gyro_sample_t sample;

        handle_uart_input();
        sample = gyro_read_sample();
        axis = selected_axis;
        display_value(selected_value(&sample, axis), axis);
    }
}

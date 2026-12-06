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

#define ACL_DEV_ID_ADDR       (0x00u)
#define ACL_DEV_ID_VAL        (0xE5u)
#define ACL_POWER_CTL_ADDR    (0x2Du)
#define ACL_POWER_CTL_VAL     (0x08u)
#define ACL_BW_RATE_ADDR      (0x2Cu)
#define ACL_BW_RATE_VAL       (0x08u)
#define ACL_DATA_FORMAT_ADDR  (0x31u)
#define ACL_DATA_FORMAT_VAL   (0x08u)
#define ACL_DATA_X0_ADDR      (0x32u)
#define ACL_READ              (0x80u)
#define ACL_MULTI_BYTE        (0x40u)

#define ACL_DISPLAY_RANGE     (256)


static volatile leds_rgb_t selected_colour = LEDS_RGB_BLUE;

typedef struct {
    int16_t x;
    int16_t y;
} acl_sample_t;

typedef struct {
    uint8_t row;
    uint8_t column;
} led_position_t;

static void acl_select(bool selected)
{
    const spi_ncs_config_t cs = {
        .ncs1 = !selected,
        .ncs2 = true
    };
    spi_set_ncs(SPI0, &cs);
}

static uint8_t acl_read_register(uint8_t address)
{
    uint8_t tx[2] = {(uint8_t)(address | ACL_READ), 0u};
    uint8_t rx[2] = {0u, 0u};

    acl_select(true);
    spi_transfer(SPI0, tx, rx, 2u);
    acl_select(false);
    return rx[1];
}

static void acl_write_register(uint8_t address, uint8_t value)
{
    uint8_t tx[2] = {(uint8_t)(address & (uint8_t)~ACL_READ), value};
    uint8_t rx[2] = {0u, 0u};

    acl_select(true);
    spi_transfer(SPI0, tx, rx, 2u);
    acl_select(false);
}

static acl_sample_t acl_read_sample(void)
{
    uint8_t tx[5] = {
        (uint8_t)(ACL_DATA_X0_ADDR | ACL_READ | ACL_MULTI_BYTE),
        0u, 0u, 0u, 0u
    };
    uint8_t rx[5] = {0u, 0u, 0u, 0u, 0u};
    acl_sample_t sample;

    acl_select(true);
    spi_transfer(SPI0, tx, rx, 5u);
    acl_select(false);

    sample.x = (int16_t)((uint16_t)rx[1] | ((uint16_t)rx[2] << 8));
    sample.y = (int16_t)((uint16_t)rx[3] | ((uint16_t)rx[4] << 8));
    return sample;
}

static void acl_init(void)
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

    if (acl_read_register(ACL_DEV_ID_ADDR) != ACL_DEV_ID_VAL) {
        uart_puts("Error: Pmod Acl not detected on SPI CS0 (expected Device ID 0xE5).\n");
        while (1) {
        }
    }

    acl_write_register(ACL_BW_RATE_ADDR,     ACL_BW_RATE_VAL);
    acl_write_register(ACL_DATA_FORMAT_ADDR, ACL_DATA_FORMAT_VAL);
    acl_write_register(ACL_POWER_CTL_ADDR,   ACL_POWER_CTL_VAL);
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

static uint8_t value_to_pixel_index(acl_sample_t value)
{
    if (value.x < -ACL_DISPLAY_RANGE) {
        value.x = -ACL_DISPLAY_RANGE;
    } else if (value.x > ACL_DISPLAY_RANGE) {
        value.x = ACL_DISPLAY_RANGE;
    }

    if (value.y < -ACL_DISPLAY_RANGE) {
        value.y = -ACL_DISPLAY_RANGE;
    } else if (value.y > ACL_DISPLAY_RANGE) {
        value.y = ACL_DISPLAY_RANGE;
    }

    uint16_t x_shifted = value.x + ACL_DISPLAY_RANGE;
    uint8_t column = (LEDS_LEDS_PER_LINE - 1u) - (x_shifted * (LEDS_LEDS_PER_LINE - 1u) + ACL_DISPLAY_RANGE) / (2 * ACL_DISPLAY_RANGE);

    uint16_t y_shifted = value.y + ACL_DISPLAY_RANGE;
    uint8_t row = ((y_shifted * (LEDS_NUM_LINES - 1u) + ACL_DISPLAY_RANGE) / (2 * ACL_DISPLAY_RANGE));

    return (uint8_t)(row * LEDS_LEDS_PER_LINE + column);
}

static void display_value(acl_sample_t value, leds_rgb_t colour)
{
    static uint8_t previous_pixel = 0;
    static leds_rgb_t previous_color = LEDS_RGB_OFF;
    
    uint8_t pixel = value_to_pixel_index(value);


    if (previous_pixel != pixel || previous_color != colour) {
        leds_pixel_write(LEDS, previous_pixel, LEDS_RGB_OFF);
        leds_pixel_write(LEDS, pixel, colour);
        previous_pixel = pixel;
        previous_color = colour;
    }
}

void trap_handler(uint32_t mcause)
{
    if (mcause == 0x80000007u) {
        if (pic_timer_irq_is_pending()) {
            timer16_irq_clear(TIMER16);
            selected_colour = (leds_rgb_t)((selected_colour + 1u) % 7u);
            if (selected_colour == LEDS_RGB_OFF) {
                selected_colour = LEDS_RGB_BLUE;
            }
            return;
        }
        if (pic_uart_irq_is_pending()) {
            (void)*UART_IIR_FCR;
            return;
        }
    }

    leds_pixel_write(LEDS, 0u, LEDS_RGB_BLUE);
    mini_printf("Unexpected trap: mcause = 0x%x\n\r", mcause);
    mini_printf("uart bool: %u\n\r", (uint32_t)(pic_uart_irq_is_pending()));
    mini_printf("timer bool: %u\n\r", (uint32_t)(pic_timer_irq_is_pending()));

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
    uart_puts("\nPmod acl position display\n");

    leds_clear_all(LEDS);
    acl_init();

    timer16_init(TIMER16, &timer_config);

    uart_puts("LED colour cycles every timer period.\n");
    uart_puts("Enter a new timer interval in milliseconds, then press Enter (1-42949).\n");
    uart_puts("> ");

    enable_interrupts();

    while (1) {
        acl_sample_t sample;

        handle_uart_input();
        sample = acl_read_sample();
        leds_rgb_t colour = selected_colour;
        display_value(sample, colour);
    }
}

#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <stdbool.h>

/* --- Hardware Register Map --- */
typedef struct {
    volatile uint32_t CR; // 0x00: Control
    volatile uint32_t SR; // 0x04: Status
    volatile uint32_t DR; // 0x08: Data
    volatile uint32_t CS; // 0x0C: Chip Select
} spi_t;

#define SPI0_BASE            (0x80000000u)
#define SPI0                 ((spi_t *)SPI0_BASE)

/* --- Bit Positions & Masks --- */
// Control Register (CR)
#define SPI_EN_Pos       (0U)
#define SPI_EN_Msk       (1UL << SPI_EN_Pos)

#define SPI_CPOL_Pos     (1U)
#define SPI_CPOL_Msk     (1UL << SPI_CPOL_Pos)

#define SPI_CPHA_Pos     (2U)
#define SPI_CPHA_Msk     (1UL << SPI_CPHA_Pos)

#define SPI_LSBF_Pos     (3U)
#define SPI_LSBF_Msk     (1UL << SPI_LSBF_Pos)

#define SPI_CLK_DIV_Pos  (16U)
#define SPI_CLK_DIV_Msk  (0xFFFFUL << SPI_CLK_DIV_Pos)

// Status Register (SR)
#define SPI_BUSY_Pos       (0U)
#define SPI_BUSY_Msk       (1UL << SPI_BUSY_Pos)

// Data Register (DR) - 8-bit data
#define SPI_DATA_Pos       (0U)
#define SPI_DATA_Msk       (0xFFUL << SPI_DATA_Pos)

// CS Register (CS)
#define SPI_NCS1_Pos         (0U)
#define SPI_NCS1_Msk         (1UL << SPI_NCS1_Pos)

#define SPI_NCS2_Pos         (1U)
#define SPI_NCS2_Msk         (1UL << SPI_NCS2_Pos)

typedef struct {
    uint16_t clk_div;   // Clock divider (16-bit)
    bool     lsb_first; // LSB first if true, MSB first if false
    bool     cpol;      // Clock polarity
    bool     cpha;      // Clock phase
    bool     enable;    // Enable SPI if true
} spi_config_t;

typedef struct {
    bool  ncs1;       // Chip Select 1 active if false
    bool  ncs2;       // Chip Select 2 active if false
} spi_ncs_config_t;

/* --- Public API --- */
void spi_init(spi_t *spi, const spi_config_t *cfg);
void spi_enable(spi_t *spi, bool enable);
bool spi_is_busy(spi_t *spi);
void spi_transfer(spi_t *spi, uint8_t *tx_data, uint8_t *rx_data, uint32_t nr_of_bytes);
void spi_set_ncs(spi_t *spi, const spi_ncs_config_t *cs_cfg);

#endif // SPI_H
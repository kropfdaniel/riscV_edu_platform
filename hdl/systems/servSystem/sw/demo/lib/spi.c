#include "spi.h"

void spi_init(spi_t *spi, const spi_config_t *cfg) {
    spi->CR = (cfg->enable ? SPI_EN_Msk : 0U)
            | (cfg->cpol   ? SPI_CPOL_Msk : 0U)
            | (cfg->cpha   ? SPI_CPHA_Msk : 0U)
            | (cfg->lsb_first ? SPI_LSBF_Msk : 0U)
            | (((uint32_t)cfg->clk_div << SPI_CLK_DIV_Pos) & SPI_CLK_DIV_Msk);
}

void spi_enable(spi_t *spi, bool enable) {
    if (enable) {
        spi->CR |= SPI_EN_Msk;
    } else {
        spi->CR &= ~SPI_EN_Msk;
    }
}

bool spi_is_busy(spi_t *spi) {
    return (spi->SR & SPI_BUSY_Msk) != 0U;
}

void spi_transfer(spi_t *spi, uint8_t *tx_data, uint8_t *rx_data, uint32_t nr_of_bytes) {
    for (uint32_t i = 0; i < nr_of_bytes; ++i) {
        /* Wait until SPI is not busy */
        while (spi_is_busy(spi)) {
        }

        /* Write data to the Data Register */
        spi->DR = tx_data[i];

        /* Wait until SPI is not busy again */
        while (spi_is_busy(spi)) {
        }

        /* Read received data from the Data Register */
        rx_data[i] = (uint8_t)(spi->DR & SPI_DATA_Msk);
    }
}

void spi_set_ncs(spi_t *spi, const spi_ncs_config_t *cs_cfg) {
    spi->CS = (cs_cfg->ncs1 ? SPI_NCS1_Msk : 0U)
            | (cs_cfg->ncs2 ? SPI_NCS2_Msk : 0U);
}
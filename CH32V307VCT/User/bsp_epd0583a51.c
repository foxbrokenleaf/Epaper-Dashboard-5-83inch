/*******************************************************************************
 * bsp_epd0583a51.c - low-level UC8179C BSP for CH32V307
 *
 * Hardware layer only: GPIO, bit-banged 4-wire SPI, reset, BUSY handling,
 * UC8179C register setup and refresh commands. It knows nothing about fonts,
 * drawing or the demo layout; those are in epd_app.c.
 *
 * Refresh path used here (measured on a HE0583A51 FPC label):
 *   PON -> 0x91/0x90 partial window -> CDI -> 0x13 new plane -> DRF -> 0x92
 *   PSR = 0x1F, E0 = 0x02, E5 = 0x6E (deep/clear waveform).
 * The plain OTP full-refresh path is intentionally not used.
 ******************************************************************************/
#include "bsp_epd0583a51.h"
#include "debug.h"

#define EPD_GPIO                 GPIOA
#define EPD_PIN_MASK(pin)        ((uint32_t)1u << (pin))

#define EPD_BUSY_MASK            EPD_PIN_MASK(EPD_PIN_BUSY)
#define EPD_CS_MASK              EPD_PIN_MASK(EPD_PIN_CS)
#define EPD_DC_MASK              EPD_PIN_MASK(EPD_PIN_DC)
#define EPD_RST_MASK             EPD_PIN_MASK(EPD_PIN_RST)
#define EPD_SDA_MASK             EPD_PIN_MASK(EPD_PIN_SDA)
#define EPD_SCK_MASK             EPD_PIN_MASK(EPD_PIN_SCK)

#define EPD_OUTPUT_MASK          (EPD_CS_MASK | EPD_DC_MASK | EPD_RST_MASK | \
                                  EPD_SDA_MASK | EPD_SCK_MASK)

/* UC8179C commands used by this panel. */
#define EPD_CMD_PSR              0x00u   /* Panel setting                    */
#define EPD_CMD_POF              0x02u   /* Power off                        */
#define EPD_CMD_PON              0x04u   /* Power on                         */
#define EPD_CMD_DSLP             0x07u   /* Deep sleep                       */
#define EPD_CMD_DTM1             0x10u   /* Old/previous plane               */
#define EPD_CMD_DRF              0x12u   /* Display refresh                  */
#define EPD_CMD_DTM2             0x13u   /* New plane                        */
#define EPD_CMD_CDI              0x50u   /* VCOM/data interval               */
#define EPD_CMD_PTL              0x90u   /* Partial window                   */
#define EPD_CMD_PTIN             0x91u   /* Partial in                       */
#define EPD_CMD_PTOUT            0x92u   /* Partial out                      */
#define EPD_CMD_CCSET            0xE0u   /* Cascade setting                  */
#define EPD_CMD_TSSET            0xE5u   /* Force temperature / waveform     */

#define EPD_PSR_VALUE            0x1Fu   /* 1bpp, register waveform          */
#define EPD_CCSET_VALUE          0x02u
#define EPD_TSSET_DEEP           0x6Eu   /* deep/clear waveform, ~2.8 s      */
#define EPD_DSLP_CHECK           0xA5u

static uint8_t s_initialized = 0u;
static uint8_t s_power_on_busy_seen = 0u;
static uint8_t s_refresh_busy_seen = 0u;
static uint8_t s_operation_busy_seen = 0u;

/* -------------------------------------------------------------------------- */
/* GPIO and bit-banged SPI                                                    */
/* -------------------------------------------------------------------------- */

/*
 * Software SPI mode 0.  At 96 MHz these NOPs keep SCL well below the panel's
 * 20 MHz limit (roughly 2-4 MHz including loop overhead).  Slow the bus down
 * further if the board has long flying wires.
 */
static inline void epd_spi_delay(void)
{
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
}

static inline void epd_sda_high(void)
{
    EPD_GPIO->BSHR = EPD_SDA_MASK;
}

static inline void epd_sda_low(void)
{
    EPD_GPIO->BCR = EPD_SDA_MASK;
}

static inline void epd_sck_high(void)
{
    EPD_GPIO->BSHR = EPD_SCK_MASK;
}

static inline void epd_sck_low(void)
{
    EPD_GPIO->BCR = EPD_SCK_MASK;
}

static void epd_spi_write_byte(uint8_t value)
{
    uint8_t bit;

    for (bit = 0u; bit < 8u; bit++)
    {
        if ((value & 0x80u) != 0u)
        {
            epd_sda_high();
        }
        else
        {
            epd_sda_low();
        }

        epd_spi_delay();
        epd_sck_high();
        epd_spi_delay();
        epd_sck_low();

        value <<= 1;
    }
}

static void epd_gpio_init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* Idle levels: CS high, RST high, DC low, SCL low, SDA low. */
    EPD_GPIO->BSHR = EPD_CS_MASK | EPD_RST_MASK;
    EPD_GPIO->BCR  = EPD_DC_MASK | EPD_SDA_MASK | EPD_SCK_MASK;

    gpio.GPIO_Pin   = (uint16_t)EPD_OUTPUT_MASK;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(EPD_GPIO, &gpio);

    gpio.GPIO_Pin   = (uint16_t)EPD_BUSY_MASK;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(EPD_GPIO, &gpio);

    EPD_GPIO->BSHR = EPD_CS_MASK | EPD_RST_MASK;
    EPD_GPIO->BCR  = EPD_DC_MASK | EPD_SDA_MASK | EPD_SCK_MASK;
}

static inline uint8_t epd_busy_level(void)
{
    return (uint8_t)((EPD_GPIO->INDR & EPD_BUSY_MASK) ? 1u : 0u);
}

uint8_t bsp_epd_is_busy(void)
{
    return (epd_busy_level() == (uint8_t)EPD_BUSY_ACTIVE_LEVEL) ? 1u : 0u;
}

/*
 * Wait for BUSY to be asserted (within assert_window_ms), then wait for it to
 * be released (within timeout_ms).  If BUSY never asserts, the function still
 * returns OK after the observation window; the caller keeps its normal timing
 * fallback for refresh.
 */
static bsp_epd_status_t epd_wait_busy(uint32_t assert_window_ms,
                                      uint32_t timeout_ms)
{
    uint32_t i;
    uint32_t elapsed = 0u;

    s_operation_busy_seen = 0u;

    for (i = 0u; i < assert_window_ms; i++)
    {
        if (bsp_epd_is_busy() != 0u)
        {
            s_operation_busy_seen = 1u;
            break;
        }
        Delay_Ms(1u);
    }

    while (bsp_epd_is_busy() != 0u)
    {
        s_operation_busy_seen = 1u;

        if (elapsed >= timeout_ms)
        {
            return BSP_EPD_BUSY_TIMEOUT;
        }

        Delay_Ms(1u);
        elapsed++;
    }

    return BSP_EPD_OK;
}

/* -------------------------------------------------------------------------- */
/* SPI command/data helpers                                                   */
/* -------------------------------------------------------------------------- */

/*
 * Send one command and, optionally, its parameter bytes.  CS is held low for
 * the complete command+data sequence, which matches the UC8179C write timing.
 */
static void epd_send_command(uint8_t command, const uint8_t *data,
                             uint32_t length)
{
    uint32_t i;

    EPD_GPIO->BCR = EPD_CS_MASK;
    EPD_GPIO->BCR = EPD_DC_MASK;          /* command */
    epd_spi_delay();
    epd_spi_write_byte(command);

    if ((data != 0) && (length > 0u))
    {
        EPD_GPIO->BSHR = EPD_DC_MASK;     /* data */
        epd_spi_delay();

        for (i = 0u; i < length; i++)
        {
            epd_spi_write_byte(data[i]);
        }
    }

    epd_spi_delay();
    EPD_GPIO->BSHR = EPD_CS_MASK;
    EPD_GPIO->BSHR = EPD_DC_MASK;
}

/*
 * Stream a rectangular part of a full-size framebuffer after a data-start
 * command.  The framebuffer stays row-major on the MCU side; the window's
 * rows are selected and sent in panel order.
 */
static void epd_write_window_plane(uint8_t command, const uint8_t *frame,
                                   uint16_t x0, uint16_t y0,
                                   uint16_t x1, uint16_t y1)
{
    uint16_t y;
    uint16_t x_byte;
    uint16_t first_byte = (uint16_t)(x0 >> 3);
    uint16_t last_byte = (uint16_t)(x1 >> 3);

    EPD_GPIO->BCR = EPD_CS_MASK;
    EPD_GPIO->BCR = EPD_DC_MASK;
    epd_spi_delay();
    epd_spi_write_byte(command);

    EPD_GPIO->BSHR = EPD_DC_MASK;
    epd_spi_delay();

    for (y = y0; y <= y1; y++)
    {
        const uint8_t *row = &frame[(uint32_t)y * EPD_ROW_BYTES];

        for (x_byte = first_byte; x_byte <= last_byte; x_byte++)
        {
            epd_spi_write_byte(row[x_byte]);
        }
    }

    epd_spi_delay();
    EPD_GPIO->BSHR = EPD_CS_MASK;
    EPD_GPIO->BSHR = EPD_DC_MASK;
}

/*
 * Stream a 480x648 portrait framebuffer as a 648x480 panel image. The mapping
 * is a 90-degree clockwise rotation:
 *   panel[x][y] = portrait[y][647 - x]
 * No second framebuffer is needed; each panel byte is assembled on the fly.
 */
static void epd_write_portrait_plane(uint8_t command, const uint8_t *frame)
{
    uint16_t panel_y;
    uint16_t panel_byte;
    uint8_t bit;

    EPD_GPIO->BCR = EPD_CS_MASK;
    EPD_GPIO->BCR = EPD_DC_MASK;
    epd_spi_delay();
    epd_spi_write_byte(command);

    EPD_GPIO->BSHR = EPD_DC_MASK;
    epd_spi_delay();

    for (panel_y = 0u; panel_y < EPD_HEIGHT; panel_y++)
    {
        uint16_t source_byte = (uint16_t)(panel_y >> 3);
        uint8_t source_mask = (uint8_t)(0x80u >> (panel_y & 7u));

        for (panel_byte = 0u; panel_byte < EPD_ROW_BYTES; panel_byte++)
        {
            uint8_t out = 0u;

            for (bit = 0u; bit < 8u; bit++)
            {
                uint16_t panel_x = (uint16_t)((panel_byte * 8u) + bit);
                uint16_t source_v = (uint16_t)(EPD_WIDTH - 1u - panel_x);

                if ((frame[(uint32_t)source_v * EPD_PORTRAIT_ROW_BYTES +
                           source_byte] & source_mask) != 0u)
                {
                    out |= (uint8_t)(0x80u >> bit);
                }
            }

            epd_spi_write_byte(out);
        }
    }

    epd_spi_delay();
    EPD_GPIO->BSHR = EPD_CS_MASK;
    EPD_GPIO->BSHR = EPD_DC_MASK;
}

static void epd_set_window(uint16_t x0, uint16_t y0,
                           uint16_t x1, uint16_t y1)
{
    uint8_t window[9];

    window[0] = (uint8_t)((x0 >> 8) & 0xFFu);
    window[1] = (uint8_t)(x0 & 0xFFu);
    window[2] = (uint8_t)((x1 >> 8) & 0xFFu);
    window[3] = (uint8_t)(x1 & 0xFFu);
    window[4] = (uint8_t)((y0 >> 8) & 0xFFu);
    window[5] = (uint8_t)(y0 & 0xFFu);
    window[6] = (uint8_t)((y1 >> 8) & 0xFFu);
    window[7] = (uint8_t)(y1 & 0xFFu);
    window[8] = 0x01u;

    epd_send_command(EPD_CMD_PTIN, 0, 0u);
    epd_send_command(EPD_CMD_PTL, window, sizeof(window));
}

/* -------------------------------------------------------------------------- */
/* Public BSP API                                                             */
/* -------------------------------------------------------------------------- */

static void epd_reset(void)
{
    EPD_GPIO->BSHR = EPD_RST_MASK;
    Delay_Ms(200u);
    EPD_GPIO->BCR = EPD_RST_MASK;
    Delay_Ms(2u);                      /* keep the low pulse short */
    EPD_GPIO->BSHR = EPD_RST_MASK;
    Delay_Ms(200u);
}

bsp_epd_status_t bsp_epd_init(void)
{
    static const uint8_t psr = EPD_PSR_VALUE;
    static const uint8_t ccset = EPD_CCSET_VALUE;
    static const uint8_t tsset = EPD_TSSET_DEEP;
    bsp_epd_status_t status;

    s_initialized = 0u;
    s_power_on_busy_seen = 0u;

    epd_gpio_init();
    epd_reset();

    /* Configure the panel for the register waveform used by this module. */
    epd_send_command(EPD_CMD_PSR, &psr, 1u);
    epd_send_command(EPD_CMD_CCSET, &ccset, 1u);
    epd_send_command(EPD_CMD_TSSET, &tsset, 1u);

    epd_send_command(EPD_CMD_PON, 0, 0u);
    status = epd_wait_busy(EPD_BUSY_ASSERT_WINDOW_MS, EPD_BUSY_TIMEOUT_MS);
    s_power_on_busy_seen = s_operation_busy_seen;

    if (status == BSP_EPD_OK)
    {
        s_initialized = 1u;
    }

    return status;
}

bsp_epd_status_t bsp_epd_show_window(const uint8_t *frame,
                                     uint16_t x0, uint16_t y0,
                                     uint16_t x1, uint16_t y1,
                                     const uint8_t *old_frame)
{
    static const uint8_t cdi_new[2] = {0xA9u, 0x07u};
    bsp_epd_status_t status;

    if (s_initialized == 0u)
    {
        return BSP_EPD_NOT_INITIALIZED;
    }

    if ((frame == 0) || (x0 > x1) || (y0 > y1) ||
        (x1 >= EPD_WIDTH) || (y1 >= EPD_HEIGHT))
    {
        return BSP_EPD_PARAM_ERROR;
    }

    if (((x0 & 7u) != 0u) || (((x1 + 1u) & 7u) != 0u))
    {
        return BSP_EPD_PARAM_ERROR;
    }

    epd_set_window(x0, y0, x1, y1);
    epd_send_command(EPD_CMD_CDI, cdi_new, sizeof(cdi_new));

    if (old_frame != 0)
    {
        epd_write_window_plane(EPD_CMD_DTM1, old_frame, x0, y0, x1, y1);
    }

    epd_write_window_plane(EPD_CMD_DTM2, frame, x0, y0, x1, y1);

    s_refresh_busy_seen = 0u;
    epd_send_command(EPD_CMD_DRF, 0, 0u);
    status = epd_wait_busy(EPD_BUSY_ASSERT_WINDOW_MS, EPD_BUSY_TIMEOUT_MS);
    s_refresh_busy_seen = s_operation_busy_seen;

    if (status != BSP_EPD_OK)
    {
        return status;
    }

    /*
     * If BUSY is not wired correctly, do not end the waveform immediately.
     * The reference deep waveform takes about 2.8 s.
     */
    if (s_refresh_busy_seen == 0u)
    {
        Delay_Ms(EPD_REFRESH_FALLBACK_MS);
    }

    epd_send_command(EPD_CMD_PTOUT, 0, 0u);

    return BSP_EPD_OK;
}

bsp_epd_status_t bsp_epd_show_full(const uint8_t *frame)
{
    return bsp_epd_show_window(frame, 0u, 0u,
                               (uint16_t)(EPD_WIDTH - 1u),
                               (uint16_t)(EPD_HEIGHT - 1u), 0);
}

bsp_epd_status_t bsp_epd_show_full_portrait(const uint8_t *frame)
{
    static const uint8_t cdi_new[2] = {0xA9u, 0x07u};
    bsp_epd_status_t status;

    if (s_initialized == 0u)
    {
        return BSP_EPD_NOT_INITIALIZED;
    }

    if (frame == 0)
    {
        return BSP_EPD_PARAM_ERROR;
    }

    epd_set_window(0u, 0u,
                   (uint16_t)(EPD_WIDTH - 1u),
                   (uint16_t)(EPD_HEIGHT - 1u));
    epd_send_command(EPD_CMD_CDI, cdi_new, sizeof(cdi_new));
    epd_write_portrait_plane(EPD_CMD_DTM2, frame);

    s_refresh_busy_seen = 0u;
    epd_send_command(EPD_CMD_DRF, 0, 0u);
    status = epd_wait_busy(EPD_BUSY_ASSERT_WINDOW_MS, EPD_BUSY_TIMEOUT_MS);
    s_refresh_busy_seen = s_operation_busy_seen;

    if (status != BSP_EPD_OK)
    {
        return status;
    }

    if (s_refresh_busy_seen == 0u)
    {
        Delay_Ms(EPD_REFRESH_FALLBACK_MS);
    }

    epd_send_command(EPD_CMD_PTOUT, 0, 0u);

    return BSP_EPD_OK;
}

bsp_epd_status_t bsp_epd_sleep(void)
{
    static const uint8_t cdi_off = 0xF7u;
    static const uint8_t dslp = EPD_DSLP_CHECK;
    bsp_epd_status_t status;

    if (s_initialized == 0u)
    {
        return BSP_EPD_NOT_INITIALIZED;
    }

    epd_send_command(EPD_CMD_CDI, &cdi_off, 1u);
    epd_send_command(EPD_CMD_POF, 0, 0u);

    status = epd_wait_busy(EPD_BUSY_ASSERT_WINDOW_MS, 5000u);
    if (status != BSP_EPD_OK)
    {
        return status;
    }

    epd_send_command(EPD_CMD_DSLP, &dslp, 1u);
    s_initialized = 0u;

    return BSP_EPD_OK;
}

uint8_t bsp_epd_power_on_busy_seen(void)
{
    return s_power_on_busy_seen;
}

uint8_t bsp_epd_refresh_busy_seen(void)
{
    return s_refresh_busy_seen;
}

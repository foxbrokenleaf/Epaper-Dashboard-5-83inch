/*******************************************************************************
 * bsp_epd0583a51.h - low-level BSP for the 5.83" 648x480 e-paper panel
 *
 * Module label on the FPC: HE0583A51
 * Controller              : UC8179C
 * Interface               : 4-wire SPI, software bit-bang, mode 0, MSB first
 *
 * CH32V307 wiring:
 *   PA0 -> BUSY   (input, LOW while the controller is busy)
 *   PA1 -> CS     (output, active low)
 *   PA2 -> DC     (output, 0 = command, 1 = data)
 *   PA3 -> RST    (output, active low)
 *   PA4 -> SDA    (output, MOSI)
 *   PA5 -> SCK    (output, serial clock)
 *
 * Framebuffer format (owned by the application layer):
 *   648 x 480 pixels, 1 bit/pixel, 81 bytes per row, 38880 bytes total.
 *   One byte holds 8 horizontally adjacent pixels, MSB is the left pixel.
 *   Bit value 1 = white, 0 = black. The panel's own polarity is the same, so
 *   no inversion is needed.
 *
 * This header and its .c file contain only the hardware/controller layer.
 * Drawing, fonts and the demo page live in epd_app.c.
 ******************************************************************************/
#ifndef BSP_EPD0583A51_H
#define BSP_EPD0583A51_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EPD_WIDTH                648u
#define EPD_HEIGHT               480u
#define EPD_ROW_BYTES            (EPD_WIDTH / 8u)
#define EPD_FRAME_BYTES          (EPD_ROW_BYTES * EPD_HEIGHT)
#define EPD_PORTRAIT_WIDTH       EPD_HEIGHT
#define EPD_PORTRAIT_HEIGHT      EPD_WIDTH
#define EPD_PORTRAIT_ROW_BYTES   (EPD_PORTRAIT_WIDTH / 8u)
#define EPD_PORTRAIT_FRAME_BYTES (EPD_PORTRAIT_ROW_BYTES * EPD_PORTRAIT_HEIGHT)

/* GPIOA pin numbers. Change these if the board wiring changes. */
#define EPD_PIN_BUSY             0u
#define EPD_PIN_CS               1u
#define EPD_PIN_DC               2u
#define EPD_PIN_RST              3u
#define EPD_PIN_SDA              4u
#define EPD_PIN_SCK              5u

/* 0: BUSY low means busy (this panel), 1: BUSY high means busy. */
#ifndef EPD_BUSY_ACTIVE_LEVEL
#define EPD_BUSY_ACTIVE_LEVEL    0u
#endif

/* Maximum time to wait for the controller to release BUSY, in milliseconds. */
#ifndef EPD_BUSY_TIMEOUT_MS
#define EPD_BUSY_TIMEOUT_MS      15000u
#endif

/*
 * After PON/DRF the controller may take a few milliseconds before it drives
 * BUSY. Poll for this long before deciding that BUSY is absent.
 */
#ifndef EPD_BUSY_ASSERT_WINDOW_MS
#define EPD_BUSY_ASSERT_WINDOW_MS 100u
#endif

/*
 * If BUSY never asserts during a refresh, keep the controller powered for at
 * least this long instead of ending the waveform immediately. This only
 * affects the diagnostic/fallback path; a normal panel asserts BUSY.
 */
#ifndef EPD_REFRESH_FALLBACK_MS
#define EPD_REFRESH_FALLBACK_MS  4000u
#endif

typedef enum
{
    BSP_EPD_OK = 0,
    BSP_EPD_BUSY_TIMEOUT,
    BSP_EPD_PARAM_ERROR,
    BSP_EPD_NOT_INITIALIZED
} bsp_epd_status_t;

/*
 * Configure GPIO, reset the controller, load the register-waveform setup and
 * execute PON. On success the controller is powered and ready for a refresh.
 * Delay_Init() must already have been called.
 */
bsp_epd_status_t bsp_epd_init(void);

/*
 * Refresh the whole screen. frame must point to EPD_FRAME_BYTES bytes in the
 * MCU-side row-major format described above.
 */
bsp_epd_status_t bsp_epd_show_full(const uint8_t *frame);

/*
 * Refresh a 480x648 portrait framebuffer. The buffer uses 60 bytes per row
 * and is rotated 90 degrees clockwise while it is streamed to the 648x480
 * panel. Use this for the portrait todo page.
 */
bsp_epd_status_t bsp_epd_show_full_portrait(const uint8_t *frame);

/*
 * Refresh a rectangular window. Coordinates are inclusive and both frame
 * pointers are full EPD_FRAME_BYTES buffers. x0 must be 8-pixel aligned and
 * (x1 + 1) must be 8-pixel aligned.
 *
 * old_frame is the image currently on the panel. It may be NULL for the first
 * write or a full-screen update. For repeated partial updates of the same
 * window, pass the previous image so black-to-white transitions are driven.
 */
bsp_epd_status_t bsp_epd_show_window(const uint8_t *frame,
                                     uint16_t x0, uint16_t y0,
                                     uint16_t x1, uint16_t y1,
                                     const uint8_t *old_frame);

/* Power off and enter deep sleep. bsp_epd_init() is needed to wake the panel. */
bsp_epd_status_t bsp_epd_sleep(void);

/* Current BUSY state (1 = busy). */
uint8_t bsp_epd_is_busy(void);

/*
 * Diagnostics for the most recent operations. They report whether BUSY was
 * actually observed, not whether the refresh succeeded. A refresh can succeed
 * without catching the POWER_ON pulse; use refresh_busy_seen for debugging.
 */
uint8_t bsp_epd_power_on_busy_seen(void);
uint8_t bsp_epd_refresh_busy_seen(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_EPD0583A51_H */

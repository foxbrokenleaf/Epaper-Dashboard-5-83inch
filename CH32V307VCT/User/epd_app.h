/*******************************************************************************
 * epd_app.h - application layer for the 5.83" 648x480 e-paper demo
 *
 * Owns the 38880-byte framebuffer and all drawing operations. It does not
 * touch GPIO or the UC8179C command set; use bsp_epd0583a51.c for that.
 *
 * Framebuffer coordinates: (0,0) is the top-left corner, x is horizontal,
 * y is vertical. Bit value 1 = white, 0 = black.
 ******************************************************************************/
#ifndef EPD_APP_H
#define EPD_APP_H

#include <stdint.h>
#include "bsp_epd0583a51.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    EPD_APP_BLACK = 0,
    EPD_APP_WHITE = 1
} epd_app_color_t;

/* Clear the framebuffer to white. The panel is initialized separately. */
void epd_app_init(void);

/* Borrow the framebuffer. It is valid until the next drawing operation. */
uint8_t *epd_app_get_framebuffer(void);

/*
 * The same 38880-byte buffer can be used as a 648x480 landscape canvas or as
 * a 480x648 portrait canvas. Drawing functions use the current canvas size.
 */
void epd_app_set_canvas(uint16_t width, uint16_t height);
void epd_app_set_landscape(void);
void epd_app_set_portrait(void);
uint16_t epd_app_canvas_width(void);
uint16_t epd_app_canvas_height(void);

void epd_app_clear(epd_app_color_t color);
void epd_app_draw_pixel(uint16_t x, uint16_t y, epd_app_color_t color);
void epd_app_draw_hline(uint16_t x, uint16_t y, uint16_t length,
                        epd_app_color_t color);
void epd_app_draw_vline(uint16_t x, uint16_t y, uint16_t length,
                        epd_app_color_t color);
void epd_app_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       epd_app_color_t color);

/*
 * SimSun (Songti) ASCII text. scale = 1/2/3/4 uses 10/20/30/40 px glyphs;
 * the large demo values use scales 7/8/14/30.  Uppercase and lowercase are
 * both supported.
 */
uint16_t epd_app_text_width(const char *text, uint8_t scale);
void epd_app_draw_text(uint16_t x, uint16_t y, const char *text,
                       uint8_t scale, epd_app_color_t color);
void epd_app_draw_text_centered(uint16_t y, const char *text,
                                uint8_t scale, epd_app_color_t color);

/* Build the self-test page (border, text, banner, 1px stripes, checkerboard). */
void epd_app_draw_test_page(void);

/* -------------------------------------------------------------------------- */
/* OLED-style high-level drawing API                                          */
/* -------------------------------------------------------------------------- */

/*
 * The OLED-style API draws in black by default.  Use the existing
 * epd_app_draw_pixel()/epd_app_fill_rect()/epd_app_draw_text() functions when
 * an explicit white or black color is needed.
 */
#define EPD_FONT_6X8              6u   /* compatibility value: 10 px SimSun ASCII */
#define EPD_FONT_8X16             8u   /* compatibility value: 20 px SimSun ASCII */
#define EPD_FONT_SMALL            1u   /* 10 px SimSun ASCII */
#define EPD_FONT_NORMAL           2u   /* 20 px SimSun ASCII */
#define EPD_FONT_LARGE            3u   /* 30 px SimSun ASCII */
#define EPD_FONT_XLARGE           4u   /* 40 px SimSun ASCII */
#define EPD_UNFILLED              0u
#define EPD_FILLED                1u

/*
 * Full-panel refresh wrapper.  It initializes the UC8179C, and refreshes
 * either the 648x480 landscape canvas or the 480x648 portrait canvas.
 * The panel is put back into deep sleep after the refresh.
 * epd_app_update_area() currently falls back to this full refresh because the
 * portrait path uses a rotated streaming write and the project has only one
 * framebuffer.
 */
void epd_app_update(void);
void epd_app_update_area(int16_t x, int16_t y, uint16_t width, uint16_t height);

void epd_app_clear_screen(void);
void epd_app_clear_area(int16_t x, int16_t y, uint16_t width, uint16_t height);
void epd_app_reverse(void);
void epd_app_reverse_area(int16_t x, int16_t y, uint16_t width, uint16_t height);

/*
 * ASCII text helpers.  font_size accepts the OLED-style 6/8 values or the
 * native scales 1..4.  Numeric values are displayed in decimal, hexadecimal,
 * binary or fixed-point format and are left-aligned at (x,y).
 */
void epd_app_show_char(int16_t x, int16_t y, char chr, uint8_t font_size);
void epd_app_show_string(int16_t x, int16_t y, const char *string,
                         uint8_t font_size);
void epd_app_show_num(int16_t x, int16_t y, uint32_t number, uint8_t length,
                      uint8_t font_size);
void epd_app_show_signed_num(int16_t x, int16_t y, int32_t number,
                             uint8_t length, uint8_t font_size);
void epd_app_show_hex_num(int16_t x, int16_t y, uint32_t number, uint8_t length,
                          uint8_t font_size);
void epd_app_show_bin_num(int16_t x, int16_t y, uint32_t number, uint8_t length,
                          uint8_t font_size);
void epd_app_show_float_num(int16_t x, int16_t y, double number,
                            uint8_t int_length, uint8_t fra_length,
                            uint8_t font_size);
void epd_app_show_image(int16_t x, int16_t y, uint16_t width, uint16_t height,
                        const uint8_t *image);
void epd_app_printf(int16_t x, int16_t y, uint8_t font_size,
                    const char *format, ...);

/* Primitive drawing.  filled is EPD_UNFILLED or EPD_FILLED. */
void epd_app_draw_point(int16_t x, int16_t y);
uint8_t epd_app_get_point(int16_t x, int16_t y);
void epd_app_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void epd_app_draw_dashed_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void epd_app_draw_rectangle(int16_t x, int16_t y, uint16_t width,
                            uint16_t height, uint8_t filled);
void epd_app_draw_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                           int16_t x2, int16_t y2, uint8_t filled);
void epd_app_draw_circle(int16_t x, int16_t y, uint16_t radius, uint8_t filled);
void epd_app_draw_ellipse(int16_t x, int16_t y, uint16_t a, uint16_t b,
                          uint8_t filled);
void epd_app_draw_arc(int16_t x, int16_t y, uint16_t radius,
                      int16_t start_angle, int16_t end_angle, uint8_t filled);

#ifdef __cplusplus
}
#endif

#endif /* EPD_APP_H */

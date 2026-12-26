/*******************************************************************************
 * epd_ui.h - drawing widgets for the e-paper dashboard pages
 *
 * epd_app owns the framebuffer. This layer adds:
 *   - mixed Chinese/ASCII text using the SimSun bitmap font module
 *   - rectangle, line, card and progress-bar primitives
 *   - time-series chart widget with thin/thick solid series
 *   - Wi-Fi, network, weather, thermometer and humidity bitmap icons
 ******************************************************************************/
#ifndef EPD_UI_H
#define EPD_UI_H

#include <stdint.h>
#include "epd_app.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    const char *title;
    const uint8_t *series_a;
    const char *name_a;
    uint8_t weight_a;
    const uint8_t *series_b;
    const char *name_b;
    uint8_t weight_b;
    uint16_t samples;
    uint8_t min_value;
    uint8_t max_value;
} epd_ui_chart_t;

/* Mixed text: ASCII 20 px, Chinese 16 px SimSun glyphs. */
uint16_t epd_ui_text_width(const char *text);
void epd_ui_draw_text(uint16_t x, uint16_t y, const char *text,
                      epd_app_color_t color);
void epd_ui_draw_text_right(uint16_t right_x, uint16_t y, const char *text,
                            epd_app_color_t color);
void epd_ui_draw_text_centered(uint16_t y, const char *text,
                               epd_app_color_t color);

void epd_ui_draw_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                      epd_app_color_t color);
void epd_ui_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                      epd_app_color_t color, uint8_t thickness);

void epd_ui_draw_card(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                      const char *title);
void epd_ui_draw_progress_bar(uint16_t x, uint16_t y, uint16_t width,
                              uint16_t height, uint8_t percent,
                              epd_app_color_t color);

/* Bitmap rows are packed MSB-first, width does not need to be byte aligned. */
void epd_ui_draw_bitmap(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                        const uint8_t *bitmap, epd_app_color_t color);

void epd_ui_draw_wifi_icon(uint16_t x, uint16_t y, epd_app_color_t color);
void epd_ui_draw_weather_icon(uint16_t x, uint16_t y, epd_app_color_t color);
void epd_ui_draw_network_icon(uint16_t x, uint16_t y, epd_app_color_t color);
void epd_ui_draw_thermometer_icon(uint16_t x, uint16_t y, epd_app_color_t color);
void epd_ui_draw_humidity_icon(uint16_t x, uint16_t y, epd_app_color_t color);

void epd_ui_draw_chart(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       const epd_ui_chart_t *chart);

#ifdef __cplusplus
}
#endif

#endif /* EPD_UI_H */

/*******************************************************************************
 * epd_ui_font.h - SimSun (Songti) bitmap glyphs for the UI
 *
 * Glyph tables are generated from the locally installed SimSun font by
 * tools/gen_ui_font.py.  ASCII is available at several scales; Chinese is
 * available at 16 px.  Scale mapping:
 *   1 -> 10 px, 2 -> 20 px, 3 -> 30 px, 4 -> 40 px,
 *   7 -> 56 px, 8 -> 64 px, 14 -> 112 px, 30 -> 200 px.
 ******************************************************************************/
#ifndef EPD_UI_FONT_H
#define EPD_UI_FONT_H

#include <stdint.h>
#include "epd_app.h"

#ifdef __cplusplus
extern "C" {
#endif

uint16_t epd_ui_font_ascii_char_width(char ch, uint8_t scale);
uint16_t epd_ui_font_ascii_width(const char *text, uint8_t scale);
void epd_ui_font_draw_ascii(uint16_t x, uint16_t y, const char *text,
                            uint8_t scale, epd_app_color_t color);

uint8_t epd_ui_font_has_cn(uint32_t codepoint);
uint16_t epd_ui_font_celsius_width(uint8_t scale);
void epd_ui_font_draw_celsius(uint16_t x, uint16_t y, uint8_t scale,
                              epd_app_color_t color);

uint16_t epd_ui_font_cn_width(uint32_t codepoint);
void epd_ui_font_draw_cn(uint16_t x, uint16_t y, uint32_t codepoint,
                         epd_app_color_t color);

#ifdef __cplusplus
}
#endif

#endif /* EPD_UI_FONT_H */

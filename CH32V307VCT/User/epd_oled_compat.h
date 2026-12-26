/*******************************************************************************
 * epd_oled_compat.h - optional OLED-style names for the e-paper app API
 *
 * Include this header instead of an OLED driver header when porting a UI that
 * calls OLED_* functions.  The names map to the e-paper application layer:
 *
 *   OLED_Init      -> epd_app_init        (clears the framebuffer)
 *   OLED_Update    -> epd_app_update      (full e-paper refresh, slow)
 *   OLED_Clear     -> epd_app_clear_screen (white background)
 *   OLED_8X16/6X8  -> 20 px / 10 px SimSun ASCII scales
 *   ShowImage      -> bit 1 pixels are drawn black
 *
 * epd_app_update_area() is currently a full-refresh fallback because the
 * portrait path is streamed with a 90-degree rotation and there is only one
 * framebuffer.  Use the native epd_app_* color API for white-on-black text and
 * for explicit color control.
 ******************************************************************************/
#ifndef EPD_OLED_COMPAT_H
#define EPD_OLED_COMPAT_H

#include "epd_app.h"

#define OLED_8X16                  EPD_FONT_8X16
#define OLED_6X8                   EPD_FONT_6X8
#define OLED_UNFILLED              EPD_UNFILLED
#define OLED_FILLED                EPD_FILLED

#define OLED_Init                  epd_app_init
#define OLED_Update                epd_app_update
#define OLED_UpdateArea            epd_app_update_area
#define OLED_Clear                 epd_app_clear_screen
#define OLED_ClearArea             epd_app_clear_area
#define OLED_Reverse               epd_app_reverse
#define OLED_ReverseArea           epd_app_reverse_area

#define OLED_ShowChar              epd_app_show_char
#define OLED_ShowString            epd_app_show_string
#define OLED_ShowNum               epd_app_show_num
#define OLED_ShowSignedNum         epd_app_show_signed_num
#define OLED_ShowHexNum            epd_app_show_hex_num
#define OLED_ShowBinNum            epd_app_show_bin_num
#define OLED_ShowFloatNum          epd_app_show_float_num
#define OLED_ShowImage             epd_app_show_image
#define OLED_Printf                epd_app_printf

#define OLED_DrawPoint             epd_app_draw_point
#define OLED_GetPoint              epd_app_get_point
#define OLED_DrawLine              epd_app_draw_line
#define OLED_DrawDashedLine        epd_app_draw_dashed_line
#define OLED_DrawRectangle         epd_app_draw_rectangle
#define OLED_DrawTriangle          epd_app_draw_triangle
#define OLED_DrawCircle            epd_app_draw_circle
#define OLED_DrawEllipse           epd_app_draw_ellipse
#define OLED_DrawArc               epd_app_draw_arc

#endif /* EPD_OLED_COMPAT_H */
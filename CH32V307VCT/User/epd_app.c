/*******************************************************************************
 * epd_app.c - application layer: framebuffer, drawing and the test page
 ******************************************************************************/
#include "epd_app.h"
#include "epd_ui_font.h"
#include <stdio.h>
#include <stdarg.h>

static uint8_t s_framebuffer[EPD_FRAME_BYTES];
static uint16_t s_canvas_width = EPD_WIDTH;
static uint16_t s_canvas_height = EPD_HEIGHT;
static uint16_t s_canvas_row_bytes = EPD_ROW_BYTES;

void epd_app_set_canvas(uint16_t width, uint16_t height)
{
    uint32_t row_bytes;

    if ((width == 0u) || (height == 0u))
    {
        return;
    }

    row_bytes = ((uint32_t)width + 7u) / 8u;
    if ((row_bytes * (uint32_t)height) > (uint32_t)EPD_FRAME_BYTES)
    {
        return;
    }

    s_canvas_width = width;
    s_canvas_height = height;
    s_canvas_row_bytes = (uint16_t)row_bytes;
}

void epd_app_set_landscape(void)
{
    epd_app_set_canvas((uint16_t)EPD_WIDTH, (uint16_t)EPD_HEIGHT);
}

void epd_app_set_portrait(void)
{
    epd_app_set_canvas((uint16_t)EPD_HEIGHT, (uint16_t)EPD_WIDTH);
}

uint16_t epd_app_canvas_width(void)
{
    return s_canvas_width;
}

uint16_t epd_app_canvas_height(void)
{
    return s_canvas_height;
}

void epd_app_init(void)
{
    epd_app_set_landscape();
    epd_app_clear(EPD_APP_WHITE);
}

uint8_t *epd_app_get_framebuffer(void)
{
    return s_framebuffer;
}

void epd_app_clear(epd_app_color_t color)
{
    uint32_t i;
    uint8_t fill = (color == EPD_APP_WHITE) ? 0xFFu : 0x00u;

    for (i = 0u; i < EPD_FRAME_BYTES; i++)
    {
        s_framebuffer[i] = fill;
    }
}

void epd_app_draw_pixel(uint16_t x, uint16_t y, epd_app_color_t color)
{
    uint32_t index;
    uint8_t mask;

    if ((x >= s_canvas_width) || (y >= s_canvas_height))
    {
        return;
    }

    index = ((uint32_t)y * s_canvas_row_bytes) + (uint32_t)(x >> 3);
    mask = (uint8_t)(0x80u >> (x & 0x07u));

    if (color == EPD_APP_BLACK)
    {
        s_framebuffer[index] &= (uint8_t)(~mask);
    }
    else
    {
        s_framebuffer[index] |= mask;
    }
}

void epd_app_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       epd_app_color_t color)
{
    uint32_t px;
    uint32_t py;
    uint32_t x_end;
    uint32_t y_end;

    if ((width == 0u) || (height == 0u))
    {
        return;
    }

    if ((x >= s_canvas_width) || (y >= s_canvas_height))
    {
        return;
    }

    x_end = (uint32_t)x + width;
    y_end = (uint32_t)y + height;

    if (x_end > s_canvas_width)
    {
        x_end = s_canvas_width;
    }
    if (y_end > s_canvas_height)
    {
        y_end = s_canvas_height;
    }

    for (py = y; py < y_end; py++)
    {
        for (px = x; px < x_end; px++)
        {
            epd_app_draw_pixel((uint16_t)px, (uint16_t)py, color);
        }
    }
}

void epd_app_draw_hline(uint16_t x, uint16_t y, uint16_t length,
                        epd_app_color_t color)
{
    epd_app_fill_rect(x, y, length, 1u, color);
}

void epd_app_draw_vline(uint16_t x, uint16_t y, uint16_t length,
                        epd_app_color_t color)
{
    epd_app_fill_rect(x, y, 1u, length, color);
}

uint16_t epd_app_text_width(const char *text, uint8_t scale)
{
    return epd_ui_font_ascii_width(text, scale);
}

void epd_app_draw_text(uint16_t x, uint16_t y, const char *text,
                       uint8_t scale, epd_app_color_t color)
{
    epd_ui_font_draw_ascii(x, y, text, scale, color);
}

void epd_app_draw_text_centered(uint16_t y, const char *text,
                                uint8_t scale, epd_app_color_t color)
{
    uint16_t width = epd_app_text_width(text, scale);
    uint16_t x = (width >= s_canvas_width) ? 0u
                                      : (uint16_t)((s_canvas_width - width) / 2u);

    epd_app_draw_text(x, y, text, scale, color);
}

/* -------------------------------------------------------------------------- */
/* OLED-style high-level API                                                  */
/* -------------------------------------------------------------------------- */

static const int16_t s_sin90[91] =
{
    0, 17, 35, 52, 70, 87, 105, 122, 139, 156, 174, 191,
    208, 225, 242, 259, 276, 292, 309, 326, 342, 358, 375, 391,
    407, 423, 438, 454, 469, 485, 500, 515, 530, 545, 559, 574,
    588, 602, 616, 629, 643, 656, 669, 682, 695, 707, 719, 731,
    743, 755, 766, 777, 788, 799, 809, 819, 829, 839, 848, 857,
    866, 875, 883, 891, 899, 906, 914, 921, 927, 934, 940, 946,
    951, 956, 961, 966, 970, 974, 978, 982, 985, 988, 990, 993,
    995, 996, 998, 999, 999, 1000, 1000
};

static int16_t app_sin_deg(int16_t angle)
{
    int16_t a = (int16_t)(angle % 360);

    if (a < 0)
    {
        a = (int16_t)(a + 360);
    }
    if (a <= 90)
    {
        return s_sin90[a];
    }
    if (a <= 180)
    {
        return s_sin90[180 - a];
    }
    if (a <= 270)
    {
        return (int16_t)(-s_sin90[a - 180]);
    }
    return (int16_t)(-s_sin90[360 - a]);
}

static int16_t app_cos_deg(int16_t angle)
{
    return app_sin_deg((int16_t)(angle + 90));
}

static uint8_t app_font_scale(uint8_t font_size)
{
    switch (font_size)
    {
        case 6u: return 1u;
        case 8u: return 2u;
        case 1u: case 2u: case 3u: case 4u: return font_size;
        default: return 2u;
    }
}

void epd_app_update(void)
{
    bsp_epd_status_t status = bsp_epd_init();

    if (status != BSP_EPD_OK)
    {
        return;
    }

    if ((s_canvas_width == (uint16_t)EPD_PORTRAIT_WIDTH) &&
        (s_canvas_height == (uint16_t)EPD_PORTRAIT_HEIGHT))
    {
        (void)bsp_epd_show_full_portrait(s_framebuffer);
    }
    else
    {
        (void)bsp_epd_show_full(s_framebuffer);
    }

    (void)bsp_epd_sleep();
}

void epd_app_update_area(int16_t x, int16_t y, uint16_t width, uint16_t height)
{
    (void)x;
    (void)y;
    (void)width;
    (void)height;
    epd_app_update();
}

void epd_app_clear_screen(void)
{
    epd_app_clear(EPD_APP_WHITE);
}

void epd_app_clear_area(int16_t x, int16_t y, uint16_t width, uint16_t height)
{
    if ((x < 0) || (y < 0))
    {
        return;
    }

    epd_app_fill_rect((uint16_t)x, (uint16_t)y, width, height, EPD_APP_WHITE);
}

void epd_app_reverse(void)
{
    uint32_t i;

    for (i = 0u; i < EPD_FRAME_BYTES; i++)
    {
        s_framebuffer[i] = (uint8_t)(~s_framebuffer[i]);
    }
}

void epd_app_reverse_area(int16_t x, int16_t y, uint16_t width, uint16_t height)
{
    uint32_t px;
    uint32_t py;
    uint32_t x_end;
    uint32_t y_end;

    if ((x < 0) || (y < 0) || (width == 0u) || (height == 0u))
    {
        return;
    }

    x_end = (uint32_t)x + width;
    y_end = (uint32_t)y + height;
    if (x_end > s_canvas_width)
    {
        x_end = s_canvas_width;
    }
    if (y_end > s_canvas_height)
    {
        y_end = s_canvas_height;
    }

    for (py = (uint32_t)y; py < y_end; py++)
    {
        for (px = (uint32_t)x; px < x_end; px++)
        {
            uint8_t bit = epd_app_get_point((int16_t)px, (int16_t)py);
            epd_app_draw_pixel((uint16_t)px, (uint16_t)py,
                               (bit != 0u) ? EPD_APP_BLACK : EPD_APP_WHITE);
        }
    }
}

void epd_app_show_char(int16_t x, int16_t y, char chr, uint8_t font_size)
{
    char text[2];

    if ((x < 0) || (y < 0))
    {
        return;
    }

    text[0] = chr;
    text[1] = 0;
    epd_app_draw_text((uint16_t)x, (uint16_t)y, text,
                      app_font_scale(font_size), EPD_APP_BLACK);
}

void epd_app_show_string(int16_t x, int16_t y, const char *string,
                         uint8_t font_size)
{
    if ((x < 0) || (y < 0) || (string == 0))
    {
        return;
    }

    epd_app_draw_text((uint16_t)x, (uint16_t)y, string,
                      app_font_scale(font_size), EPD_APP_BLACK);
}

void epd_app_show_num(int16_t x, int16_t y, uint32_t number, uint8_t length,
                      uint8_t font_size)
{
    char text[24];

    if (length > 20u)
    {
        length = 20u;
    }

    snprintf(text, sizeof(text), "%0*lu", (int)length,
             (unsigned long)number);
    epd_app_show_string(x, y, text, font_size);
}

void epd_app_show_signed_num(int16_t x, int16_t y, int32_t number,
                             uint8_t length, uint8_t font_size)
{
    char text[24];

    if (length > 18u)
    {
        length = 18u;
    }

    snprintf(text, sizeof(text), "%0*ld", (int)length,
             (long)number);
    epd_app_show_string(x, y, text, font_size);
}

void epd_app_show_hex_num(int16_t x, int16_t y, uint32_t number, uint8_t length,
                          uint8_t font_size)
{
    char text[24];

    if (length > 20u)
    {
        length = 20u;
    }

    snprintf(text, sizeof(text), "%0*lX", (int)length,
             (unsigned long)number);
    epd_app_show_string(x, y, text, font_size);
}

void epd_app_show_bin_num(int16_t x, int16_t y, uint32_t number, uint8_t length,
                          uint8_t font_size)
{
    char text[33];
    uint8_t i;

    if (length == 0u)
    {
        length = 1u;
    }
    if (length > 32u)
    {
        length = 32u;
    }

    for (i = 0u; i < length; i++)
    {
        uint8_t bit = (uint8_t)((number >> (length - 1u - i)) & 1u);
        text[i] = (bit != 0u) ? '1' : '0';
    }
    text[length] = 0;

    epd_app_show_string(x, y, text, font_size);
}

void epd_app_show_float_num(int16_t x, int16_t y, double number,
                            uint8_t int_length, uint8_t fra_length,
                            uint8_t font_size)
{
    char text[48];
    char int_part[24];
    char frac_part[16];
    uint8_t neg = 0u;
    uint8_t i;
    uint64_t scale = 1u;
    uint64_t scaled;
    uint64_t whole;
    uint64_t frac;
    int n = 0;

    if (fra_length > 9u)
    {
        fra_length = 9u;
    }
    if (int_length > 10u)
    {
        int_length = 10u;
    }
    if (number < 0.0)
    {
        neg = 1u;
        number = -number;
    }

    for (i = 0u; i < fra_length; i++)
    {
        scale *= 10u;
    }

    scaled = (uint64_t)((number * (double)scale) + 0.5);
    whole = scaled / scale;
    frac = scaled % scale;

    if (int_length == 0u)
    {
        int_length = 1u;
    }

    snprintf(int_part, sizeof(int_part), "%0*lu", (int)int_length,
             (unsigned long)whole);
    if (fra_length != 0u)
    {
        snprintf(frac_part, sizeof(frac_part), "%0*lu", (int)fra_length,
                 (unsigned long)frac);
    }

    if (neg != 0u)
    {
        text[n++] = '-';
    }
    for (i = 0u; (int_part[i] != 0) && (n < 47); i++)
    {
        text[n++] = int_part[i];
    }
    if (fra_length != 0u)
    {
        if (n < 47)
        {
            text[n++] = '.';
        }
        for (i = 0u; (frac_part[i] != 0) && (n < 47); i++)
        {
            text[n++] = frac_part[i];
        }
    }
    text[n] = 0;

    epd_app_show_string(x, y, text, font_size);
}

void epd_app_show_image(int16_t x, int16_t y, uint16_t width, uint16_t height,
                        const uint8_t *image)
{
    uint16_t row;
    uint16_t col;
    uint16_t row_bytes;

    if ((x < 0) || (y < 0) || (image == 0) || (width == 0u) || (height == 0u))
    {
        return;
    }

    row_bytes = (uint16_t)((width + 7u) / 8u);
    for (row = 0u; row < height; row++)
    {
        for (col = 0u; col < width; col++)
        {
            if ((image[(uint32_t)row * row_bytes + (col >> 3)] &
                 (uint8_t)(0x80u >> (col & 7u))) != 0u)
            {
                epd_app_draw_pixel((uint16_t)(x + col),
                                   (uint16_t)(y + row), EPD_APP_BLACK);
            }
        }
    }
}

void epd_app_printf(int16_t x, int16_t y, uint8_t font_size,
                    const char *format, ...)
{
    char text[128];
    va_list args;

    if ((x < 0) || (y < 0) || (format == 0))
    {
        return;
    }

    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);

    epd_app_draw_text((uint16_t)x, (uint16_t)y, text,
                      app_font_scale(font_size), EPD_APP_BLACK);
}

void epd_app_draw_point(int16_t x, int16_t y)
{
    if ((x < 0) || (y < 0))
    {
        return;
    }

    epd_app_draw_pixel((uint16_t)x, (uint16_t)y, EPD_APP_BLACK);
}

uint8_t epd_app_get_point(int16_t x, int16_t y)
{
    uint32_t index;
    uint8_t mask;

    if ((x < 0) || (y < 0) ||
        (x >= (int16_t)s_canvas_width) || (y >= (int16_t)s_canvas_height))
    {
        return 0u;
    }

    index = ((uint32_t)y * s_canvas_row_bytes) + (uint32_t)(x >> 3);
    mask = (uint8_t)(0x80u >> (x & 7));
    return ((s_framebuffer[index] & mask) != 0u) ? 1u : 0u;
}

void epd_app_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int16_t dx = (int16_t)((x1 >= x0) ? (x1 - x0) : (x0 - x1));
    int16_t dy = (int16_t)((y1 >= y0) ? (y1 - y0) : (y0 - y1));
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = (int16_t)(dx - dy);
    int16_t e2;

    for (;;)
    {
        epd_app_draw_point(x0, y0);

        if ((x0 == x1) && (y0 == y1))
        {
            break;
        }

        e2 = (int16_t)(err * 2);
        if (e2 > -dy)
        {
            err = (int16_t)(err - dy);
            x0 = (int16_t)(x0 + sx);
        }
        if (e2 < dx)
        {
            err = (int16_t)(err + dx);
            y0 = (int16_t)(y0 + sy);
        }
    }
}

void epd_app_draw_dashed_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    int16_t dx = (int16_t)((x1 >= x0) ? (x1 - x0) : (x0 - x1));
    int16_t dy = (int16_t)((y1 >= y0) ? (y1 - y0) : (y0 - y1));
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = (int16_t)(dx - dy);
    int16_t e2;
    uint8_t step = 0u;

    for (;;)
    {
        if ((step & 4u) == 0u)
        {
            epd_app_draw_point(x0, y0);
        }
        step++;

        if ((x0 == x1) && (y0 == y1))
        {
            break;
        }

        e2 = (int16_t)(err * 2);
        if (e2 > -dy)
        {
            err = (int16_t)(err - dy);
            x0 = (int16_t)(x0 + sx);
        }
        if (e2 < dx)
        {
            err = (int16_t)(err + dx);
            y0 = (int16_t)(y0 + sy);
        }
    }
}

void epd_app_draw_rectangle(int16_t x, int16_t y, uint16_t width,
                            uint16_t height, uint8_t filled)
{
    if ((width == 0u) || (height == 0u))
    {
        return;
    }

    if (filled != 0u)
    {
        if ((x < 0) || (y < 0))
        {
            return;
        }
        epd_app_fill_rect((uint16_t)x, (uint16_t)y, width, height,
                          EPD_APP_BLACK);
    }
    else
    {
        int16_t x1 = (int16_t)(x + (int16_t)width - 1);
        int16_t y1 = (int16_t)(y + (int16_t)height - 1);

        epd_app_draw_line(x, y, x1, y);
        epd_app_draw_line(x, y1, x1, y1);
        epd_app_draw_line(x, y, x, y1);
        epd_app_draw_line(x1, y, x1, y1);
    }
}

void epd_app_draw_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                           int16_t x2, int16_t y2, uint8_t filled)
{
    int16_t min_x;
    int16_t max_x;
    int16_t min_y;
    int16_t max_y;
    int16_t px;
    int16_t py;

    if (filled == 0u)
    {
        epd_app_draw_line(x0, y0, x1, y1);
        epd_app_draw_line(x1, y1, x2, y2);
        epd_app_draw_line(x2, y2, x0, y0);
        return;
    }

    min_x = x0;
    max_x = x0;
    min_y = y0;
    max_y = y0;
    if (x1 < min_x) min_x = x1;
    if (x1 > max_x) max_x = x1;
    if (x2 < min_x) min_x = x2;
    if (x2 > max_x) max_x = x2;
    if (y1 < min_y) min_y = y1;
    if (y1 > max_y) max_y = y1;
    if (y2 < min_y) min_y = y2;
    if (y2 > max_y) max_y = y2;

    for (py = min_y; py <= max_y; py++)
    {
        for (px = min_x; px <= max_x; px++)
        {
            int32_t d1 = (int32_t)((x1 - x0) * (py - y0) - (y1 - y0) * (px - x0));
            int32_t d2 = (int32_t)((x2 - x1) * (py - y1) - (y2 - y1) * (px - x1));
            int32_t d3 = (int32_t)((x0 - x2) * (py - y2) - (y0 - y2) * (px - x2));
            uint8_t has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
            uint8_t has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);

            if (!(has_neg && has_pos))
            {
                epd_app_draw_point(px, py);
            }
        }
    }
}

void epd_app_draw_ellipse(int16_t x, int16_t y, uint16_t a, uint16_t b,
                          uint8_t filled)
{
    int32_t dy;
    int32_t dx;

    if ((a == 0u) && (b == 0u))
    {
        epd_app_draw_point(x, y);
        return;
    }

    if (a == 0u)
    {
        if (y >= 0)
        {
            epd_app_draw_line(x, (int16_t)(y - b), x, (int16_t)(y + b));
        }
        return;
    }

    if (b == 0u)
    {
        if (x >= 0)
        {
            epd_app_draw_line((int16_t)(x - a), y, (int16_t)(x + a), y);
        }
        return;
    }

    for (dy = -(int32_t)b; dy <= (int32_t)b; dy++)
    {
        dx = 0;
        while (dx < (int32_t)a)
        {
            int64_t nx = (int64_t)dx + 1;
            int64_t lhs = (nx * nx * (int64_t)b * b) +
                          ((int64_t)dy * dy * (int64_t)a * a);
            int64_t rhs = (int64_t)a * a * b * b;

            if (lhs <= rhs)
            {
                dx++;
            }
            else
            {
                break;
            }
        }

        if (filled != 0u)
        {
            int16_t lx = (int16_t)(x - dx);
            if (lx >= 0)
            {
                epd_app_draw_line(lx, (int16_t)(y + dy),
                                  (int16_t)(x + dx), (int16_t)(y + dy));
            }
        }
        else
        {
            epd_app_draw_point((int16_t)(x - dx), (int16_t)(y + dy));
            epd_app_draw_point((int16_t)(x + dx), (int16_t)(y + dy));
        }
    }
}

void epd_app_draw_circle(int16_t x, int16_t y, uint16_t radius, uint8_t filled)
{
    epd_app_draw_ellipse(x, y, radius, radius, filled);
}

void epd_app_draw_arc(int16_t x, int16_t y, uint16_t radius,
                      int16_t start_angle, int16_t end_angle, uint8_t filled)
{
    int16_t angle;
    int16_t prev_x = x;
    int16_t prev_y = y;
    uint8_t first = 1u;

    if (radius == 0u)
    {
        epd_app_draw_point(x, y);
        return;
    }

    if (end_angle < start_angle)
    {
        int16_t t = start_angle;
        start_angle = end_angle;
        end_angle = t;
    }

    for (angle = start_angle; angle <= end_angle; angle++)
    {
        int16_t px = (int16_t)(x + ((int32_t)radius * app_cos_deg(angle)) / 1000);
        int16_t py = (int16_t)(y + ((int32_t)radius * app_sin_deg(angle)) / 1000);

        if (filled != 0u)
        {
            epd_app_draw_line(x, y, px, py);
        }
        else if (first != 0u)
        {
            epd_app_draw_point(px, py);
            first = 0u;
        }
        else
        {
            epd_app_draw_line(prev_x, prev_y, px, py);
        }

        prev_x = px;
        prev_y = py;
    }
}

void epd_app_draw_test_page(void)
{
    uint16_t row;
    epd_app_set_landscape();
    uint16_t col;
    uint16_t x;

    epd_app_clear(EPD_APP_WHITE);

    /* 4-pixel border: makes the panel orientation easy to verify. */
    epd_app_fill_rect(0u, 0u, EPD_WIDTH, 4u, EPD_APP_BLACK);
    epd_app_fill_rect(0u, (uint16_t)(EPD_HEIGHT - 4u),
                      EPD_WIDTH, 4u, EPD_APP_BLACK);
    epd_app_fill_rect(0u, 0u, 4u, EPD_HEIGHT, EPD_APP_BLACK);
    epd_app_fill_rect((uint16_t)(EPD_WIDTH - 4u), 0u,
                      4u, EPD_HEIGHT, EPD_APP_BLACK);

    epd_app_draw_text_centered(18u, "EPD TEST", 2u, EPD_APP_BLACK);
    epd_app_draw_text_centered(44u, "HE0583A51", 4u, EPD_APP_BLACK);
    epd_app_draw_text_centered(86u, "UC8179C", 3u, EPD_APP_BLACK);
    epd_app_draw_text_centered(122u, "CH32V307", 3u, EPD_APP_BLACK);

    /* 1-pixel vertical stripes: verifies every source column is addressed. */
    for (x = 24u; x < 624u; x += 2u)
    {
        epd_app_draw_vline(x, 156u, 12u, EPD_APP_BLACK);
    }

    /* White text on a black banner: verifies both polarities. */
    epd_app_fill_rect(24u, 184u, 600u, 52u, EPD_APP_BLACK);
    epd_app_draw_text_centered(199u, "BSP + APP OK", 3u, EPD_APP_WHITE);

    /* 9 x 4 checkerboard in the lower half of the screen. */
    for (row = 0u; row < 4u; row++)
    {
        for (col = 0u; col < 9u; col++)
        {
            if (((row + col) & 1u) != 0u)
            {
                epd_app_fill_rect((uint16_t)(col * 72u),
                                  (uint16_t)(256u + (row * 45u)),
                                  72u, 45u, EPD_APP_BLACK);
            }
        }
    }

    epd_app_draw_text_centered(450u, "HE0583A51 648X480",
                               2u, EPD_APP_BLACK);
}

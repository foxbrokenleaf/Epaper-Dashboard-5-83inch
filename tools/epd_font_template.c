#include <stddef.h>

/*__FONT_DATA__*/

typedef struct
{
    uint16_t width;
    uint16_t height;
    uint16_t advance;
    uint16_t row_bytes;
    const uint8_t *data;
} font_cell_t;

static void font_draw_cell(uint16_t x, uint16_t y, const font_cell_t *cell,
                           epd_app_color_t color)
{
    uint16_t row;
    uint16_t col;

    if ((cell == 0) || (cell->data == 0))
    {
        return;
    }

    for (row = 0u; row < cell->height; row++)
    {
        for (col = 0u; col < cell->width; col++)
        {
            if ((cell->data[(uint32_t)row * cell->row_bytes + (col >> 3)] &
                 (uint8_t)(0x80u >> (col & 7u))) != 0u)
            {
                epd_app_draw_pixel((uint16_t)(x + col),
                                   (uint16_t)(y + row), color);
            }
        }
    }
}

static uint8_t font_find_large(char ch, const char *chars, uint8_t count,
                               const uint8_t *base, uint16_t cell_bytes,
                               uint16_t width, uint16_t height,
                               uint16_t advance, uint16_t row_bytes,
                               font_cell_t *cell)
{
    uint8_t i;

    for (i = 0u; i < count; i++)
    {
        if (chars[i] == ch)
        {
            cell->width = width;
            cell->height = height;
            cell->advance = advance;
            cell->row_bytes = row_bytes;
            cell->data = base + (uint32_t)i * cell_bytes;
            return 1u;
        }
    }

    return 0u;
}

static uint8_t font_lookup_ascii(char ch, uint8_t scale, font_cell_t *cell)
{
    uint8_t idx;

    if ((ch < 0x20) || (ch > 0x7E))
    {
        return 0u;
    }

    idx = (uint8_t)(ch - 0x20);

    switch (scale)
    {
        case 1u:
            cell->width = 7u; cell->height = 10u; cell->advance = 5u;
            cell->row_bytes = 1u; cell->data = &s_ascii10[idx][0];
            return 1u;
        case 2u:
            cell->width = 12u; cell->height = 20u; cell->advance = 10u;
            cell->row_bytes = 2u; cell->data = &s_ascii20[idx][0];
            return 1u;
        case 3u:
            cell->width = 17u; cell->height = 30u; cell->advance = 15u;
            cell->row_bytes = 3u; cell->data = &s_ascii30[idx][0];
            return 1u;
        case 4u:
            cell->width = 22u; cell->height = 40u; cell->advance = 20u;
            cell->row_bytes = 3u; cell->data = &s_ascii40[idx][0];
            return 1u;
        case 7u:
            return font_find_large(ch, s_ascii56_chars,
                                   (uint8_t)(sizeof(s_ascii56_chars) - 1u),
                                   &s_ascii56[0][0], 224u, 30u, 56u, 28u, 4u,
                                   cell);
        case 8u:
            return font_find_large(ch, s_ascii64_chars,
                                   (uint8_t)(sizeof(s_ascii64_chars) - 1u),
                                   &s_ascii64[0][0], 320u, 34u, 64u, 32u, 5u,
                                   cell);
        case 14u:
            return font_find_large(ch, s_ascii112_chars,
                                   (uint8_t)(sizeof(s_ascii112_chars) - 1u),
                                   &s_ascii112[0][0], 896u, 58u, 112u, 56u, 8u,
                                   cell);
        case 30u:
            return font_find_large(ch, s_ascii200_chars,
                                   (uint8_t)(sizeof(s_ascii200_chars) - 1u),
                                   &s_ascii200[0][0], 2600u, 102u, 200u, 100u,
                                   13u, cell);
        default:
            return 0u;
    }
}

uint16_t epd_ui_font_ascii_char_width(char ch, uint8_t scale)
{
    font_cell_t cell;

    if (font_lookup_ascii(ch, scale, &cell) == 0u)
    {
        return 0u;
    }

    return cell.advance;
}

uint16_t epd_ui_font_ascii_width(const char *text, uint8_t scale)
{
    uint32_t width = 0u;

    if (text == 0)
    {
        return 0u;
    }

    while (*text != '\0')
    {
        width += epd_ui_font_ascii_char_width(*text, scale);
        text++;
    }

    return (uint16_t)width;
}

void epd_ui_font_draw_ascii(uint16_t x, uint16_t y, const char *text,
                            uint8_t scale, epd_app_color_t color)
{
    font_cell_t cell;

    if (text == 0)
    {
        return;
    }

    while (*text != '\0')
    {
        if (font_lookup_ascii(*text, scale, &cell) != 0u)
        {
            font_draw_cell(x, y, &cell, color);
            x = (uint16_t)(x + cell.advance);
        }

        text++;
    }
}

uint16_t epd_ui_font_celsius_width(uint8_t scale)
{
    if (scale == 7u)
    {
        return 56u;
    }
    if (scale == 8u)
    {
        return 64u;
    }
    return 0u;
}

void epd_ui_font_draw_celsius(uint16_t x, uint16_t y, uint8_t scale,
                              epd_app_color_t color)
{
    font_cell_t cell;

    if (scale == 7u)
    {
        cell.width = 56u;
        cell.height = 56u;
        cell.advance = 56u;
        cell.row_bytes = 7u;
        cell.data = s_celsius56;
        font_draw_cell(x, y, &cell, color);
    }
    else if (scale == 8u)
    {
        cell.width = 64u;
        cell.height = 64u;
        cell.advance = 64u;
        cell.row_bytes = 8u;
        cell.data = s_celsius64;
        font_draw_cell(x, y, &cell, color);
    }
}

static const uint8_t *font_find_cn(uint32_t codepoint)
{
    uint16_t lo = 0u;
    uint16_t hi = (uint16_t)(sizeof(s_cn16_cp) / sizeof(s_cn16_cp[0]));

    while (lo < hi)
    {
        uint16_t mid = (uint16_t)((lo + hi) / 2u);

        if (s_cn16_cp[mid] == codepoint)
        {
            return &s_cn16[mid][0];
        }
        else if (s_cn16_cp[mid] < codepoint)
        {
            lo = (uint16_t)(mid + 1u);
        }
        else
        {
            hi = mid;
        }
    }

    return 0;
}

uint8_t epd_ui_font_has_cn(uint32_t codepoint)
{
    return (font_find_cn(codepoint) != 0) ? 1u : 0u;
}

uint16_t epd_ui_font_cn_width(uint32_t codepoint)
{
    (void)codepoint;
    return 16u;
}

void epd_ui_font_draw_cn(uint16_t x, uint16_t y, uint32_t codepoint,
                         epd_app_color_t color)
{
    const uint8_t *data = font_find_cn(codepoint);
    font_cell_t cell;

    if (data == 0)
    {
        return;
    }

    cell.width = 16u;
    cell.height = 16u;
    cell.advance = 16u;
    cell.row_bytes = 2u;
    cell.data = data;
    font_draw_cell(x, y, &cell, color);
}

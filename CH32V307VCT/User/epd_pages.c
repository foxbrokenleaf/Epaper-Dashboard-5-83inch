/*******************************************************************************
 * epd_pages.c - drawing-only dashboard pages
 *
 * Screens:
 *   1. NAS dashboard (five charts + three storage cards)
 *   2. Router dashboard (three charts + status icons + host/IP)
 *   3. Weather (time, weather icon, weather/sensor values)
 *   4. Calendar month (Gregorian + lunar, December 2026 demo)
 *   5. Calendar today (large date and almanac)
 *   6. Timetable (8 periods x 5 days, start/end times)
 *   7. Warehouse (three totals + 11-row stock history)
 *   8. Todo list (12 compact tasks)
 *   9. Image page (460x618 1-bit demo image)
 *
 * All sample values are demos. Replace the arrays/strings with real data
 * later without changing the drawing code.
 ******************************************************************************/
#include "epd_pages.h"
#include "epd_ui.h"
#include "epd_ui_font.h"
#include "epd_demo_image.h"
#include <stdio.h>

#define DEMO_SAMPLES        180u
#define PAGE_HEADER_H       30u

static uint8_t s_nas_cpu[DEMO_SAMPLES];
static uint8_t s_nas_mem[DEMO_SAMPLES];
static uint8_t s_nas_net_up[DEMO_SAMPLES];
static uint8_t s_nas_net_down[DEMO_SAMPLES];
static uint8_t s_nas_disk_read[DEMO_SAMPLES];
static uint8_t s_nas_disk_write[DEMO_SAMPLES];
static uint8_t s_nas_temp_cpu[DEMO_SAMPLES];
static uint8_t s_nas_temp_gpu[DEMO_SAMPLES];

static uint8_t s_router_cpu[DEMO_SAMPLES];
static uint8_t s_router_mem[DEMO_SAMPLES];
static uint8_t s_router_net_up[DEMO_SAMPLES];
static uint8_t s_router_net_down[DEMO_SAMPLES];

/* -------------------------------------------------------------------------- */
/* Small helpers                                                              */
/* -------------------------------------------------------------------------- */

static uint16_t page_ascii_width(const char *text, uint8_t scale)
{
    return epd_app_text_width(text, scale);
}

static void page_ascii_centered(uint16_t x, uint16_t width, uint16_t y,
                                const char *text, uint8_t scale,
                                epd_app_color_t color)
{
    uint16_t text_width = page_ascii_width(text, scale);
    uint16_t draw_x = (text_width >= width) ? x
                                           : (uint16_t)(x + ((width - text_width) / 2u));

    epd_app_draw_text(draw_x, y, text, scale, color);
}

static void page_ascii_right(uint16_t right_x, uint16_t y, const char *text,
                             uint8_t scale, epd_app_color_t color)
{
    uint16_t text_width = page_ascii_width(text, scale);
    uint16_t draw_x = (text_width < right_x) ? (uint16_t)(right_x - text_width) : 0u;

    epd_app_draw_text(draw_x, y, text, scale, color);
}

static void page_ascii_celsius_centered(uint16_t x, uint16_t width, uint16_t y,
                                        const char *prefix, uint8_t scale,
                                        epd_app_color_t color)
{
    uint16_t prefix_w = page_ascii_width(prefix, scale);
    uint16_t total_w = (uint16_t)(prefix_w + epd_ui_font_celsius_width(scale));
    uint16_t draw_x = (total_w >= width) ? x
                                        : (uint16_t)(x + ((width - total_w) / 2u));

    epd_app_draw_text(draw_x, y, prefix, scale, color);
    epd_ui_font_draw_celsius((uint16_t)(draw_x + prefix_w), y, scale, color);
}

static void page_label_value(uint16_t x, uint16_t y, const char *label,
                             const char *value, uint8_t value_scale)
{
    uint16_t label_width = epd_ui_text_width(label);

    uint16_t value_y = y;

    epd_ui_draw_text(x, y, label, EPD_APP_BLACK);

    switch (value_scale)
    {
        case 1u: value_y = (uint16_t)(y + 5u); break;
        case 2u: value_y = (uint16_t)(y - 4u); break;
        case 3u: value_y = (uint16_t)(y - 12u); break;
        case 4u: value_y = (uint16_t)(y - 21u); break;
        case 7u: value_y = (uint16_t)(y - 35u); break;
        case 8u: value_y = (uint16_t)(y - 41u); break;
        default: value_y = (uint16_t)(y - 1u); break;
    }

    epd_app_draw_text((uint16_t)(x + label_width + 8u), value_y,
                      value, value_scale, EPD_APP_BLACK);
}

static void page_ui_centered(uint16_t y, const char *text,
                             epd_app_color_t color)
{
    uint16_t width = epd_ui_text_width(text);
    uint16_t canvas_width = epd_app_canvas_width();
    uint16_t x = (width >= canvas_width) ? 0u
                                          : (uint16_t)((canvas_width - width) / 2u);

    epd_ui_draw_text(x, y, text, color);
}

static void page_ui_centered_in(uint16_t x, uint16_t width, uint16_t y,
                                 const char *text, epd_app_color_t color)
{
    uint16_t text_width = epd_ui_text_width(text);
    uint16_t draw_x = (text_width >= width) ? x
                                           : (uint16_t)(x + ((width - text_width) / 2u));

    epd_ui_draw_text(draw_x, y, text, color);
}

static void page_battery(uint16_t x, uint16_t y, uint8_t percent)
{
    uint16_t fill_w;

    epd_ui_draw_rect(x, y, 24u, 12u, EPD_APP_WHITE);
    fill_w = (uint16_t)((20u * percent) / 100u);
    if (fill_w > 0u)
    {
        epd_app_fill_rect((uint16_t)(x + 2u), (uint16_t)(y + 2u),
                          fill_w, 8u, EPD_APP_WHITE);
    }
    epd_app_fill_rect((uint16_t)(x + 24u), (uint16_t)(y + 3u),
                      2u, 6u, EPD_APP_WHITE);
}

static void page_signal(uint16_t x, uint16_t y)
{
    static const uint8_t heights[4] = {4u, 7u, 10u, 13u};
    uint8_t i;

    for (i = 0u; i < 4u; i++)
    {
        epd_app_fill_rect((uint16_t)(x + (i * 5u)),
                          (uint16_t)(y + 21u - heights[i]),
                          3u, heights[i], EPD_APP_WHITE);
    }
}

static void page_header(const char *title, epd_page_id_t page)
{
    uint16_t width = epd_app_canvas_width();
    uint16_t body_x = (uint16_t)(width - 36u);
    uint16_t signal_x = (uint16_t)(width - 97u);

    epd_app_fill_rect(0u, 0u, width, PAGE_HEADER_H, EPD_APP_BLACK);
    epd_ui_draw_text(10u, 6u, title, EPD_APP_WHITE);

    if (page != EPD_PAGE_WEATHER)
    {
        epd_app_draw_text(200u, 4u, "21:34", 2u, EPD_APP_WHITE);
    }

    page_ascii_right((uint16_t)(body_x - 6u), 10u, "87%", 1u,
                     EPD_APP_WHITE);
    page_battery(body_x, 9u, 87u);
    page_signal(signal_x, 0u);
}

static void page_dotted_rule(uint16_t x0, uint16_t x1, uint16_t y)
{
    uint16_t x;

    for (x = x0; x <= x1; x = (uint16_t)(x + 4u))
    {
        epd_app_draw_pixel(x, y, EPD_APP_BLACK);
    }
}

/* -------------------------------------------------------------------------- */
/* Demo data                                                                  */
/* -------------------------------------------------------------------------- */

static void demo_series(uint8_t *dst, uint8_t base, uint8_t amplitude,
                        uint16_t period, uint16_t phase, uint16_t seed,
                        uint8_t spike)
{
    uint16_t i;
    uint16_t half = (uint16_t)(period / 2u);

    for (i = 0u; i < DEMO_SAMPLES; i++)
    {
        uint16_t p = (uint16_t)((i + phase) % period);
        uint16_t tri = (p < half) ? p : (uint16_t)(period - p);
        int32_t value = (int32_t)base +
                        (((int32_t)tri * (int32_t)amplitude) / (int32_t)half);
        int32_t noise = (int32_t)(((i * 37u + seed * 17u) % 9u)) - 4;

        value += noise;

        if ((spike != 0u) && (((i + seed) % 53u) == 0u))
        {
            value += (int32_t)spike;
        }

        if (value < 0)
        {
            value = 0;
        }
        if (value > 100)
        {
            value = 100;
        }

        dst[i] = (uint8_t)value;
    }
}

void epd_pages_init(void)
{
    demo_series(s_nas_cpu,        25u, 45u, 60u,  0u,  1u,  0u);
    demo_series(s_nas_mem,        40u, 28u, 110u, 20u, 2u,  0u);
    demo_series(s_nas_net_up,     5u,  20u, 30u,  5u,  3u,  10u);
    demo_series(s_nas_net_down,   20u, 50u, 55u,  15u, 4u,  15u);
    demo_series(s_nas_disk_read,  8u,  20u, 70u,  10u, 5u,  8u);
    demo_series(s_nas_disk_write, 12u, 35u, 45u,  25u, 6u,  10u);
    demo_series(s_nas_temp_cpu,   40u, 18u, 100u, 0u,  7u,  0u);
    demo_series(s_nas_temp_gpu,   35u, 16u, 80u,  12u, 8u,  0u);

    demo_series(s_router_cpu,      20u, 30u, 50u, 7u,  9u,  0u);
    demo_series(s_router_mem,      35u, 25u, 90u, 15u, 10u, 0u);
    demo_series(s_router_net_up,   8u,  22u, 35u, 3u,  11u, 10u);
    demo_series(s_router_net_down, 25u, 45u, 60u, 20u, 12u, 15u);
}

/* -------------------------------------------------------------------------- */
/* Chart definitions                                                          */
/* -------------------------------------------------------------------------- */

static const epd_ui_chart_t s_nas_cpu_chart =
{
    .title = "处理器占用 %",
    .series_a = s_nas_cpu,
    .name_a = 0,
    .weight_a = 1u,
    .series_b = 0,
    .name_b = 0,
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

static const epd_ui_chart_t s_nas_mem_chart =
{
    .title = "内存占用 %",
    .series_a = s_nas_mem,
    .name_a = 0,
    .weight_a = 1u,
    .series_b = 0,
    .name_b = 0,
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

static const epd_ui_chart_t s_nas_net_chart =
{
    .title = "网络速率 MB/S",
    .series_a = s_nas_net_up,
    .name_a = "上传",
    .weight_a = 1u,
    .series_b = s_nas_net_down,
    .name_b = "下载",
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

static const epd_ui_chart_t s_nas_disk_chart =
{
    .title = "硬盘读写 MB/S",
    .series_a = s_nas_disk_read,
    .name_a = "读取",
    .weight_a = 1u,
    .series_b = s_nas_disk_write,
    .name_b = "写入",
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

static const epd_ui_chart_t s_nas_temp_chart =
{
    .title = "CPU-GPU 温度 C",
    .series_a = s_nas_temp_gpu,
    .name_a = "GPU",
    .weight_a = 1u,
    .series_b = s_nas_temp_cpu,
    .name_b = "CPU",
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 20u,
    .max_value = 80u,
};

static const epd_ui_chart_t s_router_cpu_chart =
{
    .title = "处理器占用 %",
    .series_a = s_router_cpu,
    .name_a = 0,
    .weight_a = 1u,
    .series_b = 0,
    .name_b = 0,
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

static const epd_ui_chart_t s_router_mem_chart =
{
    .title = "内存占用 %",
    .series_a = s_router_mem,
    .name_a = 0,
    .weight_a = 1u,
    .series_b = 0,
    .name_b = 0,
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

static const epd_ui_chart_t s_router_net_chart =
{
    .title = "网络速率 MB/S",
    .series_a = s_router_net_up,
    .name_a = "上传",
    .weight_a = 1u,
    .series_b = s_router_net_down,
    .name_b = "下载",
    .weight_b = 2u,
    .samples = DEMO_SAMPLES,
    .min_value = 0u,
    .max_value = 100u,
};

/* -------------------------------------------------------------------------- */
/* 1. NAS dashboard                                                           */
/* -------------------------------------------------------------------------- */

static void page_storage_bar(uint16_t x, uint16_t y, uint16_t width,
                             uint16_t height, uint8_t percent)
{
    char pct[8];
    uint16_t fill_w;
    uint16_t label_w;
    uint16_t label_x;

    snprintf(pct, sizeof(pct), "%u%%", (unsigned)percent);
    label_w = page_ascii_width(pct, 2u);

    epd_ui_draw_rect(x, y, width, height, EPD_APP_BLACK);

    fill_w = (uint16_t)((((uint32_t)width - 2u) * percent) / 100u);
    if (fill_w > 0u)
    {
        epd_app_fill_rect((uint16_t)(x + 1u), (uint16_t)(y + 1u),
                          fill_w, (uint16_t)(height - 2u), EPD_APP_BLACK);
    }

    label_x = (uint16_t)(x + ((width - label_w) / 2u));

    if (((uint16_t)(x + 1u + fill_w)) >= ((uint16_t)(label_x + label_w)))
    {
        epd_app_draw_text(label_x, (uint16_t)(y + 2u), pct, 2u,
                          EPD_APP_WHITE);
    }
    else
    {
        epd_app_draw_text(label_x, (uint16_t)(y + 2u), pct, 2u,
                          EPD_APP_BLACK);
    }
}

static void page_storage_card(uint16_t x, uint16_t y, uint16_t width,
                              uint16_t height, const char *title,
                              const char *used_total, const char *free_text,
                              uint8_t percent)
{
    epd_ui_draw_card(x, y, width, height, title);
    epd_ui_draw_text((uint16_t)(x + 6u), (uint16_t)(y + 22u), used_total,
                     EPD_APP_BLACK);
    epd_ui_draw_text_right((uint16_t)(x + width - 6u),
                           (uint16_t)(y + 22u), free_text,
                           EPD_APP_BLACK);
    page_storage_bar((uint16_t)(x + 6u), (uint16_t)(y + 42u),
                     (uint16_t)(width - 12u), 22u, percent);
}

static void page_nas(void)
{
    page_header("NAS 仪表盘", EPD_PAGE_NAS);

    epd_ui_draw_chart(8u, 34u, 228u, 132u, &s_nas_cpu_chart);
    epd_ui_draw_chart(244u, 34u, 228u, 132u, &s_nas_mem_chart);
    epd_ui_draw_chart(8u, 172u, 228u, 132u, &s_nas_net_chart);
    epd_ui_draw_chart(244u, 172u, 228u, 132u, &s_nas_disk_chart);
    epd_ui_draw_chart(8u, 310u, 464u, 116u, &s_nas_temp_chart);

    page_storage_card(8u, 430u, 464u, 68u, "存储空间1",
                      "100GB/1000GB", "900GB", 10u);
    page_storage_card(8u, 502u, 464u, 68u, "存储空间2",
                      "600GB/2000GB", "1400GB", 30u);
    page_storage_card(8u, 574u, 464u, 68u, "存储空间3",
                      "3600GB/4000GB", "400GB", 90u);
}

/* -------------------------------------------------------------------------- */
/* 2. Router dashboard                                                        */
/* -------------------------------------------------------------------------- */

static void page_router_info(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    epd_ui_draw_card(x, y, width, height, 0);

    /* Only the Wi-Fi and network-status icons; no text descriptions. */
    epd_ui_draw_wifi_icon((uint16_t)(x + 84u), (uint16_t)(y + 20u),
                          EPD_APP_BLACK);
    epd_ui_draw_network_icon((uint16_t)(x + 316u), (uint16_t)(y + 20u),
                             EPD_APP_BLACK);
    epd_ui_draw_line((uint16_t)(x + 232u), (uint16_t)(y + 16u),
                     (uint16_t)(x + 232u), (uint16_t)(y + 84u),
                     EPD_APP_BLACK, 1u);

    epd_ui_draw_line((uint16_t)(x + 8u), (uint16_t)(y + 100u),
                     (uint16_t)(x + width - 8u), (uint16_t)(y + 100u),
                     EPD_APP_BLACK, 1u);

    page_label_value((uint16_t)(x + 12u), (uint16_t)(y + 116u),
                     "主机名", "DESKTOP-EOPD", 3u);
    page_label_value((uint16_t)(x + 12u), (uint16_t)(y + 150u),
                     "IP 地址", "192.168.1.23", 3u);
}

static void page_router(void)
{
    page_header("软路由仪表盘", EPD_PAGE_ROUTER);

    epd_ui_draw_chart(8u, 34u, 228u, 200u, &s_router_cpu_chart);
    epd_ui_draw_chart(244u, 34u, 228u, 200u, &s_router_mem_chart);
    epd_ui_draw_chart(8u, 240u, 464u, 200u, &s_router_net_chart);
    page_router_info(8u, 446u, 464u, 196u);
}

/* -------------------------------------------------------------------------- */
/* 3. Weather                                                                 */
/* -------------------------------------------------------------------------- */

static void page_weather(void)
{
    page_header("天气", EPD_PAGE_WEATHER);

    page_ui_centered(50u, "时间", EPD_APP_BLACK);
    page_ascii_centered(0u, 480u, 80u, "21:34", 14u, EPD_APP_BLACK);

    /* Weather icon / thermometer above the two temperatures. */
    epd_ui_draw_card(8u, 210u, 464u, 170u, 0);
    epd_ui_draw_weather_icon(92u, 218u, EPD_APP_BLACK);
    epd_ui_draw_thermometer_icon(324u, 218u, EPD_APP_BLACK);
    page_ui_centered_in(8u, 232u, 290u, "天气温度", EPD_APP_BLACK);
    page_ui_centered_in(240u, 232u, 290u, "温度", EPD_APP_BLACK);
    page_ascii_celsius_centered(8u, 232u, 314u, "23", 8u, EPD_APP_BLACK);
    page_ascii_celsius_centered(240u, 232u, 318u, "24.6", 7u, EPD_APP_BLACK);
    epd_ui_draw_line(240u, 218u, 240u, 372u, EPD_APP_BLACK, 1u);

    /* Humidity icon above the right-hand humidity. */
    epd_ui_draw_card(8u, 388u, 464u, 170u, 0);
    epd_ui_draw_humidity_icon(324u, 396u, EPD_APP_BLACK);
    page_ui_centered_in(8u, 232u, 466u, "天气湿度", EPD_APP_BLACK);
    page_ui_centered_in(240u, 232u, 466u, "湿度", EPD_APP_BLACK);
    page_ascii_centered(8u, 232u, 490u, "58%", 8u, EPD_APP_BLACK);
    page_ascii_centered(240u, 232u, 490u, "46%", 8u, EPD_APP_BLACK);
    epd_ui_draw_line(240u, 396u, 240u, 554u, EPD_APP_BLACK, 1u);
}

/* -------------------------------------------------------------------------- */
/* 4. Calendar month                                                          */
/* -------------------------------------------------------------------------- */

static void calendar_day_cell(uint16_t x, uint16_t y, uint8_t day,
                              uint8_t lunar_month, uint8_t lunar_day)
{
    char day_text[4];
    char lunar_text[8];

    snprintf(day_text, sizeof(day_text), "%u", (unsigned)day);
    snprintf(lunar_text, sizeof(lunar_text), "%u/%02u",
             (unsigned)lunar_month, (unsigned)lunar_day);

    if (day == 26u)
    {
        epd_app_fill_rect(x, y, 66u, 110u, EPD_APP_BLACK);
        epd_app_draw_text((uint16_t)(x + 7u), (uint16_t)(y + 15u),
                          day_text, 3u, EPD_APP_WHITE);
        epd_app_draw_text((uint16_t)(x + 7u), (uint16_t)(y + 86u),
                          lunar_text, 1u, EPD_APP_WHITE);
    }
    else
    {
        epd_app_draw_text((uint16_t)(x + 7u), (uint16_t)(y + 15u),
                          day_text, 3u, EPD_APP_BLACK);
        epd_app_draw_text((uint16_t)(x + 7u), (uint16_t)(y + 86u),
                          lunar_text, 1u, EPD_APP_BLACK);
    }
}

static void page_calendar_month(void)
{
    static const char *week_names[7] = {"一", "二", "三", "四", "五", "六", "日"};
    uint16_t i;
    uint16_t day;

    page_header("日历 月历", EPD_PAGE_CALENDAR_MONTH);

    epd_ui_draw_text(9u, 38u, "2026 年 12 月", EPD_APP_BLACK);

    for (i = 0u; i < 7u; i++)
    {
        uint16_t w = epd_ui_text_width(week_names[i]);
        uint16_t cx = (uint16_t)(9u + (i * 66u) + ((66u - w) / 2u));
        epd_ui_draw_text(cx, 64u, week_names[i], EPD_APP_BLACK);
    }

    /* Full-screen portrait month grid: 7 columns x 5 rows, 66 px x 110 px. */
    for (i = 0u; i <= 7u; i++)
    {
        uint16_t gx = (uint16_t)(9u + (i * 66u));
        epd_ui_draw_line(gx, 88u, gx, 638u, EPD_APP_BLACK, 1u);
    }
    for (i = 0u; i <= 5u; i++)
    {
        uint16_t gy = (uint16_t)(88u + (i * 110u));
        epd_ui_draw_line(9u, gy, 471u, gy, EPD_APP_BLACK, 1u);
    }

    for (day = 1u; day <= 31u; day++)
    {
        uint16_t cell = (uint16_t)((day - 1u) + 1u);   /* Dec 1 2026 is Tuesday */
        uint16_t row = (uint16_t)(cell / 7u);
        uint16_t col = (uint16_t)(cell % 7u);
        uint16_t cx = (uint16_t)(9u + (col * 66u));
        uint16_t cy = (uint16_t)(88u + (row * 110u));
        uint8_t lunar_month;
        uint8_t lunar_day;

        if (day <= 8u)
        {
            lunar_month = 10u;
            lunar_day = (uint8_t)(day + 22u);
        }
        else
        {
            lunar_month = 11u;
            lunar_day = (uint8_t)(day - 8u);
        }

        calendar_day_cell(cx, cy, (uint8_t)day, lunar_month, lunar_day);
    }
}

/* -------------------------------------------------------------------------- */
/* 4b. Calendar today                                                         */
/* -------------------------------------------------------------------------- */

static void page_calendar_today(void)
{
    page_header("日历 今日", EPD_PAGE_CALENDAR_TODAY);

    page_ui_centered(93u, "2026年 12月 (大) 星期六", EPD_APP_BLACK);
    page_ascii_centered(0u, 480u, 121u, "26", 30u, EPD_APP_BLACK);
    page_ui_centered(343u, "十一月十八", EPD_APP_BLACK);
    page_ui_centered(373u, "丙午年 【马年】 庚子月 甲戌日", EPD_APP_BLACK);

    epd_ui_draw_line(60u, 407u, 420u, 407u, EPD_APP_BLACK, 1u);

    page_ui_centered(421u, "节日 无", EPD_APP_BLACK);
    page_ui_centered(459u, "宜 出行 会友 安床", EPD_APP_BLACK);
    page_ui_centered(499u, "忌 动土 开仓", EPD_APP_BLACK);

    epd_ui_draw_line(60u, 523u, 420u, 523u, EPD_APP_BLACK, 1u);
    page_ui_centered_in(0u, 160u, 535u, "今日已过", EPD_APP_BLACK);
    page_ui_centered_in(160u, 160u, 535u, "本月已过", EPD_APP_BLACK);
    page_ui_centered_in(320u, 160u, 535u, "今年已过", EPD_APP_BLACK);
    page_ascii_centered(0u, 160u, 555u, "90%", 3u, EPD_APP_BLACK);
    page_ascii_centered(160u, 160u, 555u, "84%", 3u, EPD_APP_BLACK);
    page_ascii_centered(320u, 160u, 555u, "99%", 3u, EPD_APP_BLACK);
}

/* -------------------------------------------------------------------------- */
/* 5. Timetable                                                               */
/* -------------------------------------------------------------------------- */

static const char *s_timetable[8][5] =
{
    {"数学", "物理", "英语", "编程", "电路"},
    {"英语", "数学", "编程", "体育", "实验"},
    {"物理", "英语", "电路", "数学", ""},
    {"",     "体育", "实验", "物理", "数学"},
    {"编程", "电路", "数学", "英语", "体育"},
    {"体育", "编程", "物理", "电路", "英语"},
    {"电路", "实验", "",     "编程", "物理"},
    {"实验", "",     "体育", "数学", "自习"},
};

static void page_timetable(void)
{
    static const char *day_names[5] = {"周一", "周二", "周三", "周四", "周五"};
    static const char *times[8] =
    {
        "08:00 - 08:45", "08:55 - 09:40", "10:00 - 10:45", "10:55 - 11:40",
        "14:00 - 14:45", "14:55 - 15:40", "16:00 - 16:45", "16:55 - 17:40"
    };
    uint16_t i;
    uint16_t row;
    uint16_t col;

    page_header("课程表 第 17 周", EPD_PAGE_TIMETABLE);

    /* Header row. */
    {
        uint16_t w = epd_ui_text_width("节次");
        epd_ui_draw_text((uint16_t)(8u + ((82u - w) / 2u)), 40u,
                         "节次", EPD_APP_BLACK);
    }
    for (i = 0u; i < 5u; i++)
    {
        uint16_t w = epd_ui_text_width(day_names[i]);
        uint16_t cx = (uint16_t)(90u + (i * 76u) + ((76u - w) / 2u));
        epd_ui_draw_text(cx, 40u, day_names[i], EPD_APP_BLACK);
    }

    /* Grid: 82 px time column + five 76 px day columns. */
    for (i = 0u; i <= 5u; i++)
    {
        uint16_t gx = (uint16_t)(90u + (i * 76u));
        if (i == 0u)
        {
            gx = 90u;
        }
        epd_ui_draw_line(gx, 34u, gx, 638u, EPD_APP_BLACK, 1u);
    }
    epd_ui_draw_line(8u, 34u, 8u, 638u, EPD_APP_BLACK, 1u);

    for (i = 0u; i <= 9u; i++)
    {
        uint16_t gy;
        if (i == 0u)
        {
            gy = 34u;
        }
        else if (i == 1u)
        {
            gy = 62u;
        }
        else
        {
            gy = (uint16_t)(62u + ((i - 1u) * 72u));
        }
        epd_ui_draw_line(8u, gy, 470u, gy, EPD_APP_BLACK, 1u);
    }

    for (row = 0u; row < 8u; row++)
    {
        uint16_t row_y = (uint16_t)(62u + (row * 72u));
        char period[3];

        snprintf(period, sizeof(period), "%u", (unsigned)(row + 1u));
        epd_app_draw_text(16u, (uint16_t)(row_y + 10u), period, 2u,
                          EPD_APP_BLACK);
        epd_app_draw_text(10u, (uint16_t)(row_y + 40u), times[row], 1u,
                          EPD_APP_BLACK);

        for (col = 0u; col < 5u; col++)
        {
            const char *course = s_timetable[row][col];
            uint16_t cell_x = (uint16_t)(90u + (col * 76u));
            uint16_t w;
            uint16_t x;

            if (course[0] == '\0')
            {
                continue;
            }

            w = epd_ui_text_width(course);
            x = (uint16_t)(cell_x + ((76u - w) / 2u));

            if ((row == 2u) && (col == 2u))
            {
                epd_app_fill_rect(cell_x, row_y, 76u, 72u, EPD_APP_BLACK);
                epd_ui_draw_text(x, (uint16_t)(row_y + 28u), course,
                                 EPD_APP_WHITE);
            }
            else
            {
                epd_ui_draw_text(x, (uint16_t)(row_y + 28u), course,
                                 EPD_APP_BLACK);
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* 6. Warehouse                                                               */
/* -------------------------------------------------------------------------- */

static void page_kpi_card(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          const char *title, const char *value)
{
    uint16_t tw = epd_ui_text_width(title);
    uint16_t vw = page_ascii_width(value, 4u);

    epd_ui_draw_rect(x, y, width, height, EPD_APP_BLACK);
    epd_ui_draw_text((uint16_t)(x + ((width - tw) / 2u)),
                     (uint16_t)(y + 8u), title, EPD_APP_BLACK);
    epd_app_draw_text((uint16_t)(x + ((width - vw) / 2u)),
                      (uint16_t)(y + 44u), value, 4u, EPD_APP_BLACK);
}

static void page_warehouse(void)
{
    static const char *row_time[11] =
    {
        "12-26 09:12", "12-26 10:40", "12-25 16:05",
        "12-25 14:22", "12-24 11:18", "12-24 09:03",
        "12-23 15:30", "12-23 10:12", "12-22 17:45",
        "12-22 11:05", "12-21 09:20"
    };
    static const char *row_part[11] =
    {
        "STM32F103C8T6", "R-0603-10K", "CAP-100uF",
        "LED-RED-0805", "ESP32-S3", "USB-C-16P",
        "ESP32-S3", "USB-C-16P", "STM32F103C8T6",
        "R-0603-10K", "CAP-100uF"
    };
    static const char *row_type[11] =
    {
        "入库", "出库", "入库", "出库", "入库", "出库",
        "入库", "出库", "入库", "出库", "入库"
    };
    static const char *row_qty[11] =
    {
        "+120", "-500", "+300", "-80", "+50", "-20",
        "+30", "-40", "+200", "-300", "+500"
    };
    uint16_t row;

    page_header("仓库存储", EPD_PAGE_WAREHOUSE);

    page_kpi_card(8u, 34u, 148u, 96u, "元件总量", "1,248");
    page_kpi_card(164u, 34u, 148u, 96u, "库存元件总量", "9,860");
    page_kpi_card(320u, 34u, 148u, 96u, "低库存元件数量", "17");

    epd_ui_draw_card(8u, 140u, 464u, 502u, "历史库存流水");

    /* Black table header. */
    epd_app_fill_rect(9u, 170u, 462u, 28u, EPD_APP_BLACK);
    epd_ui_draw_text(20u, 176u, "时间", EPD_APP_WHITE);
    epd_ui_draw_text(120u, 176u, "元件", EPD_APP_WHITE);
    epd_ui_draw_text(330u, 176u, "类型", EPD_APP_WHITE);
    epd_ui_draw_text(410u, 176u, "数量", EPD_APP_WHITE);

    for (row = 0u; row < 11u; row++)
    {
        uint16_t row_y = (uint16_t)(198u + (row * 38u));

        epd_app_draw_text(20u, (uint16_t)(row_y + 15u), row_time[row], 1u,
                          EPD_APP_BLACK);
        epd_app_draw_text(120u, (uint16_t)(row_y + 12u), row_part[row], 2u,
                          EPD_APP_BLACK);
        epd_ui_draw_text(330u, (uint16_t)(row_y + 11u), row_type[row],
                         EPD_APP_BLACK);
        epd_app_draw_text(410u, (uint16_t)(row_y + 12u), row_qty[row], 2u,
                          EPD_APP_BLACK);
        page_dotted_rule(20u, 460u, (uint16_t)(row_y + 37u));
    }
}

/* -------------------------------------------------------------------------- */
/* 7. Todo list                                                               */
/* -------------------------------------------------------------------------- */

typedef struct
{
    const char *text;
    const char *due;
    uint8_t done;
} page_todo_t;

static const page_todo_t s_todos[12] =
{
    {"完成墨水屏界面", "12-26", 1u},
    {"整理 NAS 文件", "12-26", 1u},
    {"备份照片到磁带", "12-27", 0u},
    {"采购电子元件", "12-28", 0u},
    {"更新原理图", "12-28", 1u},
    {"提交周报", "12-30", 0u},
    {"预约体检", "12-31", 1u},
    {"阅读驱动手册", "01-05", 0u},
    {"检查驱动板", "01-06", 1u},
    {"整理元件清单", "01-07", 0u},
    {"更新待办清单", "01-08", 0u},
    {"下载驱动手册", "01-09", 0u},
};

static void page_checkbox(uint16_t x, uint16_t y, uint8_t checked)
{
    epd_ui_draw_rect(x, y, 20u, 20u, EPD_APP_BLACK);

    if (checked != 0u)
    {
        epd_app_fill_rect((uint16_t)(x + 1u), (uint16_t)(y + 1u), 18u, 18u,
                          EPD_APP_BLACK);
        epd_ui_draw_line((uint16_t)(x + 5u), (uint16_t)(y + 10u),
                         (uint16_t)(x + 9u), (uint16_t)(y + 14u),
                         EPD_APP_WHITE, 1u);
        epd_ui_draw_line((uint16_t)(x + 9u), (uint16_t)(y + 14u),
                         (uint16_t)(x + 15u), (uint16_t)(y + 5u),
                         EPD_APP_WHITE, 1u);
    }
}

static void page_todo(void)
{
    uint8_t done_count = 0u;
    char progress[12];
    uint16_t i;

    page_header("待办清单", EPD_PAGE_TODO);

    for (i = 0u; i < 12u; i++)
    {
        if (s_todos[i].done != 0u)
        {
            done_count++;
        }
    }

    snprintf(progress, sizeof(progress), "%u / 12", (unsigned)done_count);
    epd_ui_draw_text(12u, 40u, "已完成", EPD_APP_BLACK);
    page_ascii_right(468u, 38u, progress, 3u, EPD_APP_BLACK);
    page_dotted_rule(20u, 460u, 64u);

    for (i = 0u; i < 12u; i++)
    {
        uint16_t row_y = (uint16_t)(70u + (i * 44u));
        uint16_t text_width = epd_ui_text_width(s_todos[i].text);

        page_checkbox(20u, (uint16_t)(row_y + 12u), s_todos[i].done);
        epd_ui_draw_text(52u, (uint16_t)(row_y + 10u), s_todos[i].text,
                         EPD_APP_BLACK);

        if (s_todos[i].done != 0u)
        {
            epd_ui_draw_line(52u, (uint16_t)(row_y + 18u),
                             (uint16_t)(52u + text_width),
                             (uint16_t)(row_y + 18u),
                             EPD_APP_BLACK, 1u);
        }

        page_ascii_right(460u, (uint16_t)(row_y + 12u), s_todos[i].due, 2u,
                         EPD_APP_BLACK);

        page_dotted_rule(20u, 460u, (uint16_t)(row_y + 43u));
    }
}

/* -------------------------------------------------------------------------- */
/* 9. Image page                                                              */
/* -------------------------------------------------------------------------- */

static void page_image(void)
{
    page_header("图像", EPD_PAGE_IMAGE);
    epd_ui_draw_bitmap(10u, 30u, EPD_DEMO_IMAGE_W, EPD_DEMO_IMAGE_H,
                       s_demo_image, EPD_APP_BLACK);
}

/* -------------------------------------------------------------------------- */
/* Page table                                                                 */
/* -------------------------------------------------------------------------- */

typedef void (*page_render_fn_t)(void);

static const page_render_fn_t s_page_renderers[EPD_PAGE_COUNT] =
{
    page_nas,
    page_router,
    page_weather,
    page_calendar_month,
    page_calendar_today,
    page_timetable,
    page_warehouse,
    page_todo,
    page_image,
};

static const char *s_page_names[EPD_PAGE_COUNT] =
{
    "NAS",
    "ROUTER",
    "WEATHER",
    "CAL_MONTH",
    "CAL_TODAY",
    "TIMETABLE",
    "WAREHOUSE",
    "TODO",
    "IMAGE",
};

void epd_pages_render(epd_page_id_t page)
{
    if ((uint8_t)page >= (uint8_t)EPD_PAGE_COUNT)
    {
        return;
    }

    epd_app_set_portrait();

    epd_app_clear(EPD_APP_WHITE);
    s_page_renderers[page]();
}

const char *epd_pages_name(epd_page_id_t page)
{
    if ((uint8_t)page >= (uint8_t)EPD_PAGE_COUNT)
    {
        return "UNKNOWN";
    }

    return s_page_names[page];
}

uint8_t epd_pages_count(void)
{
    return (uint8_t)EPD_PAGE_COUNT;
}

uint8_t epd_pages_is_portrait(epd_page_id_t page)
{
    return ((uint8_t)page < (uint8_t)EPD_PAGE_COUNT) ? 1u : 0u;
}

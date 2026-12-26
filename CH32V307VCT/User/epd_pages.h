/*******************************************************************************
 * epd_pages.h - application screens for the 5.83" e-paper dashboard
 *
 * All screens are drawing-only demos. The charts use 180 static sample points
 * per series; no NAS/router/network code is performed here.
 ******************************************************************************/
#ifndef EPD_PAGES_H
#define EPD_PAGES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    EPD_PAGE_NAS = 0,
    EPD_PAGE_ROUTER,
    EPD_PAGE_WEATHER,
    EPD_PAGE_CALENDAR_MONTH,
    EPD_PAGE_CALENDAR_TODAY,
    EPD_PAGE_TIMETABLE,
    EPD_PAGE_WAREHOUSE,
    EPD_PAGE_TODO,
    EPD_PAGE_IMAGE,
    EPD_PAGE_COUNT
} epd_page_id_t;

/* Generate the built-in demo curves. Call once before rendering. */
void epd_pages_init(void);

/* Draw a page into the application framebuffer. */
void epd_pages_render(epd_page_id_t page);

/* Short ASCII name for serial logs. */
const char *epd_pages_name(epd_page_id_t page);

uint8_t epd_pages_count(void);

/* 1 when the page is drawn on a 480x648 portrait canvas and rotated on output. */
uint8_t epd_pages_is_portrait(epd_page_id_t page);

#ifdef __cplusplus
}
#endif

#endif /* EPD_PAGES_H */

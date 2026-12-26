/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.0.0
* Date               : 2021/06/06
* Description        : HE0583A51 / UC8179C drawing-only dashboard demo.
*********************************************************************************
* Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/*
 * Panel   : 5.83 inch, 648 x 480, HE0583A51 (UC8179C controller)
 * Wiring  : PA0 -> BUSY   PA1 -> CS    PA2 -> DC
 *           PA3 -> RST    PA4 -> SDA   PA5 -> SCK
 * Debug   : USART1 PA9, 115200 8N1
 *
 * The demo cycles through nine drawing-only dashboard pages:
 *   NAS, router, weather, calendar month, calendar today, timetable,
 *   warehouse, todo (portrait).
 */

#include "debug.h"
#include "bsp_epd0583a51.h"
#include "epd_app.h"
#include "epd_pages.h"

#ifndef EPD_PAGE_HOLD_MS
#define EPD_PAGE_HOLD_MS   5000u
#endif

static const char *bsp_status_name(bsp_epd_status_t status)
{
    switch (status)
    {
        case BSP_EPD_OK:
            return "OK";
        case BSP_EPD_BUSY_TIMEOUT:
            return "BUSY_TIMEOUT";
        case BSP_EPD_PARAM_ERROR:
            return "PARAM_ERROR";
        case BSP_EPD_NOT_INITIALIZED:
            return "NOT_INITIALIZED";
        default:
            return "UNKNOWN";
    }
}

static void show_page(epd_page_id_t page)
{
    bsp_epd_status_t status;

    printf("\r\nPage %u/%u: %s\r\n",
           (unsigned)((uint8_t)page + 1u),
           (unsigned)epd_pages_count(),
           epd_pages_name(page));
    printf("  canvas: %s\r\n",
           (epd_pages_is_portrait(page) != 0u) ? "PORTRAIT 480x648"
                                              : "LANDSCAPE 648x480");

    epd_pages_render(page);

    status = bsp_epd_init();
    printf("  init : %s, PON_BUSY_SEEN=%u\r\n",
           bsp_status_name(status),
           (unsigned int)bsp_epd_power_on_busy_seen());
    if (status != BSP_EPD_OK)
    {
        return;
    }

    if (epd_pages_is_portrait(page) != 0u)
    {
        status = bsp_epd_show_full_portrait(epd_app_get_framebuffer());
    }
    else
    {
        status = bsp_epd_show_full(epd_app_get_framebuffer());
    }
    printf("  show : %s, REFRESH_BUSY_SEEN=%u\r\n",
           bsp_status_name(status),
           (unsigned int)bsp_epd_refresh_busy_seen());
    if (status != BSP_EPD_OK)
    {
        return;
    }

    if (bsp_epd_refresh_busy_seen() == 0u)
    {
        printf("  WARNING: BUSY was not seen during refresh. "
               "The fallback delay was used.\r\n");
    }

    status = bsp_epd_sleep();
    printf("  sleep: %s\r\n", bsp_status_name(status));
}

int main(void)
{
    uint8_t page;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(115200);

    printf("\r\nSystemClk:%lu\r\n", (unsigned long)SystemCoreClock);
    printf("ChipID:%08lx\r\n", (unsigned long)DBGMCU_GetCHIPID());
    printf("HE0583A51 / UC8179C drawing-only UI demo\r\n");
    printf("Pages: %u, hold time: %u ms\r\n",
           (unsigned)epd_pages_count(), (unsigned)EPD_PAGE_HOLD_MS);

    epd_pages_init();
    epd_app_clear_screen();
    epd_app_update();

    while (1)
    {
        for (page = 0u; page < epd_pages_count(); page++)
        {
            // show_page((epd_page_id_t)page);

            Delay_Ms(EPD_PAGE_HOLD_MS);
        }
    }
}
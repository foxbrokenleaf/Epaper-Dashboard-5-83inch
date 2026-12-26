# CH32V307 + HE0583A51 5.83 英寸墨水屏仪表盘界面

5.83 英寸、648×480、黑白电子纸，驱动 IC **UC8179C**，MCU 为 CH32V307VCT。
本工程只做**界面绘制**：NAS、软路由、天气、日历月历、日历今日、课程表、仓库、待办、图像共 9 个页面使用静态演示数据，不包含真实的数据采集、网络请求或日历计算。

**所有页面都按 480×648 竖屏绘制**。刷新时 BSP 顺时针旋转 90° 写入 648×480 面板；把设备逆时针旋转 90° 即可正向查看。以下预览都是竖屏逻辑画布方向。

字体使用**宋体（SimSun）**位图：普通文字 16 px，ASCII 主字号为 10/20/30/40 px，大号时间/日期/数值为 56/64/112/200 px。面板是 1-bit 黑白屏，因此最终仍是单色点位，但字形不再是 5×7 像素字。

![九个页面预览](preview/overview.png)

天气页：

![天气页](preview/03_weather.png)

图像页：

![图像页](preview/09_image.png)

## 1. 页面清单

| 页面 | 内容 |
|---|---|
| 1. NAS 仪表盘 | CPU、内存、网络、硬盘、CPU-GPU 温度共 5 张 3 小时/180 点曲线；3 个存储空间卡片 |
| 2. 软路由仪表盘 | CPU、内存、网络 3 张曲线；Wi-Fi 和网络状态图标居中，图标下无文字；主机名、IP |
| 3. 天气 | `时间`、大号时间；天气图标、温度计图标、湿度图标；温度单位为 `℃` |
| 4. 日历月历 | 全屏 7 列 × 5 行月历，每个日期显示公历和农历，今日反白 |
| 5. 日历今日 | 大号日期、农历、干支、节日、宜忌；下方显示今日/本月/今年已过百分比 |
| 6. 课程表 | 8 节 × 周一至周五；每节显示上课时间和下课时间 |
| 7. 仓库存储 | 元件总量、库存元件总量、低库存数量；历史库存流水 11 行紧凑表格 |
| 8. 待办清单 | 12 条紧凑任务；无完成进度条，只保留“已完成 5/12”和任务列表 |
| 9. 图像页 | 显示用户提供的演示图像，460×618 1-bit 位图，占满状态栏以下区域 |

第 10 项“更多待添加”不是单独页面，页面表已经做成可扩展结构，步骤见第 8 节。

### 曲线

- 每张曲线固定 180 个采样点，横轴覆盖 3 小时。
- CPU/内存为单条细实线。
- 网络：上传细实线、下载粗实线。
- 硬盘：读取细实线、写入粗实线。
- 温度：GPU 细实线、CPU 粗实线。
- 已取消虚线，统一为实线和粗实线。
- 窄卡片上的双系列图例自动换到第二行。
- 曲线标题、图例和坐标使用宋体；ASCII 主字号已放大到 20 px，小号坐标使用 10 px。

### 状态栏

- **页面索引“1/8”已经取消**。
- 状态栏左侧是页面标题；除天气页外，中间显示 `21:34`，只显示时分，不显示年月日。
- 右侧是信号强度图标、电池图标和 `87%` 电量。
- 天气页是时间页：状态栏不重复显示时间，页面内的大号时间就是时间显示。
- 电量和信号是静态演示值。

### 天气页

```text
            时间
    [天气图标]   [温度计图标]
      天气温度      温度
        23℃       24.6℃
    [无图标]     [湿度图标]
      天气湿度      湿度
        58%        46%
```

- 左侧天气温度上方是天气图标；右侧温度上方是温度计图标。
- 右侧湿度上方是湿度图标。
- 两个温度都显示 `℃`。
- 温度/湿度数值保持大号宋体。

### 3 个存储空间

NAS 页面底部固定显示 3 个存储空间：

```text
存储空间1
100GB/1000GB                               900GB
进度条（内部有占用率）
```

| 存储空间 | 已用/总量 | 剩余 | 进度条内占用率 |
|---|---|---|---|
| 存储空间1 | 100GB/1000GB | 900GB | 10% |
| 存储空间2 | 600GB/2000GB | 1400GB | 30% |
| 存储空间3 | 3600GB/4000GB | 400GB | **90%** |

百分比不画白色标签底：10%/30% 为黑字白底；90% 进度条内部为黑底，所以 `90%` 三个字符反色为白字，背景保持不变。进度条高度增加到 22 px，以容纳 20 px 的百分比文字。

### 软路由状态

- 只保留两个图标：Wi-Fi 图标、网络状态图标（地球加勾）。
- **OpenClash 已移除**。
- **网络状态的所有文字描述已移除**。
- 图标下方没有任何文字描述。
- 两个图标分别居中放在信息卡左右两半。
- 主机名和 IP 在分隔线下方单独显示。

### 日历今日页

内容整体垂直居中，底部新增今日/本月/今年已过百分比：

```text
2026年 12月 (大) 星期六
26
十一月十八
丙午年 【马年】 庚子月 甲戌日
节日 无
宜 出行 会友 安床
忌 动土 开仓
今日已过 90%   本月已过 84%   今年已过 99%
```

百分比按演示时间 `21:34`、日期 `2026-12-26` 取整计算，仅作为界面示例。

### 课程表

每节显示节次、上课时间和下课时间，例如：

```text
1
08:00 - 08:45
```

### 仓库和待办紧凑化

- 历史库存流水行高 38 px，共 11 行。
- 待办清单行高 44 px，共 12 条任务。

### 图像页

- 演示图像来自用户提供的图片，原图保存在 [demo_image.jpg](tools/demo_image.jpg)。
- 转换脚本：[gen_demo_image.py](tools/gen_demo_image.py)。
- 输出：`CH32V307VCT/User/epd_demo_image.h`，460×618 1-bit，共 35,844 字节。
- 图像使用阈值转换，保留漫画式黑白线条。
- 图像页在状态栏下方从 `(10,30)` 开始显示，左右各留 10 px 边距。

## 2. 型号与控制器

- FPC 正面二维码：`HE0583A51*A847U0FKC402NBHB0Q18`
- FPC 背面丝印：`HINK-E0583A01-A2`、`DEN 2423`
- 本工程按正面二维码中的 **HE0583A51 / HINK-E0583A51** 和最初确认的 **UC8179C** 控制器实现。HINK-E0583A51 规格书标注 `DRIVE IC: UC8179`，同标签 `HE0583A51` 的实测代码也使用 UC8179 的寄存器波形路径。
- 背面 `HINK-E0583A01-A2` 与控制器型号存在冲突：公开资料中 HINK-E0583A01 有 EK79686 版本。若你的模组确认是 EK79686，本工程不适用，需要换用 EK79686 驱动。

## 3. 接线

| CH32V307 | 屏幕信号 | 方向 | 说明 |
|---|---|---|---|
| PA0 | BUSY | 输入 | 低电平表示忙 |
| PA1 | CS | 输出 | 片选，低有效 |
| PA2 | DC | 输出 | 0 = 命令，1 = 数据 |
| PA3 | RST | 输出 | 复位，低有效；低电平保持 2 ms |
| PA4 | SDA | 输出 | SPI MOSI，MSB 在前 |
| PA5 | SCK | 输出 | SPI 时钟，模式 0 |
| PA9 | USART1_TX | 输出 | 调试串口，115200 8N1 |

其他条件：

- 3.3 V 逻辑/IO 电源，GND 共地。
- `BS` 接 GND，选择 4-wire SPI。
- 不用的 `TSCL`/`TSDA` 接 GND。
- 新驱动板需要按 5.83 英寸屏的升压参数设计；电源和 FPC 接触正常后，软件诊断才有意义。

## 4. 代码分层

```text
CH32V307VCT/User/
├── bsp_epd0583a51.c/.h    底层：GPIO、软件 SPI、复位、BUSY、UC8179C 命令
├── epd_app.c/.h           画布：38880 字节帧缓冲、基础图形
├── epd_ui_font.c/.h       宋体多字号位图字库和文本绘制
├── epd_ui.c/.h            控件：中英文混排、卡片、曲线、进度条、图标
├── epd_demo_image.h       图像页 460x618 1-bit 图像数据
├── epd_pages.c/.h         九个页面、演示数据、页面注册表和竖屏标记
└── main.c                 主测试流程：逐页刷新并串口输出诊断
```

竖屏支持：

- 同一个 38,880 字节帧缓冲作为 480×648 竖屏画布。
- `epd_pages_render()` 对所有页面调用 `epd_app_set_portrait()`。
- `epd_pages_is_portrait()` 对所有有效页面返回 1。
- `main.c` 对每个页面调用 `bsp_epd_show_full_portrait()`。
- `bsp_epd_show_full_portrait()` 在发送数据时实时完成 90° 旋转，不增加第二帧缓冲。

## 5. 刷新路径

当前仍使用实测可用的寄存器波形路径：

```text
PSR=0x1F, CCSET=0x02, TSSET=0x6E, PON
→ PTIN/PTL 窗口 → CDI=0xA9,0x07
→ DTM2 写新图像 → DRF → PTOUT
```

- 深刷一次约 2.8 s。
- 当前 `main.c` 每页执行：绘制 → init → 全屏刷新 → 深睡 → 保持 5 s（`EPD_PAGE_HOLD_MS` 可改）。
- 9 页循环显示，适合验收界面；产品化时应替换为真实的数据更新调度。
- 不要改回“OTP 全刷 + DTM1/DTM2”的常规路径。

## 6. 编译、内存和日志

`CH32V307VCT/Ld/Link.ld` 使用：

```text
FLASH 256K
RAM   64K
```

当前 `main.c` 里的 `show_page()` 处于注释状态：

```c
// show_page((epd_page_id_t)page);
```

因此按当前 main 编译时，链接器的 `--gc-sections` 会移除九个页面、宋体字库和图像数据，`.text` 约为 **8.3 KB**（8,252 字节）。恢复 `show_page()` 后，完整九页 Demo 的 `.text` 约为 **109.7 KB**（112,316 字节）。如果应用代码调用了新的 OLED 风格 API，相关函数和 ASCII 字库会按引用进入最终镜像。

完整九页构建（`show_page()` 启用时）：

- `.text`：约 109.7 KB（112,316 字节）
- `.data + .bss`：约 41.2 KB（其中帧缓冲 38,880 字节、演示采样 2,160 字节）
- 栈：2 KB

编译方式：用 MounRiver Studio 打开 `CH32V307VCT` 工程，Clean 后 Build，下载，完全断电再上电或复位。

工程里旧的 `obj` 目录是上一版构建产物，不含最新 UI、宋体字库和图像数据；请重新 Build 后再烧录。

串口 PA9（115200）会循环输出：

```text
SystemClk:96000000
ChipID:30700568
HE0583A51 / UC8179C drawing-only UI demo
Pages: 9, hold time: 5000 ms

Page 1/9: NAS
  canvas: PORTRAIT 480x648
  init : OK, PON_BUSY_SEEN=1
  show : OK, REFRESH_BUSY_SEEN=1
  sleep: OK
```

如果 `REFRESH_BUSY_SEEN=0`，代码会使用 4 s 兜底延时，但应检查 PA0/BUSY 接线。如果新驱动板的 BUSY 是高有效，把 `bsp_epd0583a51.h` 里的 `EPD_BUSY_ACTIVE_LEVEL` 从 `0u` 改为 `1u`。

## 7. 添加新页面

以新增第 10 页为例：

1. 在 `epd_pages.h` 的 `epd_page_id_t` 中，在 `EPD_PAGE_COUNT` 前加入 `EPD_PAGE_XXX`。
2. 在 `epd_pages.c` 中新增一个 `static void page_xxx(void)`，按 480×648 竖屏坐标绘制。
3. 把 `page_xxx` 加到 `s_page_renderers[]`，把短名称加到 `s_page_names[]`。
4. 页面数会自动从 `EPD_PAGE_COUNT` 更新。
5. 如果页面里出现新的汉字，重新生成宋体字库（见下一节）。

页面函数开头可以这样写：

```c
static void page_xxx(void)
{
    page_header("新页面", EPD_PAGE_XXX);

    epd_ui_draw_card(8u, 34u, 464u, 200u, "标题");
    epd_ui_draw_text(20u, 70u, "这里写中文或英文", EPD_APP_BLACK);
}
```

## 8. 宋体字库

`epd_ui_font.c` 是**按当前源码用到的字符生成的子集**，不是完整字库。当前子集约 149 个 16 px 汉字；ASCII 另有 10/20/30/40 px 完整表；大号数值使用 56/64/112/200 px 的精选字符表；`℃` 使用独立的 56/64 px 全角符号表。

字体的生成来源是 Windows 自带的 `simsun.ttc`（宋体）。重新生成：

```text
python tools/gen_ui_font.py --font C:/Windows/Fonts/simsun.ttc
```

脚本扫描 `CH32V307VCT/User` 下所有 `.c/.h` 中的非 ASCII 字符，把用到的汉字渲染成 16 px 位图；ASCII 生成固定字号表。大号 56/64/112/200 px 表只包含当前大号数值用到的字符。

> 注意：`simsun.ttc` 是商业字体。当前 `epd_ui_font.c` 中的字形位图由本机宋体生成，仅适合本地固件界面验证。若要对外分发固件，请先确认字体授权，或改用开源宋体并重新运行上面的命令（`--font` 支持其他 TTF/OTF）。说明见 [SIMSUN_NOTE.txt](tools/SIMSUN_NOTE.txt)。

## 9. 图像页

- 原图：[demo_image.jpg](tools/demo_image.jpg)。
- 转换：[gen_demo_image.py](tools/gen_demo_image.py)。
- 输出：`epd_demo_image.h`。
- 当前图像页使用阈值黑白转换，适合 1-bit 墨水屏；如果换图，替换 `demo_image.jpg` 后重新运行脚本，再 Clean/Build 工程。

## 10. 应用层 OLED 风格 API

`epd_app.h` 现在提供一套与 OLED 库类似的函数。它们默认用**黑色**绘制；需要白色时继续使用原有的 `epd_app_draw_pixel()`、`epd_app_fill_rect()`、`epd_app_draw_text()` 等带颜色参数的接口。

显示控制：

```c
void epd_app_update(void);
void epd_app_update_area(int16_t x, int16_t y, uint16_t width, uint16_t height);
void epd_app_clear_screen(void);
void epd_app_clear_area(int16_t x, int16_t y, uint16_t width, uint16_t height);
void epd_app_reverse(void);
void epd_app_reverse_area(int16_t x, int16_t y, uint16_t width, uint16_t height);
```

文本、数值和图像：

```c
void epd_app_show_char(int16_t x, int16_t y, char chr, uint8_t font_size);
void epd_app_show_string(int16_t x, int16_t y, const char *string, uint8_t font_size);
void epd_app_show_num(int16_t x, int16_t y, uint32_t number, uint8_t length, uint8_t font_size);
void epd_app_show_signed_num(int16_t x, int16_t y, int32_t number, uint8_t length, uint8_t font_size);
void epd_app_show_hex_num(int16_t x, int16_t y, uint32_t number, uint8_t length, uint8_t font_size);
void epd_app_show_bin_num(int16_t x, int16_t y, uint32_t number, uint8_t length, uint8_t font_size);
void epd_app_show_float_num(int16_t x, int16_t y, double number, uint8_t int_length, uint8_t fra_length, uint8_t font_size);
void epd_app_show_image(int16_t x, int16_t y, uint16_t width, uint16_t height, const uint8_t *image);
void epd_app_printf(int16_t x, int16_t y, uint8_t font_size, const char *format, ...);
```

图元：

```c
void epd_app_draw_point(int16_t x, int16_t y);
uint8_t epd_app_get_point(int16_t x, int16_t y);
void epd_app_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void epd_app_draw_dashed_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void epd_app_draw_rectangle(int16_t x, int16_t y, uint16_t width, uint16_t height, uint8_t filled);
void epd_app_draw_triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t filled);
void epd_app_draw_circle(int16_t x, int16_t y, uint16_t radius, uint8_t filled);
void epd_app_draw_ellipse(int16_t x, int16_t y, uint16_t a, uint16_t b, uint8_t filled);
void epd_app_draw_arc(int16_t x, int16_t y, uint16_t radius, int16_t start_angle, int16_t end_angle, uint8_t filled);
```

兼容头 [epd_oled_compat.h](CH32V307VCT/User/epd_oled_compat.h) 可以直接把 `OLED_*` 名字映射到这些函数：

```c
#include "epd_oled_compat.h"

OLED_Init();
OLED_Clear();
OLED_ShowString(8, 8, "Hello", OLED_8X16);
OLED_ShowFloatNum(8, 40, 24.6, 2, 1, OLED_8X16);
OLED_DrawCircle(120, 120, 40, OLED_UNFILLED);
OLED_Update();
```

注意：

- `OLED_8X16` 对应 20 px SimSun ASCII，`OLED_6X8` 对应 10 px SimSun ASCII；原生也可直接使用 `EPD_FONT_SMALL` 等 1..4 的 scale。
- `epd_app_update()` 是完整的墨水屏刷新（初始化 → 全屏刷新 → 深睡），速度远慢于 OLED。
- `epd_app_update_area()` 目前退化为全屏刷新：竖屏输出是边发送边旋转，且工程只有一个帧缓冲，无法保证局部窗口与面板坐标一致。
- `epd_app_show_image()` 的数据是行优先、MSB 在前，bit=1 画黑色。
- `epd_app_get_point()` 返回 1=白、0=黑。
- `epd_app_show_image()`、`epd_app_show_string()` 等高层接口默认画黑色；白色或反白内容请使用底层带颜色参数的接口。
- `epd_app_show_float_num()` 内部用整数格式化，不依赖 newlib-nano 的 `%f` 支持。
- `epd_app_printf()` 使用 `vsnprintf()`；如果工具链的 nano printf 没有启用浮点，请用 `epd_app_show_float_num()` 显示浮点数。
- `OLED_Init` 只清空帧缓冲；第一次 `OLED_Update` 才初始化面板并在刷新后进入深睡。

## 11. 参考

- [HINK-E0583A51 规格书（立创附件）](https://atta.szlcsc.com/upload/public/pdf/source/20241016/F7B4A5482459404971A26A11A3471994.pdf)
- [同标签 HE0583A51 实测 UC8179 驱动](https://github.com/JettZou99/esp32-s3-epd-board)
- [HINK-E0583A01 产品页（EK79686 版本，供型号核对）](http://cn.jictechlcd.cn/product/127)

---

主要文件：

- [bsp_epd0583a51.c](CH32V307VCT/User/bsp_epd0583a51.c) / [bsp_epd0583a51.h](CH32V307VCT/User/bsp_epd0583a51.h)
- [epd_app.c](CH32V307VCT/User/epd_app.c) / [epd_app.h](CH32V307VCT/User/epd_app.h)
- [epd_ui.c](CH32V307VCT/User/epd_ui.c) / [epd_ui.h](CH32V307VCT/User/epd_ui.h)
- [epd_ui_font.c](CH32V307VCT/User/epd_ui_font.c) / [epd_ui_font.h](CH32V307VCT/User/epd_ui_font.h)
- [epd_demo_image.h](CH32V307VCT/User/epd_demo_image.h)
- [epd_pages.c](CH32V307VCT/User/epd_pages.c) / [epd_pages.h](CH32V307VCT/User/epd_pages.h)
- [main.c](CH32V307VCT/User/main.c)
- [epd_oled_compat.h](CH32V307VCT/User/epd_oled_compat.h)
- [Link.ld](CH32V307VCT/Ld/Link.ld)
- [gen_ui_font.py](tools/gen_ui_font.py)
- [gen_demo_image.py](tools/gen_demo_image.py)
- [demo_image.jpg](tools/demo_image.jpg)
- [epd_font_template.c](tools/epd_font_template.c)
- [SIMSUN_NOTE.txt](tools/SIMSUN_NOTE.txt)
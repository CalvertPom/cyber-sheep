#pragma once
#include <Arduino.h>

// ============================================================
// 引脚定义 —— 与你已跑通 Pocket Reef V30 的现有接线完全一致
// 换固件无需重插 8 根杜邦线（Pocket Reef 官方教程接线）
// ============================================================
#define TFT_SCLK   12
#define TFT_MOSI   11
#define TFT_DC      9
#define TFT_RST     8
#define TFT_CS     10      // 硬件片选 GPIO10
#define TFT_BL     -1      // 背光已接 3V3 常亮，不由 GPIO 控制
#define PIN_BOOT    0      // BOOT 键：短按(<1.2s)喂食三只 / 长按(>=1.2s)切换天气

// 互动动画参数
#define JOY_RUN_MS   2200L  // 撸羊后开心跑一圈的时长（毫秒）
#define MAX_CARROTS  8      // 喂食时最多同时存在的胡萝卜数
#define BLEAT_MS     280L   // 吃完胡萝卜后每声「咩」的时长（毫秒）
#define BLEAT_MIN    2      // 吃完兴奋最少连叫几声
#define BLEAT_MAX    3      // 吃完兴奋最多连叫几声

#define TFT_W      240
#define TFT_H      240

// 屏幕方向：与已实机验证的 Pocket Reef V30 一致（0 = 裸屏正向）
// 装上 30mm 分光棱镜后如发现上下颠倒，再改成 2 或调整棱镜朝向
#define TFT_ROTATION 0

// SPI 速率与固定帧率：帧缓冲方案下 30MHz 一次整屏推送约 31ms，稳定 25 FPS
// 若换长杜邦线后出现花屏，把 TFT_SPI_SPEED 降到 20000000 或 10000000
#define TFT_SPI_SPEED 30000000
#define FRAME_MS      40

// ============================================================
// 三只羊：纵深错位排布（y 越小越远、scale 越小），制造层次感
// ============================================================
#define SHEEP_COUNT 3
static const int   SHEEP_Y[SHEEP_COUNT]     = { 142, 158, 176 };
static const float SHEEP_SCALE[SHEEP_COUNT] = { 0.76f, 0.95f, 1.06f };
static const float SHEEP_MINX[SHEEP_COUNT]  = { 52, 42, 38 };
static const float SHEEP_MAXX[SHEEP_COUNT]  = { 188, 198, 202 };

// ============================================================
// 时间系统 —— 一年 = 4 天，每天 = 一个季度
// ============================================================
#define SECONDS_PER_DAY   86400L
#define DAYS_PER_QUARTER  1
#define DAYS_PER_YEAR     4
#define TIME_SCALE 1        // 调试倍速：1440≈4分钟走完四季，720≈8分钟；正式玩改回 1

// 天气自动切换间隔（毫秒），手动点网页「换天气」可立即切换
#define WEATHER_MIN_MS  18000
#define WEATHER_MAX_MS  32000

// ============================================================
// 状态衰减速率（每秒）
// ============================================================
#define HUNGER_DECAY   0.06f
#define HAPPY_DECAY    0.04f
#define CLEAN_DECAY    0.02f
#define POOP_INTERVAL  3600L
#define MAX_POOP       4
#define WOOL_GROW_RATE 0.8f

// ============================================================
// WiFi 热点
// ============================================================
#define AP_SSID "CyberSheep"

// ============================================================
// 存档状态结构（三只羊各自独立属性）
// ============================================================
#define STATE_MAGIC 0x53484533   // "SHE3"，与单羊版区分

struct SheepState {
  float x;
  float targetX;
  int   dir;           // 1 朝右 / -1 朝左
  int   woolLevel;     // 0-3：羔毛 / 薄 / 厚 / 长
  float woolGrowth;    // 当前档内生长进度 0-100
  float hunger;        // 0-100，低了趴着但不会死
  float happiness;     // 0-100
};

struct State {
  uint32_t magic;
  int64_t  lastEpoch;
  int64_t  birthEpoch;
  float    cleanliness;
  int      poopCount;
  float    poopX[MAX_POOP];
  int64_t  lastPoopEpoch;
  uint32_t taps;
  SheepState sheep[SHEEP_COUNT];
};

// 颜色 —— 黑底棱镜成像 + 黑皮白毛（黑脸黑腿、白毛白心臀斑）
#define C_SKY      0x0000   // 纯黑背景
#define C_GRASS    0x458B   // 青草绿（撒草粒子）
#define C_GRASS_D  0x2BE6   // 深青草线
#define C_SHADOW   0x18E3   // 深灰地面阴影
#define C_SKIN     0x2104   // 炭黑皮肤（黑底上仍能看出轮廓）
#define C_SKIN_H   0x39C7   // 深灰高光，给黑皮勾边
#define C_BODY     C_SKIN   // 兼容旧名
#define C_WOOL     0xFFF8   // 白毛
#define C_WOOL_S   0xC618   // 羊毛阴影灰白
#define C_EYE      0x0000
#define C_EYE_W    0xFFFF   // 眼白（黑脸上靠眼白显眼睛）
#define C_PINK     0xFE19   // 粉鼻
#define C_POOP     0x8C51
#define C_HEART    0xFFFF   // 白心形臀斑

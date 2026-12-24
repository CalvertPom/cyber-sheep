#pragma once
#include <math.h>
#include <Adafruit_GFX.h>
#include "canvas.h"

extern FrameCanvas g;

// ---------- 天气代码 ----------
enum WeatherCode { W_SUN = 0, W_CLOUD, W_RAIN, W_STORM, W_SNOW, W_LEAVES };

// 直写 RGB(0-255) 转 RGB565，颜色直观可调
constexpr uint16_t C565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

inline const char* seasonShort(int q) {
  static const char* s[4] = {"SP", "SU", "AU", "WI"};
  return s[q & 3];
}
inline const char* weatherShort(int w) {
  static const char* s[6] = {"SUN", "CLD", "RAIN", "STORM", "SNOW", "LEAF"};
  return s[w % 6];
}
inline const char* seasonCN(int q) {
  static const char* s[4] = {"春", "夏", "秋", "冬"};
  return s[q & 3];
}
inline const char* weatherCN(int w) {
  static const char* s[6] = {"晴", "多云", "小雨", "雷雨", "下雪", "落叶"};
  return s[w % 6];
}

// 雷雨闪电：每 4.3 秒闪一次，亮 140ms
inline bool isFlash(int w, uint32_t ms) {
  return w == W_STORM && (ms % 4300) < 140;
}

// ---------- 基础图形 ----------
inline void heart(int x, int y, int r, uint16_t c) {
  if (r < 2) r = 2;
  g.fillCircle(x - r / 2, y - r / 3, r / 2, c);
  g.fillCircle(x + r / 2, y - r / 3, r / 2, c);
  g.fillTriangle(x - r, y, x + r, y, x, y + r, c);
}

inline void grassBlade(int x, int baseY, int h, uint16_t c) {
  g.drawLine(x, baseY, x - 2, baseY - h, c);
  g.drawLine(x, baseY, x + 2, baseY - h + 3, c);
}

inline void drawCloud(int cx, int cy, int s, uint16_t c) {
  g.fillEllipse(cx, cy, (int)(26 * s), (int)(9 * s), c);
  g.fillCircle(cx - (int)(15 * s), cy + (int)(3 * s), (int)(10 * s), c);
  g.fillCircle(cx + (int)(13 * s), cy + (int)(2 * s), (int)(11 * s), c);
  g.fillCircle(cx - (int)(2 * s), cy - (int)(5 * s), (int)(11 * s), c);
}

// ---------- 天空 + 太阳/月亮 + 云 + 闪电 ----------
inline void drawSky(int q, int w, uint32_t ms) {
  bool flash = isFlash(w, ms);
  g.fillScreen(flash ? C565(46, 62, 98) : C_SKY);

  // 晴天：暖阳（冬夜为冷白月）
  if (w == W_SUN) {
    uint16_t orb = (q == 3) ? C565(215, 228, 250)
                 : (q == 2) ? C565(250, 170, 80)
                            : C565(250, 224, 130);
    int ox = 206, oy = 28;
    g.fillCircle(ox, oy, 8, orb);
    if (q != 3) {
      for (int a = 0; a < 8; a++) {
        float ang = a * PI / 4.0f;
        g.drawLine(ox + (int)(cos(ang) * 11), oy + (int)(sin(ang) * 11),
                     ox + (int)(cos(ang) * 15), oy + (int)(sin(ang) * 15), orb);
      }
    } else {
      g.fillCircle(ox + 4, oy - 3, 7, C_SKY);   // 月牙缺口
    }
  } else {
    // 云层缓慢飘移
    uint16_t cc = flash ? C565(190, 205, 232)
                : (w == W_RAIN || w == W_STORM) ? C565(48, 55, 70)
                                                : C565(40, 46, 58);
    int drift = (int)((ms / 180) % 320);
    drawCloud(10 + drift, 26, 1.05f, cc);
    drawCloud(130 + drift / 2, 36, 0.80f, cc);
    if (w == W_STORM || w == W_RAIN) {
      drawCloud(65 + drift / 3, 18, 0.85f, cc);
    }
  }

  // 闪电折线（雷雨瞬间）
  if (flash) {
    uint16_t lc = C565(238, 246, 255);
    g.drawLine(170, 44, 158, 70, lc);
    g.drawLine(171, 44, 159, 70, lc);
    g.drawLine(158, 70, 174, 70, lc);
    g.drawLine(159, 71, 175, 71, lc);
    g.drawLine(174, 70, 162, 102, lc);
    g.drawLine(175, 71, 163, 102, lc);
    g.drawLine(162, 102, 152, 96, lc);
  }
}

// ---------- 背景：季节地面 + 草 + 冬雪点缀 ----------
inline void drawBackground(int q, int w, uint32_t ms) {
  drawSky(q, w, ms);

  uint16_t gc, gl, gLine;
  switch (q & 3) {
    case 0: gc = C565(72, 178, 88);  gl = C565(42, 126, 52);  gLine = C565(135, 228, 140); break; // 春：嫩青草
    case 1: gc = C565(52, 162, 66);  gl = C565(28, 112, 40);  gLine = C565(108, 218, 112); break; // 夏：鲜青草
    case 2: gc = C565(138, 158, 58); gl = C565(110, 118, 36); gLine = C565(205, 210, 92);  break; // 秋：泛黄青草
    default: gc = C565(158, 188, 178); gl = C565(112, 138, 132); gLine = C565(220, 236, 230); break; // 冬：覆雪草地
  }
  g.fillRect(0, 160, TFT_W, TFT_H - 160, gc);
  g.drawLine(0, 159, TFT_W - 1, 159, gLine);
  for (int i = 0; i < 12; i++) {
    int gx = 10 + i * 20 + (i % 3) * 4;
    grassBlade(gx, 224, 16 + (i * 7) % 14, gl);
  }

  // 冬季地面薄雪（点状分布，不铺亮整边，保住棱镜黑底悬浮感）
  if ((q & 3) == 3) {
    uint16_t snow = C565(238, 246, 252);
    for (int i = 0; i < 9; i++) {
      int sx = 12 + i * 26 + (i % 2) * 7;
      g.fillRect(sx, 160 + (i % 3) * 4, 10, 2, snow);
    }
  }
}

// ---------- 四季树（立在羊群中间，先于羊绘制） ----------
inline void drawTree(int q, uint32_t ms) {
  int tx = 120, gy = 162;
  int sway = (int)(sin(ms / 900.0f) * 2.0f);
  uint16_t bark = C565(78, 48, 30);
  uint16_t barkH = C565(120, 78, 48);

  g.fillEllipse(tx, gy + 2, 22, 4, C_SHADOW);
  g.fillRect(tx - 5, gy - 48, 10, 48, bark);
  g.fillRect(tx - 3, gy - 48, 3, 48, barkH);
  g.drawLine(tx, gy - 34, tx - 20, gy - 56, bark);
  g.drawLine(tx, gy - 36, tx + 20, gy - 58, bark);
  g.drawLine(tx, gy - 44, tx - 10 + sway, gy - 70, bark);
  g.drawLine(tx, gy - 44, tx + 12 + sway, gy - 72, bark);
  g.drawLine(tx, gy - 40, tx + sway, gy - 76, bark);

  q &= 3;
  if (q == 3) {
    // 冬：光枝 + 枝头积雪
    uint16_t snow = C565(225, 236, 248);
    g.fillEllipse(tx - 20, gy - 57, 7, 3, snow);
    g.fillEllipse(tx + 20, gy - 59, 7, 3, snow);
    g.fillEllipse(tx + sway, gy - 77, 8, 4, snow);
    g.fillEllipse(tx - 10 + sway, gy - 71, 6, 3, snow);
    g.fillEllipse(tx + 12 + sway, gy - 73, 6, 3, snow);
    g.fillRect(tx - 5, gy - 49, 10, 3, snow);
    return;
  }

  // 春夏秋：五团树冠，颜色随季节变化
  static const int crown[5][3] = {
    {-22, -64, 17}, {0, -78, 21}, {22, -64, 17}, {-12, -52, 15}, {14, -52, 15}
  };
  uint16_t leafMain, leafShade, leafAlt;
  if (q == 0) {          // 春：嫩绿
    leafMain = C565(75, 155, 82);  leafShade = C565(42, 100, 52); leafAlt = C565(105, 180, 95);
  } else if (q == 1) {   // 夏：浓绿
    leafMain = C565(38, 125, 58);  leafShade = C565(22, 78, 38);  leafAlt = C565(55, 150, 70);
  } else {               // 秋：橙黄红
    leafMain = C565(220, 120, 40); leafShade = C565(160, 55, 28); leafAlt = C565(235, 185, 60);
  }
  for (int i = 0; i < 5; i++) {
    int cx = tx + crown[i][0] + (i > 0 ? sway : 0);
    int cy = gy + crown[i][1];
    int r = crown[i][2];
    uint16_t col = (q == 2 && (i == 1 || i == 4)) ? leafAlt : leafMain;
    g.fillCircle(cx, cy + 2, r, leafShade);
    g.fillCircle(cx, cy, r, col);
  }

  // 春：粉白花点
  if (q == 0) {
    uint16_t blossom = C565(255, 165, 200);
    static const int fl[7][2] = {{-26,-68},{-8,-84},{8,-74},{24,-62},{-14,-54},{16,-50},{0,-62}};
    for (int i = 0; i < 7; i++) {
      g.fillCircle(tx + fl[i][0] + sway, gy + fl[i][1], 2, blossom);
    }
  }
}

// ---------- 前景天气：雨 / 雪 / 落叶（画在羊前面） ----------
inline void drawWeatherFront(int w, uint32_t ms) {
  if (w == W_RAIN || w == W_STORM) {
    uint16_t rc = C565(135, 180, 225);
    for (int i = 0; i < 24; i++) {
      int x = (i * 37 + 11) % 236 + 2;
      int y = (int)(ms * 0.32f + i * 43) % 160 + 34;
      g.drawLine(x, y, x - 3, y + 10, rc);
    }
  } else if (w == W_SNOW) {
    uint16_t sc = C565(228, 240, 255);
    for (int i = 0; i < 30; i++) {
      int x = (i * 43 + 9) % 230 + 5 + (int)(sin(ms / 650.0f + i * 1.3f) * 6);
      x = constrain(x, 2, 237);
      int y = (int)(ms * 0.07f + i * 47) % 220;
      g.fillCircle(x, y, (i % 4 == 0) ? 2 : 1, sc);
    }
  } else if (w == W_LEAVES) {
    for (int i = 0; i < 10; i++) {
      int x = (i * 47 + 30 + (int)(sin(ms / 600.0f + i * 1.9f) * 16)) % 230;
      int y = (int)(ms * 0.055f + i * 59) % 175 + 25;
      uint16_t lc = (i % 2) ? C565(225, 120, 40) : C565(235, 185, 60);
      g.fillEllipse(x, y, 3, 2, lc);
    }
  }
}

// ---------- 便便：棕黄色一圈圈盘绕，刚生成时落下 ----------
inline void drawPoop(int x, int y, uint32_t age) {
  int py = y;
  if (age < 300) {
    float t = age / 300.0f;
    py = y - (int)((1.0f - t) * (1.0f - t) * 26);
  }
  uint16_t dark = C565(120, 78, 30);
  uint16_t main = C565(176, 126, 52);   // 棕黄
  uint16_t lite = C565(218, 172, 88);   // 浅棕黄高光
  g.fillEllipse(x, py + 3, 12, 4, dark);   // 接地影
  g.fillEllipse(x, py + 1, 11, 5, main);   // 外圈
  g.fillEllipse(x, py,      8, 4, dark);   // 圈间深色分隔
  g.fillEllipse(x, py - 1,  6, 3, main);   // 中圈
  g.fillEllipse(x, py - 2,  3, 2, lite);   // 中心尖
  for (int a = 0; a < 360; a += 24) {      // 盘绕纹理点
    float rad = a * PI / 180.0f;
    g.drawPixel(x + (int)(cos(rad) * 9.5f), py + 1 + (int)(sin(rad) * 4.0f), lite);
    g.drawPixel(x + (int)(cos(rad) * 5.5f), py - 1 + (int)(sin(rad) * 2.4f), lite);
  }
}

// ---------- 喂食胡萝卜：从空中落下，羊跑过来吃掉 ----------
struct Carrot { float x, y, vy; int life; bool landed; };
extern Carrot carrots[MAX_CARROTS];

inline void spawnCarrots() {
  int want = 4 + random(0, 2);
  int n = 0;
  for (int i = 0; i < MAX_CARROTS && n < want; i++) {
    if (carrots[i].life <= 0) {
      carrots[i].x = random(45, 195);
      carrots[i].y = random(-36, 8);
      carrots[i].vy = 45 + random(0, 30);
      carrots[i].life = 180;   // 落地后约 6 秒，超时消失
      carrots[i].landed = false;
      n++;
    }
  }
}

inline void drawCarrot(int x, int y) {
  uint16_t orange = C565(246, 134, 42);
  uint16_t shade  = C565(205, 96, 26);
  uint16_t leaf   = C565(74, 178, 76);
  g.fillTriangle(x - 4, y - 5, x + 4, y - 5, x, y + 8, orange);
  g.fillTriangle(x, y - 5, x + 4, y - 5, x, y + 8, shade);
  g.drawLine(x, y - 5, x - 3, y - 12, leaf);
  g.drawLine(x, y - 5, x + 1, y - 13, leaf);
  g.drawLine(x, y - 5, x + 4, y - 11, leaf);
}

inline void updateAndDrawCarrots() {
  for (int i = 0; i < MAX_CARROTS; i++) {
    Carrot& c = carrots[i];
    if (c.life <= 0) continue;
    if (!c.landed) {
      c.vy += 0.35f;
      c.y += c.vy;
      float groundY = 206 + (i % 3) * 6;
      if (c.y >= groundY) { c.y = groundY; c.landed = true; }
    } else {
      c.life--;
    }
    drawCarrot((int)c.x, (int)c.y);
  }
}

// ---------- 黑皮白毛羊 ----------
// squash: -1..1 形变，>0 压扁变宽，<0 拉长变高（Q弹核心）
// expr:   0 普通 / 1 眯眼享受 / 2 呆萌大眼
// scale:  纵深缩放，远小近大
inline void drawSheep(int cx, int cy, int dir, int woolLevel,
                      float squash, int expr, float scale, float hop = 0) {
  float wScale = (1.0f + squash * 0.18f) * scale;
  float hScale = (1.0f - squash * 0.14f) * scale;
  int bw = (int)(42 * wScale);   // 身体半宽
  int bh = (int)(22 * hScale);   // 身体半高

  // 地面阴影留在地面，跳起时缩小，增强弹跳感
  int shW = (int)(bw * (1.0f - hop / 90.0f));
  if (shW < 6) shW = 6;
  g.fillEllipse(cx, cy + (int)(30 * scale), shW, (int)(6 * scale), C_SHADOW);
  cy -= (int)hop;   // 身体整体上移

  // 四条黑腿（走路时略微摆动，深灰勾边以便在黑底上辨认）
  int legSwing = (dir > 0) ? 3 : -3;
  int legW = max(3, (int)(6 * scale));
  int legH = (int)(17 * scale);
  int legY = cy + bh - 2;
  g.fillRect(cx - bw + (int)(6 * scale), legY, legW, legH, C_SKIN_H);
  g.fillRect(cx - bw + (int)(16 * scale) + legSwing, legY, legW, legH, C_SKIN);
  g.fillRect(cx + bw - (int)(22 * scale) - legSwing, legY, legW, legH, C_SKIN_H);
  g.fillRect(cx + bw - (int)(12 * scale), legY, legW, legH, C_SKIN);

  // 黑色身体（先画略大的高光边，再画炭黑内层，形成黑皮轮廓）
  g.fillEllipse(cx, cy, bw + 1, bh + 1, C_SKIN_H);
  g.fillEllipse(cx, cy, bw, bh, C_SKIN);

  // 白毛覆盖层：四档只变长度——毛球半径递增 + 下垂量递增
  int woolR = (int)((8 + woolLevel * 3) * scale);
  int drop  = (int)(woolLevel * 2 * scale);
  if (woolR < 4) woolR = 4;
  for (int i = -2; i <= 2; i++) {
    int wx = cx + (int)(i * (bw / 2));
    int wy = cy - bh + (int)(4 * scale) + (i % 2) * (int)(3 * scale);
    g.fillCircle(wx, wy + woolR - 3 + drop, woolR - 3, C_WOOL_S); // 毛根阴影
    g.fillCircle(wx, wy, woolR, C_WOOL);                          // 白毛主体
  }
  // 屁股上的羊毛也随档位变长
  int bumX = cx - dir * (bw - 2);
  g.fillCircle(bumX, cy - (int)(6 * scale), woolR, C_WOOL);

  // 黑头（朝 dir 方向），头顶一撮白毛
  int hx = cx + dir * (bw - 2);
  int hy = cy - (int)(12 * scale);
  int hrx = max(7, (int)(14 * scale));
  int hry = max(6, (int)(12 * scale));
  g.fillEllipse(hx, hy, hrx + 1, hry + 1, C_SKIN_H);
  g.fillEllipse(hx, hy, hrx, hry, C_SKIN);
  g.fillCircle(hx - dir * (int)(3 * scale), hy - hry + 2, max(3, (int)(6 * scale)), C_WOOL);
  // 黑耳朵
  g.fillEllipse(hx - dir * (int)(9 * scale), hy - (int)(8 * scale),
                  max(3, (int)(5 * scale)), max(2, (int)(3 * scale)), C_SKIN_H);

  // 眼睛：黑脸上用眼白显形
  int ex = hx + dir * (int)(4 * scale);
  int ey = hy - (int)(2 * scale);
  if (expr == 1) {           // 眯眼享受：白色弯眼
    g.drawLine(ex - 3, ey, ex + 3, ey, C_EYE_W);
  } else if (expr == 2) {    // 呆萌大眼：大白眼 + 黑瞳 + 高光
    g.fillCircle(ex, ey, max(3, (int)(4 * scale)), C_EYE_W);
    g.fillCircle(ex + dir, ey, max(1, (int)(2 * scale)), C_EYE);
    g.fillCircle(ex + dir + 1, ey - 1, 1, C_HEART);
  } else {                   // 普通：小白眼 + 黑瞳
    g.fillCircle(ex, ey, max(2, (int)(3 * scale)), C_EYE_W);
    g.fillCircle(ex + dir, ey, 1, C_EYE);
  }
  // 粉鼻（黑脸上很醒目）
  g.fillCircle(hx + dir * (int)(12 * scale), hy + (int)(2 * scale),
                 max(2, (int)(3 * scale)), C_PINK);

  // 白毛尾巴
  g.fillCircle(bumX - dir * (int)(2 * scale), cy - (int)(10 * scale),
                 max(3, (int)(4 * scale)), C_WOOL);

  // 白心形臀斑（黑屁股上更清楚，Q弹时跟着形变）
  int pr = (int)(6 * wScale);
  heart(bumX - dir * (int)(3 * scale), cy + (int)(2 * scale), pr, C_HEART);
}

// ---------- 吃完胡萝卜：兴奋连叫「咩~」（气泡 + 声波 + 音符） ----------
inline void bleatArc(int mx, int my, int dir, int r, uint16_t c) {
  for (int a = -48; a <= 48; a += 12) {
    float rad = a * PI / 180.0f;
    int px = mx + dir * (int)(cos(rad) * r);
    int py = my + (int)(sin(rad) * r);
    g.fillCircle(px, py, 1, c);
  }
}

inline void drawNote(int x, int y, uint16_t c) {
  g.fillEllipse(x, y, 3, 2, c);
  g.drawLine(x + 2, y, x + 2, y - 8, c);
  g.drawLine(x + 2, y - 8, x + 6, y - 6, c);
  g.drawLine(x + 2, y - 7, x + 6, y - 5, c);
}

inline void drawBleat(int cx, int cy, int dir, float scale, float hop, uint32_t phaseMs) {
  float bt = (phaseMs % BLEAT_MS) / (float)BLEAT_MS;   // 当前这一声的进度 0..1
  uint16_t warm = C565(255, 232, 128);
  uint16_t white = C_WOOL;

  // 嘴边两圈向外扩散的声波
  int mx = cx + dir * (int)(52 * scale);
  int my = cy - (int)(10 * scale) - (int)hop;
  int r0 = 7 + (int)(bt * 7);
  bleatArc(mx, my, dir, r0, warm);
  bleatArc(mx, my, dir, r0 + 6, white);

  // 头顶「BAA~」气泡，随每声起伏
  int bx = constrain(cx + dir * (int)(28 * scale) - 15, 8, 206);
  int by = constrain(cy - (int)(56 * scale) - (int)hop - (int)(sin(bt * PI) * 2), 14, 145);
  g.fillRect(bx - 1, by - 1, 32, 15, C_SKY);
  g.fillRect(bx, by, 30, 13, white);
  int tx = bx + (dir > 0 ? 5 : 25);
  g.fillTriangle(tx - 4, by + 13, tx + 4, by + 13, tx, by + 19, white);
  g.setTextColor(C_EYE);
  g.setTextSize(1);
  g.setCursor(bx + 4, by + 3);
  g.print("BAA~");
  drawNote(bx + (dir > 0 ? 34 : -7), by - 6 + (int)(sin(bt * PI) * 3), warm);
}

// ---------- 粒子：飘絮 / 绒毛 ----------
struct Particle { float x, y, vx, vy; int life; uint16_t c; };
#define MAX_PARTICLES 32
extern Particle particles[MAX_PARTICLES];

inline void spawnParticles(int x, int y, uint16_t c, int n) {
  int spawned = 0;
  for (int i = 0; i < MAX_PARTICLES && spawned < n; i++) {
    if (particles[i].life <= 0) {
      particles[i].x = x + random(-8, 8);
      particles[i].y = y + random(-4, 4);
      particles[i].vx = random(-20, 20) / 10.0f;
      particles[i].vy = -random(15, 35) / 10.0f;
      particles[i].life = 20 + random(0, 10);
      particles[i].c = c;
      spawned++;
    }
  }
}

inline void updateAndDrawParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life > 0) {
      particles[i].x += particles[i].vx;
      particles[i].y += particles[i].vy;
      particles[i].vy += 0.04f;   // 重力
      particles[i].life--;
      g.fillCircle((int)particles[i].x, (int)particles[i].y, 2, particles[i].c);
    }
  }
}

// ---------- 状态栏（季节 + 天气 + 三项状态） ----------
inline void drawHUD(int hunger, int happy, int clean, int quarter, int weather) {
  g.setTextColor(C_WOOL);
  g.setTextSize(1);
  g.setCursor(4, 4);
  g.printf("Q%d %s %s F%2d H%2d C%2d",
             (quarter & 3) + 1, seasonShort(quarter), weatherShort(weather),
             hunger, happy, clean);
}

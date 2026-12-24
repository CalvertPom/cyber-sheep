/*
  赛博羊圈 CyberSheep —— 三只黑皮白毛伪全息像素羊
  硬件：ESP32-S3-N16R8 + 1.54寸 ST7789 240x240 + 30mm 分光棱镜
  接线：已适配 Pocket Reef V30 现有 8 针接线（见 config.h / README）
  特性：三只羊各自溜达 / 黑皮白毛 / 羊不会死 / 羊毛四档只变长度 /
        一年=4天每天一季度 / 四季树与天气(乌云/雷雨/下雪/落叶) /
        喂食 撸羊 剪毛 拍屁股(Q弹) 清便便 / 手机网页互动 / NVS 存档
*/
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <esp_heap_caps.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "config.h"
#include "canvas.h"
#include "graphics.h"
#include "web.h"

// ---------- 全局对象 ----------
// 硬件 SPI，与 Pocket Reef V30 已实机验证的初始化完全一致
Adafruit_ST7789 tft(&SPI, TFT_CS, TFT_DC, TFT_RST);
FrameCanvas g(TFT_W, TFT_H);   // 内存帧缓冲，绘制零 SPI 开销
WebServer server(80);
Preferences prefs;
State st;
Particle particles[MAX_PARTICLES];
Carrot carrots[MAX_CARROTS];

// 撸羊后开心跑一圈 + 便便落下时刻（运行时状态，不进存档）
uint32_t joyStart[SHEEP_COUNT];
float    joyOriginX[SHEEP_COUNT];
float    joyHop[SHEEP_COUNT];
uint32_t poopBornMs[MAX_POOP];

// 吃完胡萝卜后兴奋连叫几声（运行时状态，不进存档）
uint32_t bleatStart[SHEEP_COUNT];
int      bleatCount[SHEEP_COUNT];
uint8_t  bleatPhase[SHEEP_COUNT];
float    bleatHop[SHEEP_COUNT];

// ---------- 每只羊的运行时动画状态（不存档）----------
float    squash[SHEEP_COUNT];
uint32_t spankStart[SHEEP_COUNT];
int      expr[SHEEP_COUNT];          // 0普通 1眯眼 2呆萌
uint32_t exprUntil[SHEEP_COUNT];

bool     timeSynced = false;
uint32_t lastSaveMs = 0;
int64_t  syncedEpoch = 0;
uint32_t syncMillis = 0;
int64_t  bootEpoch = 0;

// 四季天气（运行时状态，不进存档，避免旧存档失效）
int      weather = W_SUN;
int      lastQuarter = -1;
uint32_t nextWeatherMs = WEATHER_MIN_MS;

// 函数原型
void defaultStateIfNeeded();

int64_t nowEpoch() {
  if (timeSynced) return syncedEpoch + (millis() - syncMillis) / 1000;
  return bootEpoch + millis() / 1000;
}

// ============================================================
// 存档
// ============================================================
void saveState() {
  prefs.begin("sheep", false);
  prefs.putBytes("st", &st, sizeof(st));
  prefs.end();
}

void defaultState(int64_t now) {
  memset(&st, 0, sizeof(st));
  st.magic         = STATE_MAGIC;
  st.lastEpoch     = now;
  st.birthEpoch    = now;
  st.cleanliness   = 80;
  st.poopCount     = 0;
  st.lastPoopEpoch = now;

  // 三只错位出发，羊毛档位也错开，画面更有层次
  st.sheep[0].x = 62;  st.sheep[0].targetX = 150; st.sheep[0].dir = 1;
  st.sheep[0].woolLevel = 2; st.sheep[0].hunger = 72; st.sheep[0].happiness = 70;
  st.sheep[1].x = 125; st.sheep[1].targetX = 55;  st.sheep[1].dir = -1;
  st.sheep[1].woolLevel = 1; st.sheep[1].hunger = 76; st.sheep[1].happiness = 75;
  st.sheep[2].x = 180; st.sheep[2].targetX = 95;  st.sheep[2].dir = -1;
  st.sheep[2].woolLevel = 3; st.sheep[2].hunger = 68; st.sheep[2].happiness = 72;
}

void loadState(int64_t now) {
  prefs.begin("sheep", true);
  size_t n = prefs.getBytes("st", &st, sizeof(st));
  prefs.end();
  if (n != sizeof(st) || st.magic != STATE_MAGIC) {
    defaultState(now);
    saveState();
  }
}

// ============================================================
// 时间推进：把从 lastEpoch 到 now 的离线时间一次性补算
// ============================================================
int currentQuarter() {
  int64_t age = st.lastEpoch - st.birthEpoch;
  if (age < 0) age = 0;
  int64_t days = age / SECONDS_PER_DAY;
  return (int)((days / DAYS_PER_QUARTER) % 4);
}

// 每季典型天气：春(晴/云/雨) 夏(晴/云/雨/雷暴) 秋(晴/云/落叶) 冬(晴/云/雪)
static const int WEATHER_SEQ[4][4] = {
  { W_SUN, W_CLOUD, W_RAIN,   W_SUN   },
  { W_SUN, W_CLOUD, W_RAIN,   W_STORM },
  { W_SUN, W_CLOUD, W_LEAVES, W_SUN   },
  { W_SUN, W_CLOUD, W_SNOW,   W_SNOW  }
};

int pickWeather(int q) {
  q &= 3;
  int n = (q == 1) ? 4 : 3;
  return WEATHER_SEQ[q][random(n)];
}

int nextWeather(int q, int cur) {
  q &= 3;
  int n = (q == 1) ? 4 : 3;
  for (int i = 0; i < n; i++) {
    if (WEATHER_SEQ[q][i] == cur) return WEATHER_SEQ[q][(i + 1) % n];
  }
  return WEATHER_SEQ[q][0];
}

// 指定天气：仅接受当前季节允许的天气代码，防止越季（如冬天打雷）
bool setWeather(int w) {
  int q = currentQuarter();
  for (int k = 0; k < 4; k++) {
    if (WEATHER_SEQ[q][k] == w) {
      weather = w;
      nextWeatherMs = millis() + random(WEATHER_MIN_MS, WEATHER_MAX_MS);
      return true;
    }
  }
  return false;
}

void advanceTime(int64_t now) {
  if (now <= st.lastEpoch) { st.lastEpoch = now; return; }
  int64_t dt = (now - st.lastEpoch) * TIME_SCALE;
  int q = currentQuarter();
  int targetWool = q;

  for (int i = 0; i < SHEEP_COUNT; i++) {
    SheepState& s = st.sheep[i];
    s.hunger    = max(0.0f, s.hunger    - dt * HUNGER_DECAY);
    s.happiness = max(0.0f, s.happiness - dt * HAPPY_DECAY);
    // 吃饱才长毛；剪毛后 woolLevel 归零，靠喂养重新长回当前季度档位
    if (s.woolLevel < targetWool && s.hunger > 50) {
      s.woolGrowth += dt * WOOL_GROW_RATE;
      if (s.woolGrowth >= 100) {
        s.woolLevel++;
        s.woolGrowth = 0;
      }
    }
    // 羊不会死：饿了趴着，喂食即恢复
  }

  st.cleanliness = max(0.0f, st.cleanliness - dt * CLEAN_DECAY * (st.poopCount > 0 ? 2 : 1));

  // 排便：按间隔生成，最多 MAX_POOP 份
  if ((now - st.lastPoopEpoch) >= POOP_INTERVAL / TIME_SCALE) {
    st.lastPoopEpoch = now;
    if (st.poopCount < MAX_POOP) {
      st.poopX[st.poopCount] = random(30, 210);
      poopBornMs[st.poopCount] = millis();
      st.poopCount++;
    }
  }

  st.lastEpoch = now;
  if (millis() - lastSaveMs > 60000) {
    saveState();
    lastSaveMs = millis();
  }
}

// ============================================================
// 吃完胡萝卜：兴奋连叫 2-3 声（无扬声器，以气泡+声波+连跳呈现）
// ============================================================
void triggerBleat(int i) {
  bleatStart[i] = millis();
  bleatCount[i] = BLEAT_MIN + random(0, BLEAT_MAX - BLEAT_MIN + 1);
  bleatPhase[i] = 0;
  expr[i] = 1;                                    // 眯眼开心
  exprUntil[i] = millis() + (uint32_t)bleatCount[i] * BLEAT_MS + 300;
  st.sheep[i].happiness = min(100.0f, st.sheep[i].happiness + 4);
}

// ============================================================
// 三只羊各自溜达 + 轻微避让，避免完全叠在一起
// ============================================================
void updateWalk() {
  uint32_t now = millis();
  for (int i = 0; i < SHEEP_COUNT; i++) {
    SheepState& s = st.sheep[i];
    joyHop[i] = 0;
    bleatHop[i] = 0;

    // 吃完胡萝卜：连叫 2-3 声「咩~」，每声轻轻蹦一下并飘出声音粒子
    if (bleatStart[i] != 0) {
      uint32_t el = now - bleatStart[i];
      uint32_t total = (uint32_t)bleatCount[i] * BLEAT_MS;
      if (el >= total) {
        bleatStart[i] = 0;
      } else {
        uint32_t beat = el % BLEAT_MS;
        bleatHop[i] = sin(beat / (float)BLEAT_MS * PI) * 6.0f;
        uint8_t phase = (uint8_t)(el / BLEAT_MS) + 1;
        if (phase != bleatPhase[i]) {
          bleatPhase[i] = phase;
          spawnParticles((int)s.x + s.dir * (int)(34 * SHEEP_SCALE[i]),
                         SHEEP_Y[i] - (int)(34 * SHEEP_SCALE[i]),
                         C565(255, 232, 128), 2);
        }
      }
    }

    // 撸羊后开心撒欢：一个完整正弦周期跑一圈 + 小碎步弹跳 + 一路飘爱心
    if (joyStart[i] != 0) {
      float t = (now - joyStart[i]) / 1000.0f;
      if (t >= JOY_RUN_MS / 1000.0f) {
        joyStart[i] = 0;
        s.targetX = random(SHEEP_MINX[i], SHEEP_MAXX[i]);
      } else {
        float phase = t / (JOY_RUN_MS / 1000.0f);
        float x = joyOriginX[i] + sin(phase * 2.0f * PI) * 48.0f;
        s.x = constrain(x, SHEEP_MINX[i], SHEEP_MAXX[i]);
        s.dir = (cos(phase * 2.0f * PI) >= 0) ? 1 : -1;
        joyHop[i] = fabs(sin(phase * 4.0f * PI)) * 9.0f;
        static uint32_t lastHeart[SHEEP_COUNT] = {0, 0, 0};
        if (now - lastHeart[i] > 220) {
          lastHeart[i] = now;
          spawnParticles((int)s.x, SHEEP_Y[i] - 30, C_HEART, 1);
        }
        continue;
      }
    }

    // 地上有落定的胡萝卜时，朝最近的一根跑过去吃掉
    int targetCarrot = -1;
    float bestD = 1e9f;
    for (int c = 0; c < MAX_CARROTS; c++) {
      if (carrots[c].life > 0 && carrots[c].landed) {
        float d = fabs(carrots[c].x - s.x);
        if (d < bestD) { bestD = d; targetCarrot = c; }
      }
    }
    if (targetCarrot >= 0) {
      s.targetX = constrain(carrots[targetCarrot].x, SHEEP_MINX[i], SHEEP_MAXX[i]);
      if (bestD < 18) {
        carrots[targetCarrot].life = 0;
        triggerBleat(i);                                    // 吃完兴奋叫几下
        spawnParticles((int)s.x, SHEEP_Y[i] - 28, C_HEART, 3);
      }
    } else if (abs(s.x - s.targetX) < 4) {
      s.targetX = random(SHEEP_MINX[i], SHEEP_MAXX[i]);
    }

    s.dir = (s.targetX > s.x) ? 1 : -1;
    float speed = (s.hunger < 15) ? 0.05f : 0.28f + i * 0.04f;
    if (targetCarrot >= 0) speed *= 1.6f;
    s.x += s.dir * speed;

    // 与前后近邻太近时轻轻推开（只改目标点，不突变位置）
    for (int j = 0; j < SHEEP_COUNT; j++) {
      if (i == j) continue;
      if (abs(SHEEP_Y[i] - SHEEP_Y[j]) > 24) continue;
      if (abs(s.x - st.sheep[j].x) < 52 * SHEEP_SCALE[i]) {
        s.targetX = (s.x <= st.sheep[j].x) ? SHEEP_MINX[i] : SHEEP_MAXX[i];
      }
    }
    s.x = constrain(s.x, SHEEP_MINX[i], SHEEP_MAXX[i]);
  }
}

// ============================================================
// Q弹形变：阻尼正弦 A·e^(-t/τ)·sin(2πft)
// ============================================================
void updateSquash() {
  for (int i = 0; i < SHEEP_COUNT; i++) {
    if (spankStart[i] == 0) { squash[i] = 0; continue; }
    float t = (millis() - spankStart[i]) / 1000.0f;
    float A = 1.0f, tau = 0.14f, f = 7.0f;
    squash[i] = A * exp(-t / tau) * sin(2.0f * PI * f * t);
    if (t > 0.5f) { squash[i] = 0; spankStart[i] = 0; }
  }
}

// ============================================================
// 互动动作：idx < 0 表示全体（喂食），否则只对第 idx 只羊
// ============================================================
void doAction(const String& act, int idx) {
  if (act == "weather") {
    setWeather(nextWeather(currentQuarter(), weather));
    return;
  }
  if (idx < 0 || idx >= SHEEP_COUNT) idx = 0;

  if (act == "feed") {
    for (int i = 0; i < SHEEP_COUNT; i++) {
      st.sheep[i].hunger = min(100.0f, st.sheep[i].hunger + 30);
    }
    spawnCarrots();                                       // 丢下 4-5 根胡萝卜，羊会跑过去吃
  } else {
    SheepState& s = st.sheep[idx];
    int cx = (int)s.x;
    int cy = SHEEP_Y[idx];
    float sc = SHEEP_SCALE[idx];
    if (act == "pet") {
      s.happiness = min(100.0f, s.happiness + 15);
      joyStart[idx] = millis();                           // 开心撒欢跑一圈
      joyOriginX[idx] = s.x;
      expr[idx] = 1; exprUntil[idx] = millis() + JOY_RUN_MS; // 眯眼享受全程
      spawnParticles(cx + (int)(20 * sc), cy - 25, C_HEART, 4);
    } else if (act == "shear") {
      s.woolLevel = 0; s.woolGrowth = 0;                     // 剪毛回退到羔毛
      spawnParticles(cx, cy - 20, C_WOOL, 12);
    } else if (act == "spank") {
      spankStart[idx] = millis();
      expr[idx] = 2; exprUntil[idx] = millis() + 900;        // 呆萌回头
      s.happiness = min(100.0f, s.happiness + 5);
      spawnParticles(cx - s.dir * (int)(42 * sc), cy, C_WOOL, 5); // 白绒毛飘絮
    } else if (act == "clean") {
      if (st.poopCount > 0) {
        for (int j = 0; j < st.poopCount - 1; j++) poopBornMs[j] = poopBornMs[j + 1];
        st.poopCount--;
        st.cleanliness = min(100.0f, st.cleanliness + 25);
      }
    }
  }
  st.taps++;
  saveState();
}

// 网页部位点击：归一化坐标 → 命中判定（按近到远优先）
void doTap(float ux, float uy) {
  int px = (int)(ux * TFT_W);
  int py = (int)(uy * TFT_H);

  // 先判便便（地面区域）
  for (int i = 0; i < st.poopCount; i++) {
    if (abs(px - (int)st.poopX[i]) < 22 && py > 195) {
      for (int j = i; j < st.poopCount - 1; j++) {
        st.poopX[j] = st.poopX[j + 1];
        poopBornMs[j] = poopBornMs[j + 1];
      }
      st.poopCount--;
      st.cleanliness = min(100.0f, st.cleanliness + 25);
      saveState();
      return;
    }
  }

  // 再按由近及远判三只羊的身体部位
  for (int k = SHEEP_COUNT - 1; k >= 0; k--) {
    SheepState& s = st.sheep[k];
    int cx = (int)s.x;
    int cy = SHEEP_Y[k];
    float sc = SHEEP_SCALE[k];
    int halfW = (int)(64 * sc);
    if (px > cx - halfW && px < cx + halfW &&
        py > cy - (int)(42 * sc) && py < cy + (int)(45 * sc)) {
      // rel > 0 表示点在头所在的那一侧（方向修正：羊掉头时屁股也跟着换边）
      int rel = (px - cx) * s.dir;
      if (rel < -(int)(26 * sc)) doAction("spank", k);   // 后躯 → 拍屁股
      else                       doAction("pet", k);     // 背 / 头 → 撸羊
      return;
    }
  }
  doAction("feed", -1);   // 点空白 → 三只一起喂食
}

// ============================================================
// Web 处理
// ============================================================
void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleAction() {
  String act = server.arg("act");
  int idx = server.hasArg("i") ? server.arg("i").toInt() : 0;
  if (act == "tap") {
    float ux = server.arg("ux").toFloat();
    float uy = server.arg("uy").toFloat();
    doTap(ux, uy);
  } else if (act == "feed") {
    doAction("feed", -1);
  } else if (act == "weather" && server.hasArg("w")) {
    bool ok = setWeather(server.arg("w").toInt());
    server.send(200, "text/plain", ok ? actionToast("weather") : "该天气不属于当前季节");
    return;
  } else {
    doAction(act, idx);
  }
  server.send(200, "text/plain", actionToast(act));
}

void handleTime() {
  int64_t e = atoll(server.arg("e").c_str());
  if (e > 1600000000LL) {
    if (st.birthEpoch < 1760000000LL) {
      // 首次同步：把出生时刻锚定到手机当前时间，从"第一天·春季"开始
      int64_t shift = e - st.lastEpoch;
      st.birthEpoch += shift;
      st.lastEpoch = e;
    } else {
      // 已锚定：正常补算离线期间的时间与成长
      advanceTime(e);
    }
    syncedEpoch = e;
    syncMillis = millis();
    timeSynced = true;
    saveState();
  }
  server.send(200, "text/plain", "ok");
}

// 网页轮询当前季节与天气："季度,天气"
void handleStatus() {
  server.send(200, "text/plain", String(currentQuarter()) + "," + weather);
}

// ============================================================
// setup / loop
// ============================================================
void setup() {
  Serial.begin(115200);
#if TFT_BL >= 0
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
#endif
  pinMode(PIN_BOOT, INPUT_PULLUP);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(TFT_W, TFT_H, SPI_MODE0);
  tft.setSPISpeed(TFT_SPI_SPEED);
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(ST77XX_BLACK);

  if (!g.alloc()) {
    Serial.println("FRAMEBUFFER ALLOC FAILED");
    while (1) delay(1000);
  }

  loadState(0);
  defaultStateIfNeeded();

  if (st.lastEpoch < 1600000000LL) {
    bootEpoch = 1730000000LL;
    st.lastEpoch = bootEpoch;
    st.birthEpoch = bootEpoch;
  } else {
    bootEpoch = st.lastEpoch;
  }

  lastQuarter = currentQuarter();
  weather = W_SUN;
  nextWeatherMs = millis() + random(WEATHER_MIN_MS, WEATHER_MAX_MS);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  server.on("/", handleRoot);
  server.on("/a", handleAction);
  server.on("/t", handleTime);
  server.on("/s", handleStatus);
  server.begin();

  Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());
}

void defaultStateIfNeeded() {
  if (st.magic != STATE_MAGIC) {
    defaultState(1730000000LL);
    saveState();
  }
}

void loop() {
  server.handleClient();

  static uint32_t lastTick = 0;
  if (millis() - lastTick >= 1000) {
    lastTick = millis();
    advanceTime(nowEpoch());
  }

  // 换季立即切换该季典型天气，季内按间隔随机变化
  int q = currentQuarter();
  if (lastQuarter != q) {
    lastQuarter = q;
    weather = pickWeather(q);
    nextWeatherMs = millis() + random(WEATHER_MIN_MS, WEATHER_MAX_MS);
  }
  if (millis() > nextWeatherMs) {
    weather = pickWeather(q);
    nextWeatherMs = millis() + random(WEATHER_MIN_MS, WEATHER_MAX_MS);
  }

  // BOOT 键：短按(<1.2s)给三只一起喂食；长按(>=1.2s)切换当前季节的天气
  static bool     bootLast = true;
  static uint32_t bootDownMs = 0;
  static bool     bootHandled = false;
  bool bootNow = digitalRead(PIN_BOOT);
  if (bootLast && !bootNow) {            // 按下：开始计时
    bootDownMs = millis();
    bootHandled = false;
  } else if (!bootLast && !bootNow && !bootHandled &&
             (millis() - bootDownMs) >= 1200) {
    doAction("weather", -1);             // 长按满 1.2 秒立即换天气，只触发一次
    bootHandled = true;
  } else if (!bootLast && bootNow) {     // 松开：未满 1.2 秒视为短按喂食
    if (!bootHandled) doAction("feed", -1);
    bootHandled = false;
  }
  bootLast = bootNow;

  updateWalk();
  updateSquash();
  for (int i = 0; i < SHEEP_COUNT; i++) {
    if (expr[i] != 0 && millis() > exprUntil[i]) expr[i] = 0;
  }

  // ---------- 渲染到内存缓冲：天空/地面 → 四季树 → 便便 → 羊(远到近) → 前景天气 → HUD ----------
  uint32_t frameStart = millis();
  drawBackground(q, weather, frameStart);
  drawTree(q, frameStart);
  for (int i = 0; i < st.poopCount; i++)
    drawPoop((int)st.poopX[i], 220, frameStart - poopBornMs[i]);
  updateAndDrawCarrots();
  for (int i = 0; i < SHEEP_COUNT; i++) {
    float hop = max(joyHop[i], bleatHop[i]);
    drawSheep((int)st.sheep[i].x, SHEEP_Y[i], st.sheep[i].dir,
              st.sheep[i].woolLevel, squash[i], expr[i], SHEEP_SCALE[i], hop);
    if (bleatStart[i] != 0) {
      uint32_t el = frameStart > bleatStart[i] ? (frameStart - bleatStart[i]) : 0;
      drawBleat((int)st.sheep[i].x, SHEEP_Y[i], st.sheep[i].dir,
                SHEEP_SCALE[i], hop, el);
    }
  }
  drawWeatherFront(weather, frameStart);
  updateAndDrawParticles();

  float avgFood = 0, avgFun = 0;
  for (int i = 0; i < SHEEP_COUNT; i++) {
    avgFood += st.sheep[i].hunger;
    avgFun  += st.sheep[i].happiness;
  }
  drawHUD((int)(avgFood / SHEEP_COUNT), (int)(avgFun / SHEEP_COUNT),
          (int)st.cleanliness, q, weather);

  // 一次连续 SPI 推送整帧，再按固定节拍补齐，帧率恒定不抖动
  tft.drawRGBBitmap(0, 0, g.buf, TFT_W, TFT_H);
  uint32_t used = millis() - frameStart;
  if (used < FRAME_MS) delay(FRAME_MS - used);
}

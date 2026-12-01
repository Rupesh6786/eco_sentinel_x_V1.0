#ifndef UI_H
#define UI_H

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Fonts/Picopixel.h> 

/*  Screen: 160 x 128 (use tft.setRotation(1) for landscape)
-  Default font : 5x7 (text size 1) -> 6 px per char, 8 px per row
-  Y-axis values: Picopixel (~3x5 px, 4 px per char)
 *
-  Layout
-  +--------------------------------------------+ y=0
-  | EcoSentinel: MONITOR          100% [=====]| header (0..11)
-  +--------------------------------------------+ y=13
-  | AQI TREND                          AQI:xxx | panel 1 (13..63)
-  |150|                                        |
-  | 75|  trend line                            |
-  |  0|________________________________ Time   |
-  +--------------------+-----------------------+ y=65
-  | TEMP         28.5C | SENSORS %             | panel 2 / panel 3
-  |45|                 |100|                   |
-  |23|   trend         | 50|  ||| ||| |||      |
-  | 0|_______ Time     |  0|__M2 M7 Tp Hm Pr Lx|
-  +--------------------+-----------------------+ y=127
 */

// --- Colors (RGB565) ---
#define COLOR_BG        0x0000
#define COLOR_TEXT      0xFFFF
#define COLOR_TITLE     0x07E0
#define COLOR_LABEL     0x8410
#define COLOR_AXIS      0xC618   // light grey axis lines
#define COLOR_BORDER    0x4208
#define COLOR_LINE1     0xFFE0   // AQI line (yellow)
#define COLOR_LINE2     0x07E0   // Temp line (green)

#define COLOR_BAR_MQ2   0xF800   // Red
#define COLOR_BAR_MQ7   0xFD20   // Orange
#define COLOR_BAR_TEMP  0xFFE0   // Yellow
#define COLOR_BAR_HUMI  0x07FF   // Cyan
#define COLOR_BAR_PRES  0xF81F   // Magenta
#define COLOR_BAR_LUX   0x07E0   // Green

// --- Panel geometry ---
// Panel 1: AQI trend (full width)
#define P1_X 0
#define P1_Y 13
#define P1_W 160
#define P1_H 51
#define P1_AX 17      // Y axis x position (was 22)
#define P1_TOP 27     // plot top
#define P1_BOT 52     // X axis y position
#define P1_RIGHT 157  // plot right end

// Panel 2: Temp trend (bottom-left)
#define P2_X 0
#define P2_Y 65
#define P2_W 65
#define P2_H 63
#define P2_AX 12      // (was 15)
#define P2_TOP 79
#define P2_BOT 113
#define P2_RIGHT 62

// Panel 3: Sensor bars (bottom-right)
#define P3_X 66
#define P3_Y 65
#define P3_W 94
#define P3_H 63
#define P3_AX 83      // (was 90)
#define P3_TOP 79
#define P3_BOT 113
#define P3_RIGHT 157

#define BAR_SLOT 12   // 6 slots * 12 = 72 px  (83+1+72 = 156 <= 157)
#define BAR_W 10

// --- Battery icon (top-right of header) ---
#define BAT_X 144     // icon body left
#define BAT_Y 2       // icon body top
#define BAT_W 13      // body width (+2 px nub on the right)
#define BAT_H 7
#define COLOR_BAT_OK   0x07E0   // green  (> 30%)
#define COLOR_BAT_MID  0xFFE0   // yellow (16-30%)
#define COLOR_BAT_LOW  0xF800   // red    (<= 15%)

// ---------- Helpers ----------

// Right-aligned label, default font. y = top of text.
inline void uiLabelRight(Adafruit_ST7735 &tft, int rightX, int y, const char* s, uint16_t color) {
  int len = 0; while (s[len]) len++;
  tft.setFont();
  tft.setTextColor(color);
  tft.setCursor(rightX - (len * 6) + 1, y);
  tft.print(s);
}

// Tiny right-aligned label (Picopixel), vertically centred on yCenter.
inline void uiTinyLabelRight(Adafruit_ST7735 &tft, int rightX, int yCenter, const char* s, uint16_t color) {
  int16_t x1, y1;
  uint16_t w, h;
  tft.setFont(&Picopixel);
  tft.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  tft.setTextColor(color);
  tft.setCursor(rightX - (int)w - x1 + 1, yCenter + 3);  
  tft.print(s);
  tft.setFont();                                         
}

// Draw Y axis + X axis + 3 tick marks (top / middle / bottom)
inline void uiDrawAxes(Adafruit_ST7735 &tft, int axisX, int top, int bot, int right) {
  tft.drawFastVLine(axisX, top, bot - top + 1, COLOR_AXIS);       
  tft.drawFastHLine(axisX, bot, right - axisX + 1, COLOR_AXIS);   
  int mid = (top + bot) / 2;
  tft.drawFastHLine(axisX - 2, top, 3, COLOR_AXIS);
  tft.drawFastHLine(axisX - 2, mid, 3, COLOR_AXIS);
  tft.drawFastHLine(axisX - 2, bot, 3, COLOR_AXIS);
}

// Right-aligned live value, clears its own small area first (no flicker)
inline void uiDrawValue(Adafruit_ST7735 &tft, int rightX, int y, int clearW, const String &s, uint16_t color) {
  tft.setFont();
  tft.fillRect(rightX - clearW + 1, y, clearW, 8, COLOR_BG);
  tft.setTextColor(color);
  tft.setCursor(rightX - (s.length() * 6) + 1, y);
  tft.print(s);
}

// Android-style battery: icon on the right, tiny "xx%" to its left.
inline void drawBattery(Adafruit_ST7735 &tft, int pct) {
  if (pct < 0)   pct = 0;
  if (pct > 100) pct = 100;

  uint16_t col = (pct > 30) ? COLOR_BAT_OK : (pct > 15) ? COLOR_BAT_MID : COLOR_BAT_LOW;

  tft.fillRect(124, 0, 36, 11, COLOR_BG);

  tft.drawRect(BAT_X, BAT_Y, BAT_W, BAT_H, COLOR_TEXT);
  tft.fillRect(BAT_X + BAT_W, BAT_Y + 2, 2, 3, COLOR_TEXT);

  int innerW = BAT_W - 2;
  int fillW = (pct * innerW) / 100;
  if (pct > 0 && fillW < 1) fillW = 1;
  if (fillW > 0) tft.fillRect(BAT_X + 1, BAT_Y + 1, fillW, BAT_H - 2, col);

  String s = String(pct) + "%";
  uiTinyLabelRight(tft, BAT_X - 3, BAT_Y + 3, s.c_str(), COLOR_TEXT);
}

// ---------- Static layout (call once) ----------
inline void drawDashboardLayout(Adafruit_ST7735 &tft) {
  tft.fillScreen(COLOR_BG);
  tft.setFont();
  tft.setTextSize(1);
  tft.setTextWrap(false);

  // Header
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(4, 2);
  tft.print("EcoSentinel: MONITOR");
  tft.drawFastHLine(0, 11, 160, COLOR_BORDER);

  // ===== Panel 1: AQI TREND =====
  tft.drawRect(P1_X, P1_Y, P1_W, P1_H, COLOR_BORDER);
  tft.setTextColor(COLOR_LABEL);
  tft.setCursor(3, 16);
  tft.print("AQI TREND");
  uiDrawAxes(tft, P1_AX, P1_TOP, P1_BOT, P1_RIGHT);
  uiTinyLabelRight(tft, P1_AX - 4, P1_TOP, "150", COLOR_LABEL);
  uiTinyLabelRight(tft, P1_AX - 4, (P1_TOP + P1_BOT) / 2, "75", COLOR_LABEL);
  uiTinyLabelRight(tft, P1_AX - 4, P1_BOT, "0", COLOR_LABEL);
  uiLabelRight(tft, P1_RIGHT, P1_BOT + 3, "Time", COLOR_LABEL);

  // ===== Panel 2: TEMP =====
  tft.drawRect(P2_X, P2_Y, P2_W, P2_H, COLOR_BORDER);
  tft.setTextColor(COLOR_LABEL);
  tft.setCursor(3, 68);
  tft.print("TEMP");
  uiDrawAxes(tft, P2_AX, P2_TOP, P2_BOT, P2_RIGHT);
  uiTinyLabelRight(tft, P2_AX - 4, P2_TOP, "45", COLOR_LABEL);
  uiTinyLabelRight(tft, P2_AX - 4, (P2_TOP + P2_BOT) / 2, "23", COLOR_LABEL);
  uiTinyLabelRight(tft, P2_AX - 4, P2_BOT, "0", COLOR_LABEL);
  uiLabelRight(tft, P2_RIGHT, P2_BOT + 3, "Time", COLOR_LABEL);

  // ===== Panel 3: SENSOR BARS =====
  tft.drawRect(P3_X, P3_Y, P3_W, P3_H, COLOR_BORDER);
  tft.setTextColor(COLOR_LABEL);
  tft.setCursor(P3_X + 3, 68);
  tft.print("SENSORS %");
  uiDrawAxes(tft, P3_AX, P3_TOP, P3_BOT, P3_RIGHT);
  uiTinyLabelRight(tft, P3_AX - 4, P3_TOP, "100", COLOR_LABEL);
  uiTinyLabelRight(tft, P3_AX - 4, (P3_TOP + P3_BOT) / 2, "50", COLOR_LABEL);
  uiTinyLabelRight(tft, P3_AX - 4, P3_BOT, "0", COLOR_LABEL);

  // Sensor names under each bar
  const char* names[6] = {"M2", "M7", "Tp", "Hm", "Pr", "Lx"};
  const uint16_t cols[6] = {COLOR_BAR_MQ2, COLOR_BAR_MQ7, COLOR_BAR_TEMP,
                            COLOR_BAR_HUMI, COLOR_BAR_PRES, COLOR_BAR_LUX};
  tft.setFont();
  for (int i = 0; i < 6; i++) {
    tft.setTextColor(cols[i]);
    tft.setCursor(P3_AX + 1 + i * BAR_SLOT, P3_BOT + 3);
    tft.print(names[i]);
  }

  // Battery icon + percentage (top-right of header)
  drawBattery(tft, 100);   
}

// ---------- Generic trend line ----------
inline void uiDrawTrend(Adafruit_ST7735 &tft, int x0, int top, int bot, int right,
                        const float* data, int count, float maxVal, uint16_t color) {
  if (count < 2) return;
  int w = right - x0;          
  int h = bot - top - 1;       
  int px = 0, py = 0;
  for (int i = 0; i < count; i++) {
    float v = data[i];
    if (v < 0) v = 0;
    if (v > maxVal) v = maxVal;
    int x = x0 + (i * w) / (count - 1);
    int y = (bot - 1) - (int)((v / maxVal) * h);
    if (i > 0) tft.drawLine(px, py, x, y, color);
    px = x; py = y;
  }
  tft.fillRect(px - 1, py - 1, 3, 3, color);  
}

// ---------- Sensor bars ----------
inline void uiBar(Adafruit_ST7735 &tft, int idx, float norm01, uint16_t color) {
  const int maxH = P3_BOT - P3_TOP - 1;   
  if (norm01 < 0) norm01 = 0;
  if (norm01 > 1) norm01 = 1;
  int h = (int)(norm01 * maxH);
  if (h < 1) h = 1;
  int x = P3_AX + 1 + idx * BAR_SLOT + 1;
  tft.fillRect(x, P3_BOT - h, BAR_W, h, color);
}

inline void drawSensorBars(Adafruit_ST7735 &tft, float mq2, float mq7, float temp,
                           float humi, float press, float lux) {
  uiBar(tft, 0, mq2 / 500.0,              COLOR_BAR_MQ2);
  uiBar(tft, 1, mq7 / 100.0,              COLOR_BAR_MQ7);
  uiBar(tft, 2, temp / 50.0,              COLOR_BAR_TEMP);
  uiBar(tft, 3, humi / 100.0,             COLOR_BAR_HUMI);
  uiBar(tft, 4, (press - 900.0) / 200.0,  COLOR_BAR_PRES);
  uiBar(tft, 5, lux / 1000.0,             COLOR_BAR_LUX);
}

// ---------- Partial refresh (no flicker) ----------
inline void refreshDashboardData(Adafruit_ST7735 &tft, const float* aqiData, const float* tempData,
                                 float mq2, float mq7, float temp, float humi,
                                 float press, float lux, int liveBattery, int count) {
  // 0. Update battery widget in header
  drawBattery(tft, liveBattery);

  // 1. AQI panel
  tft.fillRect(P1_AX + 1, P1_TOP - 2, P1_RIGHT - P1_AX, P1_BOT - P1_TOP + 1, COLOR_BG);
  uiDrawTrend(tft, P1_AX + 2, P1_TOP, P1_BOT, P1_RIGHT - 2, aqiData, count, 150.0, COLOR_LINE1);
  uiDrawValue(tft, 157, 16, 60, "AQI:" + String((int)aqiData[count - 1]), COLOR_LINE1);

  // 2. Temp panel
  tft.fillRect(P2_AX + 1, P2_TOP - 2, P2_RIGHT - P2_AX, P2_BOT - P2_TOP + 1, COLOR_BG);
  uiDrawTrend(tft, P2_AX + 2, P2_TOP, P2_BOT, P2_RIGHT - 2, tempData, count, 45.0, COLOR_LINE2);
  uiDrawValue(tft, 62, 68, 36, String(tempData[count - 1], 1) + "C", COLOR_LINE2);

  // 3. Sensor bars
  tft.fillRect(P3_AX + 1, P3_TOP - 2, P3_RIGHT - P3_AX, P3_BOT - P3_TOP + 1, COLOR_BG);
  drawSensorBars(tft, mq2, mq7, temp, humi, press, lux);
}

#endif
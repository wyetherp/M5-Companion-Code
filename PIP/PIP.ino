#include <M5Unified.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>

// CRUMB - PIP: first physical companion
// M5Stack FIRE, 320 x 240 display, 10 RGB LEDs on GPIO 15.
Adafruit_NeoPixel leds(10, 15, NEO_GRB + NEO_KHZ800);
M5Canvas screen(&M5.Display);

const uint16_t PIP_BG = 0x0842;
const uint16_t PIP_GREEN = 0x87F0;
const uint16_t PIP_YELLOW = 0xFFE0;
const uint16_t PIP_BLUE = 0x867F;

int mood = 0;
uint32_t changed = 0;
uint32_t lastFrame = 0;

void textCenter(const char* text, int y, int size, uint16_t color) {
  screen.setTextSize(size);
  screen.setTextColor(color);
  screen.setCursor((320 - screen.textWidth(text)) / 2, y);
  screen.print(text);
}

void beep(int frequency, int duration) {
  M5.Speaker.tone(frequency, duration);
  delay(duration + 20);
}

void drawPip(uint32_t now) {
  screen.fillScreen(PIP_BG);
  textCenter("P I P", 13, 2, PIP_GREEN);

  uint16_t color = mood == 2 ? PIP_YELLOW :
                   mood == 3 ? PIP_BLUE : PIP_GREEN;

  bool blink = (now % 3600 < 130);
  int bob = (int)(sin(now / 450.0) * 3);

  if (mood == 3 || blink) {
    screen.fillRoundRect(76, 94, 58, 8, 4, color);
    screen.fillRoundRect(186, 94, 58, 8, 4, color);
  } else {
    int h = mood == 2 ? 72 : 58;
    screen.fillRoundRect(76, 65 + bob, 58, h, 23, color);
    screen.fillRoundRect(186, 65 + bob, 58, h, 23, color);
  }

  if (mood == 2) {
    screen.fillCircle(160, 154, 15, color);
    screen.fillCircle(160, 154, 8, PIP_BG);
  } else if (mood == 3) {
    screen.fillRoundRect(145, 150, 30, 7, 3, color);
    textCenter("z Z Z", 44, 2, PIP_BLUE);
  } else {
    for (int x = -37; x <= 37; x++) {
      int y = 143 + 19 * (1.0 - (x * x) / 1369.0);
      screen.fillCircle(160 + x, y, 4, color);
    }
    if (mood == 1) {
      screen.fillCircle(54, 137, 9, 0xFBB0);
      screen.fillCircle(266, 137, 9, 0xFBB0);
    }
  }

  const char* messages[] = {
    "Hello, human!",
    "You're my favorite!",
    "WOW",
    "Goodnight..."
  };

  textCenter(messages[mood], 185, 2, color);
  screen.drawFastHLine(16, 211, 288, 0x4208);
  textCenter("A: Hello   B: Wow   C: Sleep", 222, 1, 0xBDF7);
  screen.pushSprite(0, 0);
}

void updateLights(uint32_t now) {
  int glow = 80 + 65 * (1.0 + sin(now / 420.0));
  uint32_t color;

  if (mood == 1) {
    color = leds.Color(glow, 0, glow / 2);
  } else if (mood == 2) {
    color = leds.Color(glow, glow / 2, 0);
  } else if (mood == 3) {
    color = leds.Color(0, 0, glow / 3);
  } else {
    color = leds.Color(0, glow, glow / 4);
  }

  for (int i = 0; i < 10; i++) {
    leds.setPixelColor(i, color);
  }
  leds.show();
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.setRotation(0);
  if (M5.Display.width() != 320 || M5.Display.height() != 240) {
    M5.Display.setRotation(1);
  }

  M5.Display.setBrightness(180);
  M5.Display.fillScreen(PIP_BG);
  M5.Speaker.setVolume(100);

  screen.setColorDepth(8);
  screen.createSprite(320, 240);

  leds.begin();
  leds.setBrightness(95);
  leds.clear();
  leds.show();

  drawPip(millis());
  updateLights(millis());

  beep(523, 100);
  beep(659, 100);
  beep(784, 180);
}

void loop() {
  M5.update();

  uint32_t now = millis();

  if (M5.BtnA.wasPressed()) {
    mood = 1;
    changed = now;
    drawPip(now);
    updateLights(now);
    beep(659, 90);
    beep(880, 160);
  }

  if (M5.BtnB.wasPressed()) {
    mood = 2;
    changed = now;
    drawPip(now);
    updateLights(now);
    beep(1047, 90);
    beep(1568, 150);
  }

  if (M5.BtnC.wasPressed()) {
    mood = mood == 3 ? 0 : 3;
    changed = now;
    drawPip(now);
    updateLights(now);
    beep(523, 100);
    beep(mood == 3 ? 262 : 784, 180);
  }

  now = millis();

  if ((mood == 1 || mood == 2) && now - changed > 3500) {
    mood = 0;
  }

  if (now - lastFrame >= 40) {
    lastFrame = now;
    drawPip(now);
    updateLights(now);
  }

  delay(5);
}

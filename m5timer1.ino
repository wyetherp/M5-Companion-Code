#include <M5Unified.h>

// =====================================================
// CRUMB - Desktop Focus Companion
// Hardware: M5Stack FIRE v2.7
// Display: 320 x 240
// Library: M5Unified
//
// References:
// https://docs.m5stack.com/en/core/Fire_v2.7
// https://docs.m5stack.com/en/arduino/m5unified/migration
//
// Reviewed against official documentation.
// Physical hardware testing has not been performed.
// =====================================================

// ---------- Colors ----------

constexpr uint16_t CRUMB_BLACK = 0x0000;
constexpr uint16_t CRUMB_MINT  = 0x87F5;
constexpr uint16_t CRUMB_WHITE = 0xFFFF;
constexpr uint16_t CRUMB_DIM   = 0x7BEF;
constexpr uint16_t CRUMB_DARK  = 0x1926;
constexpr uint16_t CRUMB_GOLD  = 0xFFE0;

// ---------- Timer settings ----------

constexpr int MIN_MINUTES = 1;
constexpr int MAX_MINUTES = 99;
constexpr int DEFAULT_MINUTES = 25;

int selectedMinutes = DEFAULT_MINUTES;

uint32_t remainingMs = DEFAULT_MINUTES * 60000UL;
uint32_t totalMs = DEFAULT_MINUTES * 60000UL;
uint32_t lastTick = 0;

enum TimerState {
  READY,
  RUNNING,
  PAUSED,
  FINISHED
};

TimerState timerState = READY;

// ---------- Animation ----------

bool eyesClosed = false;

uint32_t nextBlink = 0;
uint32_t blinkStarted = 0;

constexpr uint32_t BLINK_DURATION = 140;

uint32_t lastCelebrationFrame = 0;
bool celebrationFrame = false;

// ---------- Sound ----------

const uint16_t celebrationNotes[] = {
  523, 659, 784, 1047
};

const uint16_t celebrationDurations[] = {
  120, 120, 120, 350
};

constexpr int NOTE_COUNT = 4;

bool playingCelebration = false;
int currentNote = 0;
uint32_t nextNoteTime = 0;

// ---------- Display tracking ----------

int lastDisplayedSeconds = -1;
int lastProgressWidth = -1;

// =====================================================
// TEXT HELPER
// =====================================================

void centeredText(const char* message,
                  int x,
                  int y,
                  int textSize,
                  uint16_t color) {

  M5.Display.setTextFont(1);
  M5.Display.setTextSize(textSize);
  M5.Display.setTextColor(color, CRUMB_BLACK);
  M5.Display.setTextDatum(middle_center);
  M5.Display.drawString(message, x, y);
}

// =====================================================
// FACE
// =====================================================

void drawEyes() {

  // Clear only the eye areas to avoid screen flickering.
  M5.Display.fillRect(91, 36, 48, 52, CRUMB_BLACK);
  M5.Display.fillRect(181, 36, 48, 52, CRUMB_BLACK);

  if (eyesClosed) {

    M5.Display.fillRoundRect(
      98, 59, 34, 6, 3, CRUMB_MINT
    );

    M5.Display.fillRoundRect(
      188, 59, 34, 6, 3, CRUMB_MINT
    );

  } else {

    M5.Display.fillRoundRect(
      100, 41, 30, 43, 14, CRUMB_MINT
    );

    M5.Display.fillRoundRect(
      190, 41, 30, 43, 14, CRUMB_MINT
    );

    // Small highlights give the eyes personality.
    M5.Display.fillCircle(109, 50, 4, CRUMB_WHITE);
    M5.Display.fillCircle(199, 50, 4, CRUMB_WHITE);
  }
}

void drawSmile() {

  M5.Display.fillRect(126, 89, 68, 33, CRUMB_BLACK);

  // Draw a smooth smile using small overlapping circles.
  for (int x = -25; x <= 25; x++) {

    int y = 109 - (x * x * 17) / 625;

    M5.Display.fillCircle(
      160 + x,
      y,
      3,
      CRUMB_MINT
    );
  }
}

void drawSparkle(int x, int y, int size, uint16_t color) {

  M5.Display.drawLine(
    x - size, y,
    x + size, y,
    color
  );

  M5.Display.drawLine(
    x, y - size,
    x, y + size,
    color
  );

  M5.Display.fillCircle(x, y, 2, color);
}

void drawCelebrationDecorations() {

  M5.Display.fillRect(25, 32, 50, 88, CRUMB_BLACK);
  M5.Display.fillRect(245, 32, 50, 88, CRUMB_BLACK);

  if (timerState == FINISHED) {

    uint16_t sparkleColor =
      celebrationFrame ? CRUMB_GOLD : CRUMB_MINT;

    drawSparkle(49, 52, 10, sparkleColor);
    drawSparkle(65, 93, 5, CRUMB_MINT);

    drawSparkle(271, 52, 10, sparkleColor);
    drawSparkle(255, 93, 5, CRUMB_MINT);
  }
}

void drawFace() {

  M5.Display.fillRect(0, 30, 320, 94, CRUMB_BLACK);

  drawEyes();
  drawSmile();

  // Little cheeks.
  M5.Display.fillRoundRect(
    81, 94, 19, 5, 2, CRUMB_MINT
  );

  M5.Display.fillRoundRect(
    220, 94, 19, 5, 2, CRUMB_MINT
  );

  drawCelebrationDecorations();
}

// =====================================================
// HEADER
// =====================================================

void drawHeader() {

  M5.Display.fillRect(0, 0, 320, 29, CRUMB_BLACK);

  centeredText(
    "C R U M B",
    160, 14, 2, CRUMB_MINT
  );
}

// =====================================================
// TIMER DISPLAY
// =====================================================

void drawTimer(bool force) {

  // Round upward so a new minute starts at :00.
  int seconds = (remainingMs + 999UL) / 1000UL;

  if (!force && seconds == lastDisplayedSeconds) {
    return;
  }

  lastDisplayedSeconds = seconds;

  int minutes = seconds / 60;
  int secs = seconds % 60;

  char timerText[12];

  snprintf(
    timerText,
    sizeof(timerText),
    "%02d:%02d",
    minutes,
    secs
  );

  M5.Display.fillRect(
    65, 125, 190, 43, CRUMB_BLACK
  );

  centeredText(
    timerText,
    160,
    146,
    5,
    timerState == FINISHED ? CRUMB_MINT : CRUMB_WHITE
  );
}

// =====================================================
// STATUS MESSAGE
// =====================================================

void drawStatus() {

  M5.Display.fillRect(0, 170, 320, 23, CRUMB_BLACK);

  switch (timerState) {

    case READY:
      centeredText(
        "Ready when you are!",
        160, 181, 2, CRUMB_MINT
      );
      break;

    case RUNNING:
      centeredText(
        "You've got this!",
        160, 181, 2, CRUMB_MINT
      );
      break;

    case PAUSED:
      centeredText(
        "Taking a breather",
        160, 181, 2, CRUMB_DIM
      );
      break;

    case FINISHED:
      centeredText(
        "Great job!",
        160, 181, 2, CRUMB_GOLD
      );
      break;
  }
}

// =====================================================
// PROGRESS BAR
// =====================================================

void drawProgress(bool force) {

  constexpr int BAR_X = 38;
  constexpr int BAR_Y = 198;
  constexpr int BAR_W = 244;
  constexpr int BAR_H = 6;

  int progressWidth = 0;

  if (totalMs > 0 && remainingMs <= totalMs) {

    progressWidth =
      ((uint64_t)(totalMs - remainingMs) * BAR_W)
      / totalMs;
  }

  if (!force && progressWidth == lastProgressWidth) {
    return;
  }

  lastProgressWidth = progressWidth;

  M5.Display.fillRoundRect(
    BAR_X, BAR_Y,
    BAR_W, BAR_H,
    3, CRUMB_DARK
  );

  if (progressWidth > 0) {

    M5.Display.fillRect(
      BAR_X,
      BAR_Y,
      progressWidth,
      BAR_H,
      CRUMB_MINT
    );
  }
}

// =====================================================
// BUTTON NAVIGATION
// =====================================================

void drawNavigation() {

  M5.Display.fillRect(
    0, 211, 320, 29, CRUMB_BLACK
  );

  M5.Display.drawFastHLine(
    20, 211, 280, CRUMB_DARK
  );

  const char* middleLabel = "START";

  switch (timerState) {

    case READY:
      middleLabel = "START";
      break;

    case RUNNING:
      middleLabel = "PAUSE";
      break;

    case PAUSED:
      middleLabel = "RESUME";
      break;

    case FINISHED:
      middleLabel = "AGAIN";
      break;
  }

  // Aligned above physical buttons A, B and C.
  centeredText("-1 MIN", 53, 225, 2, CRUMB_MINT);
  centeredText(middleLabel, 160, 225, 2, CRUMB_WHITE);
  centeredText("+1 MIN", 267, 225, 2, CRUMB_MINT);
}

// =====================================================
// COMPLETE INTERFACE
// =====================================================

void drawInterface() {

  M5.Display.fillScreen(CRUMB_BLACK);

  drawHeader();
  drawFace();
  drawTimer(true);
  drawStatus();
  drawProgress(true);
  drawNavigation();
}

void refreshTimerInterface() {

  drawTimer(true);
  drawStatus();
  drawProgress(true);
  drawNavigation();
}

// =====================================================
// CELEBRATION SOUND
// =====================================================

void startCelebrationSound(uint32_t now) {

  currentNote = 0;
  nextNoteTime = now;
  playingCelebration = true;
}

void updateCelebrationSound(uint32_t now) {

  if (!playingCelebration) {
    return;
  }

  if ((int32_t)(now - nextNoteTime) < 0) {
    return;
  }

  if (currentNote >= NOTE_COUNT) {

    playingCelebration = false;
    return;
  }

  M5.Speaker.tone(
    celebrationNotes[currentNote],
    celebrationDurations[currentNote]
  );

  nextNoteTime =
    now + celebrationDurations[currentNote] + 45;

  currentNote++;
}

void stopCelebrationSound() {

  playingCelebration = false;
  M5.Speaker.stop();
}

// =====================================================
// TIMER COMPLETION
// =====================================================

void finishTimer(uint32_t now) {

  remainingMs = 0;
  timerState = FINISHED;

  eyesClosed = false;
  celebrationFrame = true;
  lastCelebrationFrame = now;

  drawFace();
  refreshTimerInterface();

  startCelebrationSound(now);
}

// =====================================================
// TIMER UPDATES
// =====================================================

void updateTimer(uint32_t now) {

  if (timerState != RUNNING) {
    return;
  }

  uint32_t elapsed = now - lastTick;

  lastTick = now;

  if (elapsed >= remainingMs) {

    finishTimer(now);

  } else {

    remainingMs -= elapsed;

    drawTimer(false);
    drawProgress(false);
  }
}

// =====================================================
// BUTTON A AND C - ADJUST TIMER
// =====================================================

void adjustTimer(int change, uint32_t now) {

  if (timerState == FINISHED) {

    stopCelebrationSound();

    timerState = READY;
    remainingMs = selectedMinutes * 60000UL;
    totalMs = remainingMs;

    drawFace();
  }

  if (timerState == READY) {

    selectedMinutes += change;

    selectedMinutes = constrain(
      selectedMinutes,
      MIN_MINUTES,
      MAX_MINUTES
    );

    remainingMs = selectedMinutes * 60000UL;
    totalMs = remainingMs;

  } else {

    // Allow adjustments while running or paused.
    int64_t adjusted =
      (int64_t)remainingMs + (int64_t)change * 60000LL;

    if (adjusted <= 0) {

      finishTimer(now);
      return;
    }

    if (adjusted > MAX_MINUTES * 60000LL) {
      adjusted = MAX_MINUTES * 60000LL;
    }

    uint32_t elapsedMs = totalMs - remainingMs;

    remainingMs = (uint32_t)adjusted;
    totalMs = elapsedMs + remainingMs;
  }

  refreshTimerInterface();

  M5.Speaker.tone(880, 35);
}

// =====================================================
// BUTTON B - START / PAUSE / RESUME
// =====================================================

void toggleTimer(uint32_t now) {

  switch (timerState) {

    case READY:

      remainingMs = selectedMinutes * 60000UL;
      totalMs = remainingMs;
      lastTick = now;
      timerState = RUNNING;

      M5.Speaker.tone(784, 70);
      break;

    case RUNNING:

      timerState = PAUSED;

      M5.Speaker.tone(440, 70);
      break;

    case PAUSED:

      lastTick = now;
      timerState = RUNNING;

      M5.Speaker.tone(784, 70);
      break;

    case FINISHED:

      stopCelebrationSound();

      remainingMs = selectedMinutes * 60000UL;
      totalMs = remainingMs;
      lastTick = now;
      timerState = RUNNING;

      drawFace();

      M5.Speaker.tone(784, 70);
      break;
  }

  refreshTimerInterface();
}

// =====================================================
// BLINKING ANIMATION
// =====================================================

void updateBlink(uint32_t now) {

  if (!eyesClosed) {

    if ((int32_t)(now - nextBlink) >= 0) {

      eyesClosed = true;
      blinkStarted = now;

      drawEyes();
    }

  } else {

    if (now - blinkStarted >= BLINK_DURATION) {

      eyesClosed = false;

      nextBlink = now + random(2500, 6500);

      drawEyes();
    }
  }
}

// =====================================================
// CELEBRATION ANIMATION
// =====================================================

void updateCelebrationAnimation(uint32_t now) {

  if (timerState != FINISHED) {
    return;
  }

  if (now - lastCelebrationFrame >= 350) {

    lastCelebrationFrame = now;
    celebrationFrame = !celebrationFrame;

    drawCelebrationDecorations();
  }
}

// =====================================================
// SETUP
// =====================================================

void setup() {

  auto cfg = M5.config();

  cfg.clear_display = true;
  cfg.internal_spk = true;
  cfg.internal_mic = false;

  M5.begin(cfg);

  // Explicitly initialize and activate the LCD.
  M5.Display.init();
  M5.Display.setRotation(1);

  // Ensure a 320 x 240 landscape orientation.
  if (M5.Display.width() != 320 ||
      M5.Display.height() != 240) {

    M5.Display.setRotation(0);
  }

  M5.Display.setBrightness(220);
  M5.Display.fillScreen(CRUMB_BLACK);

  // Initialize the built-in FIRE speaker.
  M5.Speaker.begin();
  M5.Speaker.setVolume(90);

  randomSeed(micros());

  nextBlink = millis() + 3000;

  drawInterface();

  // Friendly startup sound.
  M5.Speaker.tone(659, 100);
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  M5.update();

  uint32_t now = millis();

  updateTimer(now);

  // Button A: subtract one minute.
  if (M5.BtnA.wasPressed()) {

    adjustTimer(-1, now);
  }

  // Button B: start, pause or resume.
  if (M5.BtnB.wasPressed()) {

    toggleTimer(now);
  }

  // Button C: add one minute.
  if (M5.BtnC.wasPressed()) {

    adjustTimer(1, now);
  }

  updateBlink(now);
  updateCelebrationAnimation(now);
  updateCelebrationSound(now);

  yield();
}
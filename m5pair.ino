#include <M5Unified.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#if __has_include(<esp_random.h>)
#include <esp_random.h>
#endif
#include <esp_idf_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// ========================================
// CRUMB - CONNECTED COMPANIONS
// M5Stack FIRE v2.7
//
// 1 = PIP
// 0 = GRUMP
// ========================================

#define IS_PIP 0

static const uint8_t ROLE = IS_PIP ? 1 : 2;
static const char* NAME = IS_PIP ? "PIP" : "GRUMP";
static const uint32_t MAGIC = 0x43524231UL;
static const uint8_t CHANNEL = 1;
static const uint8_t BROADCAST_MAC[6] = {
  255, 255, 255, 255, 255, 255
};

static const uint32_t FOCUS_MS = 25UL * 60UL * 1000UL;
static const uint32_t DEMO_MS = 10000UL;

static const uint16_t INK = IS_PIP ? 0x87F0 : 0xFBE8;
static const uint16_t BG_INK = IS_PIP ? 0x0842 : 0x1800;
static const uint16_t DIM_INK = 0x4208;
static const uint16_t WHITE_INK = 0xFFFF;
static const uint16_t AMBER_INK = 0xFD20;
static const uint16_t PINK_INK = 0xFBB0;
static const uint16_t MUTED_INK = 0xBDF7;

Adafruit_NeoPixel leds(10, 15, NEO_GRB + NEO_KHZ800);
M5Canvas canvas(&M5.Display);

// ========================================
// WIRELESS PACKETS AND STATES
// ========================================

enum PacketType : uint8_t {
  PK_HEARTBEAT = 1,
  PK_HELLO,
  PK_REPLY,
  PK_BUTTON,
  PK_STATE
};

enum FocusState : uint8_t {
  LINK_IDLE = 0,
  LINK_RUNNING,
  LINK_PAUSED,
  LINK_COMPLETE
};

enum FaceMood : uint8_t {
  LINK_NORMAL = 0,
  LINK_EXCITED,
  LINK_ANNOYED,
  LINK_SHY
};

struct Packet {
  uint32_t magic;
  uint32_t boot;
  uint32_t seq;
  uint32_t reference;
  uint32_t total;
  uint32_t remaining;
  uint8_t role;
  uint8_t type;
  uint8_t state;
  uint8_t button;
};

static_assert(sizeof(Packet) == 28, "Packet layout changed");

QueueHandle_t rxQueue = nullptr;

bool radioOK = false;
bool seenPeer = false;

uint32_t bootId = 0;
uint32_t seq = 0;
uint32_t peerBoot = 0;
uint32_t peerSeen = 0;

uint32_t lastEventSeq = 0;
uint32_t lastStateSeq = 0;
uint32_t lastHeartbeat = 0;
uint32_t lastFrame = 0;

struct Retry {
  Packet packet;
  uint32_t due;
  uint8_t left;
};

Retry retries[4] = {};

FocusState focus = LINK_IDLE;

uint32_t totalMs = FOCUS_MS;
uint32_t remainingMs = FOCUS_MS;
uint32_t lastTick = 0;
uint32_t finishedAt = 0;

uint8_t celebrationNote = 4;

const char* message = nullptr;
uint32_t messageAt = 0;
uint32_t messageFor = 0;

FaceMood mood = LINK_NORMAL;

uint32_t greetingSeq = 0;
uint32_t greetingAt = 0;

bool replyPending = false;

uint32_t replyAt = 0;
uint32_t replyTo = 0;

// ========================================
// FUNCTION DECLARATIONS
// ========================================

void enqueuePacket(const uint8_t* data, int len);

#if ESP_IDF_VERSION_MAJOR >= 5
void onReceive(
  const esp_now_recv_info_t* info,
  const uint8_t* data,
  int len
);
#else
void onReceive(
  const uint8_t* mac,
  const uint8_t* data,
  int len
);
#endif

bool setupRadio();
bool linked(uint32_t now);
Packet makePacket(uint8_t type);
void transmit(const Packet& p);
void sendEvent(const Packet& p);
void serviceRetries(uint32_t now);
void beep(int hz, int ms);

void say(
  const char* text,
  FaceMood face,
  uint32_t now,
  uint32_t duration = 3200UL
);

bool reacting(uint32_t now);
void sendState();

void applyFocus(
  FocusState next,
  uint32_t total,
  uint32_t left,
  uint32_t now
);

void updateFocus(uint32_t now);
void controlFocus(uint8_t button, uint32_t now);
void requestFocus(uint8_t button, uint32_t now);
void greet(uint32_t now);
bool validState(const Packet& p);
void handlePacket(const Packet& p, uint32_t now);
void serviceRadio(uint32_t now);
void serviceCelebration(uint32_t now);

void centerText(
  const char* text,
  int x,
  int y,
  int size,
  uint16_t color
);

void leftText(
  const char* text,
  int x,
  int y,
  int size,
  uint16_t color
);

void drawFace(int cx, int cy, bool small, uint32_t now);
void drawScreen(uint32_t now);
void drawLights(uint32_t now);

void setup();
void loop();

// ========================================
// ESP-NOW WIRELESS COMMUNICATION
// ========================================

void enqueuePacket(const uint8_t* data, int len) {
  if (!rxQueue || len != (int)sizeof(Packet)) {
    return;
  }

  Packet p;
  memcpy(&p, data, sizeof(p));

  if (p.magic != MAGIC ||
      p.role != (IS_PIP ? 2 : 1)) {
    return;
  }

  if (p.type < PK_HEARTBEAT ||
      p.type > PK_STATE) {
    return;
  }

  xQueueSend(rxQueue, &p, 0);
}

#if ESP_IDF_VERSION_MAJOR >= 5

void onReceive(
  const esp_now_recv_info_t* info,
  const uint8_t* data,
  int len
) {
  (void)info;
  enqueuePacket(data, len);
}

#else

void onReceive(
  const uint8_t* mac,
  const uint8_t* data,
  int len
) {
  (void)mac;
  enqueuePacket(data, len);
}

#endif

bool setupRadio() {

  rxQueue = xQueueCreate(16, sizeof(Packet));

  if (!rxQueue) return false;

  WiFi.persistent(false);

  if (!WiFi.mode(WIFI_STA)) {
    return false;
  }

  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);
  WiFi.setSleep(false);

  delay(100);

  if (esp_wifi_set_channel(
        CHANNEL,
        WIFI_SECOND_CHAN_NONE
      ) != ESP_OK) {
    return false;
  }

  if (esp_now_init() != ESP_OK) {
    return false;
  }

  esp_now_peer_info_t peer = {};

  memcpy(peer.peer_addr, BROADCAST_MAC, 6);

  peer.channel = CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    return false;
  }

  return esp_now_register_recv_cb(onReceive) == ESP_OK;
}

bool linked(uint32_t now) {

  return radioOK &&
         seenPeer &&
         (now - peerSeen < 4000UL);
}

Packet makePacket(uint8_t type) {

  Packet p = {};

  p.magic = MAGIC;
  p.boot = bootId;
  p.seq = ++seq;
  p.role = ROLE;
  p.type = type;
  p.state = focus;
  p.total = totalMs;
  p.remaining = remainingMs;

  return p;
}

void transmit(const Packet& p) {

  if (!radioOK) return;

  esp_err_t result = esp_now_send(
    BROADCAST_MAC,
    reinterpret_cast<const uint8_t*>(&p),
    sizeof(p)
  );

  if (result != ESP_OK) {
    Serial.printf(
      "ESP-NOW send error: %d\n",
      (int)result
    );
  }
}

void sendEvent(const Packet& p) {

  if (!radioOK) return;

  transmit(p);

  // Retry important messages twice.
  for (int i = 0; i < 4; i++) {

    if (retries[i].left == 0) {

      retries[i].packet = p;
      retries[i].due = millis() + 120UL;
      retries[i].left = 2;

      return;
    }
  }
}

void serviceRetries(uint32_t now) {

  for (int i = 0; i < 4; i++) {

    if (retries[i].left &&
        (int32_t)(now - retries[i].due) >= 0) {

      transmit(retries[i].packet);

      retries[i].left--;
      retries[i].due = now + 120UL;
    }
  }
}

// ========================================
// PERSONALITY AND SOUND
// ========================================

void beep(int hz, int ms) {
  M5.Speaker.tone(hz, ms);
}

void say(
  const char* text,
  FaceMood face,
  uint32_t now,
  uint32_t duration
) {
  message = text;
  mood = face;
  messageAt = now;
  messageFor = duration;
}

bool reacting(uint32_t now) {
  return message &&
         now - messageAt < messageFor;
}

// ========================================
// SHARED FOCUS TIMER
// ========================================

void sendState() {

  // PIP manages the shared timer.
  if (IS_PIP) {
    transmit(makePacket(PK_STATE));
  }
}

void applyFocus(
  FocusState next,
  uint32_t total,
  uint32_t left,
  uint32_t now
) {

  FocusState previous = focus;

  focus = next;
  totalMs = total;
  remainingMs = left;
  lastTick = now;

  if (previous == next) return;

  if (next == LINK_RUNNING) {

    say(
      IS_PIP
        ? "We've got this!"
        : "No procrastinating.",
      LINK_NORMAL,
      now
    );

    beep(IS_PIP ? 784 : 330, 130);

  } else if (next == LINK_PAUSED) {

    say(
      IS_PIP
        ? "Take your time."
        : "Seriously?",
      LINK_NORMAL,
      now
    );

    beep(IS_PIP ? 440 : 220, 120);

  } else if (next == LINK_COMPLETE) {

    finishedAt = now;
    celebrationNote = 0;

    say(
      IS_PIP
        ? "You did it!"
        : "Fine. Good job.",
      IS_PIP ? LINK_EXCITED : LINK_SHY,
      now,
      6000
    );

  } else {

    celebrationNote = 4;

    say(
      IS_PIP
        ? "Ready when you are!"
        : "Finally. A break.",
      LINK_NORMAL,
      now
    );

    beep(440, 80);
  }
}

void updateFocus(uint32_t now) {

  uint32_t elapsed = now - lastTick;
  lastTick = now;

  if (focus != LINK_RUNNING) return;

  if (elapsed >= remainingMs) {

    remainingMs = 0;

    if (IS_PIP) {

      applyFocus(
        LINK_COMPLETE,
        totalMs,
        0,
        now
      );

      sendState();
    }

  } else {

    remainingMs -= elapsed;
  }
}

void controlFocus(uint8_t button, uint32_t now) {

  if (!IS_PIP) return;

  updateFocus(now);

  // BUTTON B: Start / Pause / Resume
  if (button == 2) {

    if (focus == LINK_IDLE ||
        focus == LINK_COMPLETE) {

      applyFocus(
        LINK_RUNNING,
        FOCUS_MS,
        FOCUS_MS,
        now
      );

    } else if (focus == LINK_RUNNING) {

      applyFocus(
        LINK_PAUSED,
        totalMs,
        remainingMs,
        now
      );

    } else if (focus == LINK_PAUSED) {

      applyFocus(
        LINK_RUNNING,
        totalMs,
        remainingMs,
        now
      );
    }

  // BUTTON C: Demo / Reset
  } else if (button == 3) {

    if (focus == LINK_IDLE ||
        focus == LINK_COMPLETE) {

      applyFocus(
        LINK_RUNNING,
        DEMO_MS,
        DEMO_MS,
        now
      );

    } else {

      applyFocus(
        LINK_IDLE,
        FOCUS_MS,
        FOCUS_MS,
        now
      );
    }
  }

  sendState();
}

void requestFocus(uint8_t button, uint32_t now) {

  if (IS_PIP) {
    controlFocus(button, now);
    return;
  }

  if (!linked(now)) {

    say(
      "Find PIP first.",
      LINK_ANNOYED,
      now
    );

    beep(220, 120);

    return;
  }

  Packet p = makePacket(PK_BUTTON);

  p.button = button;

  sendEvent(p);

  say(
    "Asking PIP...",
    LINK_NORMAL,
    now
  );

  beep(330, 80);
}

// ========================================
// CONVERSATIONS
// ========================================

void greet(uint32_t now) {

  if (!radioOK) {

    say(
      "Radio unavailable.",
      LINK_NORMAL,
      now
    );

    return;
  }

  Packet p = makePacket(PK_HELLO);

  greetingSeq = p.seq;
  greetingAt = now;

  sendEvent(p);

  say(
    IS_PIP
      ? "Hi, GRUMP!"
      : "Hey, PIP.",
    IS_PIP ? LINK_EXCITED : LINK_NORMAL,
    now,
    4000
  );

  beep(IS_PIP ? 880 : 330, 100);
}

bool validState(const Packet& p) {

  return p.state <= LINK_COMPLETE &&
         (p.total == FOCUS_MS ||
          p.total == DEMO_MS) &&
         p.remaining <= p.total &&
         (p.state != LINK_COMPLETE ||
          p.remaining == 0);
}

void handlePacket(const Packet& p, uint32_t now) {

  // Identify the other companion.
  if (!seenPeer || p.boot != peerBoot) {

    peerBoot = p.boot;
    lastEventSeq = 0;
    lastStateSeq = 0;
  }

  seenPeer = true;
  peerSeen = now;

  if (p.type == PK_HEARTBEAT) return;

  // Synchronize timer.
  if (p.type == PK_STATE) {

    if (IS_PIP ||
        !validState(p) ||
        p.seq <= lastStateSeq) {
      return;
    }

    lastStateSeq = p.seq;

    applyFocus(
      (FocusState)p.state,
      p.total,
      p.remaining,
      now
    );

    return;
  }

  // Ignore duplicate messages.
  if (p.seq <= lastEventSeq) return;

  lastEventSeq = p.seq;

  // Receive greeting.
  if (p.type == PK_HELLO) {

    say(
      IS_PIP
        ? "GRUMP said hi!"
        : "PIP says hello...",
      IS_PIP ? LINK_EXCITED : LINK_ANNOYED,
      now,
      4200
    );

    beep(IS_PIP ? 1047 : 180, 160);

    replyPending = true;
    replyAt = now + 850UL;
    replyTo = p.seq;

  // Receive response.
  } else if (p.type == PK_REPLY) {

    if (greetingSeq &&
        p.reference == greetingSeq) {

      greetingSeq = 0;

      say(
        IS_PIP
          ? "He said hi back!"
          : "Too much happiness.",
        IS_PIP ? LINK_EXCITED : LINK_SHY,
        now,
        4200
      );

      beep(IS_PIP ? 1319 : 440, 190);
    }

  // Receive remote timer control.
  } else if (p.type == PK_BUTTON && IS_PIP) {

    if (p.button == 2 || p.button == 3) {

      controlFocus(p.button, now);
    }
  }
}

void serviceRadio(uint32_t now) {

  if (!radioOK) return;

  Packet p;

  for (
    int i = 0;
    i < 16 &&
    xQueueReceive(rxQueue, &p, 0) == pdTRUE;
    i++
  ) {
    handlePacket(p, millis());
  }

  now = millis();

  // Automatically reply after a short delay.
  if (replyPending &&
      (int32_t)(now - replyAt) >= 0) {

    replyPending = false;

    Packet reply = makePacket(PK_REPLY);

    reply.reference = replyTo;

    sendEvent(reply);

    say(
      IS_PIP
        ? "Hi, GRUMP!!"
        : "Ugh. Hi, PIP.",
      IS_PIP ? LINK_EXCITED : LINK_SHY,
      now,
      4000
    );

    beep(IS_PIP ? 880 : 290, 160);
  }

  // Greeting timeout.
  if (greetingSeq &&
      now - greetingAt >= 4000UL) {

    greetingSeq = 0;

    say(
      "No reply yet.",
      LINK_NORMAL,
      now
    );
  }

  serviceRetries(now);

  // Send connection status periodically.
  if (now - lastHeartbeat >= 800UL) {

    lastHeartbeat = now;

    if (IS_PIP) {
      sendState();
    } else {
      transmit(makePacket(PK_HEARTBEAT));
    }
  }
}

// ========================================
// CELEBRATION MELODY
// ========================================

void serviceCelebration(uint32_t now) {

  if (focus != LINK_COMPLETE ||
      celebrationNote >= 4) {
    return;
  }

  const int happy[] = {
    523, 659, 784, 1047
  };

  const int grumpy[] = {
    262, 330, 392, 523
  };

  if (now - finishedAt >=
      200UL * celebrationNote) {

    beep(
      IS_PIP
        ? happy[celebrationNote]
        : grumpy[celebrationNote],
      celebrationNote == 3 ? 300 : 150
    );

    celebrationNote++;
  }
}

// ========================================
// DISPLAY HELPERS
// ========================================

void centerText(
  const char* text,
  int x,
  int y,
  int size,
  uint16_t color
) {

  canvas.setTextSize(size);
  canvas.setTextColor(color);

  canvas.setCursor(
    x - canvas.textWidth(text) / 2,
    y
  );

  canvas.print(text);
}

void leftText(
  const char* text,
  int x,
  int y,
  int size,
  uint16_t color
) {

  canvas.setTextSize(size);
  canvas.setTextColor(color);
  canvas.setCursor(x, y);
  canvas.print(text);
}

// ========================================
// ANIMATED PERSONALITIES
// ========================================

void drawFace(
  int cx,
  int cy,
  bool small,
  uint32_t now
) {

  bool active = reacting(now);

  FaceMood face = active
    ? mood
    : LINK_NORMAL;

  bool friendly =
    IS_PIP ||
    face == LINK_SHY ||
    focus == LINK_COMPLETE;

  int gap = small ? 25 : 52;
  int eyeW = small ? 29 : 56;
  int eyeH = small ? 38 : 56;

  int blink =
    (now % 3600UL < 120UL) ||
    focus == LINK_PAUSED;

  int bob = (int)(
    sin(
      now /
      (face == LINK_EXCITED ? 150.0 : 450.0)
    ) *
    (face == LINK_EXCITED ? 4 : 2)
  );

  uint16_t color =
    focus == LINK_PAUSED
      ? AMBER_INK
      : ((!IS_PIP && face == LINK_SHY)
          ? PINK_INK
          : INK);

  int mouthHalf = small ? 22 : 37;

  int mouthY = cy + (small ? 34 : 48);

  int h = blink
    ? 6
    : (friendly
        ? eyeH
        : (small ? 12 : 19));

  if (face == LINK_EXCITED && !blink) {
    h += small ? 4 : 8;
  }

  // Eyes
  for (int side = -1; side <= 1; side += 2) {

    int ex =
      cx + side * gap - eyeW / 2;

    canvas.fillRoundRect(
      ex,
      cy - h / 2 + bob,
      eyeW,
      h,
      friendly ? h / 3 : 3,
      color
    );

    // GRUMP eyebrows
    if (!friendly && !blink) {

      int slope = small ? 8 : 17;

      int y = cy - (small ? 17 : 24);

      for (int w = 0;
           w < (small ? 3 : 5);
           w++) {

        canvas.drawLine(
          ex - 2,
          y + (side == -1 ? 0 : slope) + w,
          ex + eyeW + 2,
          y + (side == -1 ? slope : 0) + w,
          color
        );
      }
    }
  }

  // Mouth
  if (focus == LINK_PAUSED) {

    canvas.fillRoundRect(
      cx - 12,
      mouthY,
      24,
      5,
      2,
      color
    );

  } else {

    for (int x = -mouthHalf;
         x <= mouthHalf;
         x++) {

      float ratio =
        (float)x / mouthHalf;

      int curve = (int)(
        (small ? 11 : 17) *
        (1.0f - ratio * ratio)
      );

      int y = mouthY +
        (friendly ? curve : -curve);

      canvas.fillCircle(
        cx + x,
        y,
        small ? 2 : 3,
        color
      );
    }
  }

  // Blushing cheeks
  if ((face == LINK_EXCITED && IS_PIP) ||
      face == LINK_SHY) {

    int cheek = small ? 42 : 93;

    canvas.fillCircle(
      cx - cheek,
      mouthY - 8,
      small ? 4 : 7,
      PINK_INK
    );

    canvas.fillCircle(
      cx + cheek,
      mouthY - 8,
      small ? 4 : 7,
      PINK_INK
    );
  }
}

// ========================================
// MAIN SCREEN
// ========================================

void drawScreen(uint32_t now) {

  canvas.fillScreen(BG_INK);

  leftText(NAME, 14, 13, 2, INK);

  const char* status =
    !radioOK
      ? "RADIO ERROR"
      : linked(now)
        ? "LINKED"
        : "SEARCHING";

  uint16_t statusColor =
    linked(now) ? 0x87F0 : AMBER_INK;

  canvas.setTextSize(1);

  int sw = canvas.textWidth(status);

  canvas.fillCircle(
    299 - sw - 8,
    19,
    3,
    statusColor
  );

  canvas.setTextColor(statusColor);
  canvas.setCursor(299 - sw, 15);
  canvas.print(status);

  canvas.drawFastHLine(
    14, 38, 292, DIM_INK
  );

  // ======================================
  // IDLE / CONVERSATION MODE
  // ======================================

  if (focus == LINK_IDLE) {

    drawFace(160, 91, false, now);

    const char* line =
      reacting(now)
        ? message
        : linked(now)
          ? (IS_PIP
              ? "GRUMP is nearby!"
              : "Oh great. It's PIP.")
          : (IS_PIP
              ? "Waiting for GRUMP..."
              : "Where's PIP?");

    centerText(
      line, 160, 180, 2, INK
    );

  // ======================================
  // SHARED FOCUS MODE
  // ======================================

  } else {

    drawFace(64, 91, true, now);

    const char* timerLabel =
      focus == LINK_PAUSED
        ? "PAUSED"
        : focus == LINK_COMPLETE
          ? "COMPLETE"
          : totalMs == DEMO_MS
            ? "10-SECOND DEMO"
            : "FOCUS TOGETHER";

    uint16_t color =
      focus == LINK_PAUSED
        ? AMBER_INK
        : INK;

    centerText(
      timerLabel,
      219, 53, 1, color
    );

    unsigned long s =
      (remainingMs + 999UL) / 1000UL;

    char text[12];

    snprintf(
      text,
      sizeof(text),
      "%02lu:%02lu",
      s / 60UL,
      s % 60UL
    );

    centerText(
      text,
      219, 78, 5, WHITE_INK
    );

    const char* line =
      reacting(now)
        ? message
        : focus == LINK_COMPLETE
          ? (IS_PIP
              ? "Great work!"
              : "Fine. Good job.")
          : focus == LINK_PAUSED
            ? (IS_PIP
                ? "Take your time."
                : "Seriously?")
            : (IS_PIP
                ? "One thing at a time."
                : "Back to work.");

    centerText(
      line,
      160, 153, 2, color
    );

    // Progress bar
    const int barX = 18;
    const int barY = 181;
    const int barW = 284;

    canvas.fillRoundRect(
      barX,
      barY,
      barW,
      9,
      4,
      DIM_INK
    );

    int fill =
      focus == LINK_COMPLETE
        ? barW
        : (int)(
            (float)remainingMs /
            totalMs *
            barW
          );

    if (fill >= 8) {

      canvas.fillRoundRect(
        barX,
        barY,
        fill,
        9,
        4,
        color
      );

    } else if (fill > 0) {

      canvas.fillRect(
        barX,
        barY,
        fill,
        9,
        color
      );
    }
  }

  // ======================================
  // BUTTON NAVIGATION
  // ======================================

  canvas.drawFastHLine(
    14, 207, 292, DIM_INK
  );

  centerText(
    "A: Hello",
    53, 220, 1, MUTED_INK
  );

  const char* b =
    focus == LINK_RUNNING
      ? "B: Pause"
      : focus == LINK_PAUSED
        ? "B: Resume"
        : "B: 25 min";

  const char* c =
    focus == LINK_RUNNING ||
    focus == LINK_PAUSED
      ? "C: Reset"
      : "C: 10 sec";

  centerText(
    b, 160, 220, 1, MUTED_INK
  );

  centerText(
    c, 267, 220, 1, MUTED_INK
  );

  canvas.pushSprite(0, 0);
}

// ========================================
// RGB LIGHTING
// ========================================

void drawLights(uint32_t now) {

  int glow =
    90 + (int)(45 * sin(now / 420.0));

  bool celebrate =
    focus == LINK_COMPLETE &&
    now - finishedAt < 6000UL;

  bool flash =
    reacting(now) &&
    mood != LINK_NORMAL &&
    now - messageAt < 1300UL;

  int active =
    (focus == LINK_RUNNING ||
     focus == LINK_PAUSED)
      ? (int)(
          (remainingMs * 10UL +
           totalMs - 1UL) /
          totalMs
        )
      : 10;

  for (int i = 0; i < 10; i++) {

    uint32_t c = 0;

    // Rainbow celebration.
    if (celebrate) {

      c = leds.ColorHSV(
        (uint16_t)(
          i * 6553UL + now * 22UL
        ),
        230,
        160
      );

    // Wireless message reaction.
    } else if (flash) {

      int v =
        ((i + now / 110UL) % 5 == 0)
          ? 230
          : 85;

      c = IS_PIP
        ? leds.Color(0, v, v / 3)
        : leds.Color(
            v,
            0,
            mood == LINK_SHY ? v / 2 : 0
          );

    // Normal breathing / timer progress.
    } else {

      int rank =
        i < 5
          ? i * 2
          : (9 - i) * 2 + 1;

      if (rank < active) {

        if (focus == LINK_PAUSED) {

          c = leds.Color(
            glow,
            glow / 3,
            0
          );

        } else {

          c = IS_PIP
            ? leds.Color(0, glow, glow / 4)
            : leds.Color(glow, 10, 0);
        }
      }
    }

    leds.setPixelColor(i, c);
  }

  leds.show();
}

// ========================================
// SETUP
// ========================================

void setup() {

  auto cfg = M5.config();

  M5.begin(cfg);

  Serial.begin(115200);

  // Previously tested FIRE orientation.
  M5.Display.setRotation(0);

  if (M5.Display.width() != 320 ||
      M5.Display.height() != 240) {

    M5.Display.setRotation(1);
  }

  M5.Display.setBrightness(150);

  M5.Speaker.setVolume(85);

  canvas.setColorDepth(8);

  canvas.createSprite(320, 240);

  // RGB strips
  leds.begin();

  // Reduced brightness to conserve power
  // while wireless communication is active.
  leds.setBrightness(55);

  leds.clear();
  leds.show();

  // Unique ID for this boot.
  bootId = esp_random();

  if (!bootId) bootId = 1;

  // Start wireless communication.
  radioOK = setupRadio();

  Serial.printf(
    "%s ESP-NOW: %s\n",
    NAME,
    radioOK ? "ready" : "FAILED"
  );

  uint32_t now = millis();

  lastTick = now;
  lastHeartbeat = now - 800UL;

  drawScreen(now);
  drawLights(now);

  beep(IS_PIP ? 784 : 262, 140);
}

// ========================================
// MAIN LOOP
// ========================================

void loop() {

  M5.update();

  uint32_t now = millis();

  updateFocus(now);
  serviceRadio(now);

  now = millis();

  // BUTTON A: Talk to companion.
  if (M5.BtnA.wasPressed()) {

    greet(now);

  // BUTTON B: Shared focus timer.
  } else if (M5.BtnB.wasPressed()) {

    requestFocus(2, now);

  // BUTTON C: Demo timer / reset.
  } else if (M5.BtnC.wasPressed()) {

    requestFocus(3, now);
  }

  serviceCelebration(now);

  // Refresh animation at 25 FPS.
  if (now - lastFrame >= 40UL) {

    lastFrame = now;

    drawScreen(now);
    drawLights(now);
  }

  delay(5);
}

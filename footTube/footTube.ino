#include <HijelHID_BLEKeyboard.h>

HijelHID_BLEKeyboard keyboard("footTube");

#define PIN_LEFT     5
#define PIN_CENTRE   16
#define PIN_RIGHT    26

// set to HIGH if your pedals are normally-CLOSED
#define PRESSED_LEVEL  HIGH

#define DEBOUNCE_MS    30
#define LONGPRESS_MS   500
#define MULTICLICK_MS  250
#define REPEAT_MS      300

struct Button {
    const char* name;
    uint8_t  pin;
    bool     pressed;        // debounced state (true = pressed)
    bool     pending;
    uint32_t pendingSince;
    uint32_t pressStart;
    uint32_t releaseTime;
    uint8_t  clickCount;
    bool     longFired;
    uint32_t lastRepeat;
};

Button left   = {"LEFT",   PIN_LEFT,   false, false, 0, 0, 0, 0, false, 0};
Button centre = {"CENTRE", PIN_CENTRE, false, false, 0, 0, 0, 0, false, 0};
Button right  = {"RIGHT",  PIN_RIGHT,  false, false, 0, 0, 0, 0, false, 0};

// ---------- Send helper with logging ----------
void sendKey(const char* label, uint8_t key, uint8_t mods = 0) {
    if (!keyboard.isPaired()) {
        Serial.printf("[%8lu]   SEND %-22s SKIPPED (not paired)\n", millis(), label);
        return;
    }
    Serial.printf("[%8lu]   SEND %-22s\n", millis(), label);
    if (mods) keyboard.tap(key, mods);
    else      keyboard.tap(key);
}

// ---------- Actions ----------
void actionRewind()    { sendKey("J (rewind)",         KEY_J); }
void actionPlayPause() { sendKey("K (play/pause)",     KEY_K); }
void actionForward()   { sendKey("L (forward)",        KEY_L); }
void actionSlower()    { sendKey("Shift+, (slower)",   KEY_COMMA, KEY_MOD_LSHIFT); }
void actionFaster()    { sendKey("Shift+. (faster)",   KEY_DOT,   KEY_MOD_LSHIFT); }

// ---------- Button handler ----------
void handleClick(Button &b, void (*single)(), void (*dbl)()) {
    bool raw = (digitalRead(b.pin) == PRESSED_LEVEL);
    uint32_t now = millis();

    // debounce: raw level must stay different for DEBOUNCE_MS
    if (raw != b.pressed) {
        if (!b.pending) {
            b.pending = true;
            b.pendingSince = now;
        } else if (now - b.pendingSince >= DEBOUNCE_MS) {
            b.pending = false;
            b.pressed = raw;

            if (raw) {
                b.pressStart = now;
                b.longFired  = false;
                b.lastRepeat = now;
                Serial.printf("[%8lu] %s: PRESSED\n", now, b.name);
            } else {
                Serial.printf("[%8lu] %s: RELEASED (held %lu ms%s)\n", now, b.name,
                              now - b.pressStart, b.longFired ? ", was long press" : "");
                if (!b.longFired) {
                    b.clickCount++;
                    b.releaseTime = now;
                    Serial.printf("[%8lu] %s: click count = %u\n", now, b.name, b.clickCount);
                }
            }
        }
    } else {
        if (b.pending) {
            Serial.printf("[%8lu] %s: bounce ignored\n", now, b.name);
        }
        b.pending = false;
    }

    // long press: fire once, then repeat only while held
    if (b.pressed) {
        if (!b.longFired && (now - b.pressStart >= LONGPRESS_MS)) {
            b.longFired  = true;
            b.clickCount = 0;
            b.lastRepeat = now;
            Serial.printf("[%8lu] %s: LONG PRESS started\n", now, b.name);
            if (single) single();
        } else if (b.longFired && (now - b.lastRepeat >= REPEAT_MS)) {
            b.lastRepeat = now;
            Serial.printf("[%8lu] %s: LONG PRESS repeat\n", now, b.name);
            if (single) single();
        }
    }

    // resolve single / double once the multi-click window closes
    if (!b.pressed && b.clickCount > 0 && (now - b.releaseTime >= MULTICLICK_MS)) {
        if (b.clickCount == 1) {
            Serial.printf("[%8lu] %s: SINGLE click\n", now, b.name);
            if (single) single();
        } else if (b.clickCount == 2) {
            Serial.printf("[%8lu] %s: DOUBLE click\n", now, b.name);
            if (dbl) dbl();
        } else {
            Serial.printf("[%8lu] %s: %u clicks (ignored)\n", now, b.name, b.clickCount);
        }
        b.clickCount = 0;
    }
}

// ---------- Periodic status (connection + raw pin levels) ----------
void printStatus() {
    static uint32_t last = 0;
    static bool lastPaired = false;
    uint32_t now = millis();

    bool paired = keyboard.isPaired();
    if (paired != lastPaired) {
        lastPaired = paired;
        Serial.printf("[%8lu] BLE: %s\n", now, paired ? "PAIRED" : "NOT paired");
    }

    if (now - last >= 2000) {
        last = now;
        Serial.printf("[%8lu] status | paired=%d | raw pins L:%d C:%d R:%d (idle should be %d)\n",
                      now, paired,
                      digitalRead(PIN_LEFT), digitalRead(PIN_CENTRE), digitalRead(PIN_RIGHT),
                      PRESSED_LEVEL == LOW ? 1 : 0);
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== footTube starting ===");

    pinMode(PIN_LEFT,   INPUT_PULLUP);
    pinMode(PIN_CENTRE, INPUT_PULLUP);
    pinMode(PIN_RIGHT,  INPUT_PULLUP);

    keyboard.setLogLevel(HIDLogLevel::Normal);
    keyboard.begin();
    Serial.println("BLE started, waiting for pairing...");
}

void loop() {
    handleClick(left,   actionRewind,    actionSlower);
    handleClick(centre, actionPlayPause, nullptr);
    handleClick(right,  actionForward,   actionFaster);
    printStatus();
}
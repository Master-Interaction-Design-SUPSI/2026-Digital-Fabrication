#include <HijelHID_BLEKeyboard.h>
#include <ESP32Encoder.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Rewind");

// ---------- Pins ----------
// Grove ports: yellow = signal, white = unused, black = GND
#define PIN_NEXT      5    // next:          G5 (G4 unused)
#define PIN_PLAY      16   // play/pause:    G16 (G17 unused)
#define PIN_PREV      26   // previous:      G25 (G26 unused) — moved off G2 (strapping pin)
#define PIN_ENC_A     21   // volume wheel:  G21
#define PIN_ENC_B     22   // volume wheel:  G22

// ---------- Encoder ----------
ESP32Encoder encVol;

int64_t lastVol = 0;

// ---------- Buttons state ----------
bool lastNext = false;
bool lastPlay = false;
bool lastPrev = false;

// ---------- Helpers ----------
// rising-edge detector with simple debounce
bool edge(uint8_t pin, bool &last) {
    bool v = (digitalRead(pin) == LOW);   // buttons to GND
    if (v != last) {
        delay(20);
        v = (digitalRead(pin) == LOW);
        if (v != last) {
            bool was = last;
            last = v;
            return (v && !was);           // pressed edge only
        }
    }
    return false;
}

void setup() {
    Serial.begin(115200);

    // Buttons
    pinMode(PIN_NEXT, INPUT_PULLUP);
    pinMode(PIN_PLAY, INPUT_PULLUP);
    pinMode(PIN_PREV, INPUT_PULLUP);

    // Encoder (hardware quadrature, internal pullups)
    ESP32Encoder::useInternalWeakPullResistors = puType::up;

    encVol.attachFullQuad(PIN_ENC_A, PIN_ENC_B);

    encVol.clearCount();
    lastVol = 0;

    // BLE — media keys (consumer control) for iOS; layout is irrelevant
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {

    // --- Volume wheel: full quad = 4 counts per detent, divide by 4
    //     for exactly one media key per click ---
    int64_t c = encVol.getCount() / 4;
    while (c > lastVol) { keyboard.tap(MEDIA_VOLUME_UP);   lastVol++; }  // CW
    while (c < lastVol) { keyboard.tap(MEDIA_VOLUME_DOWN); lastVol--; }  // CCW

    // --- Next track ---
    if (edge(PIN_NEXT, lastNext)) {
        keyboard.tap(MEDIA_NEXT_TRACK);
    }

    // --- Play / pause (single button, iOS toggles) ---
    if (edge(PIN_PLAY, lastPlay)) {
        keyboard.tap(MEDIA_PLAY_PAUSE);
    }

    // --- Previous track ---
    if (edge(PIN_PREV, lastPrev)) {
        keyboard.tap(MEDIA_PREV_TRACK);
    }
}
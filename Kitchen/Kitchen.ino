#include <HijelHID_BLEKeyboard.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Kitchen");

// ---------- Pins ----------
// Grove ports: yellow = signal, white = unused, black = GND
#define PIN_NEXT      5    // next:          G5 (G4 unused)
#define PIN_PLAY      16   // play/pause:    G16 (G17 unused)
#define PIN_PREV      26   // previous:      G25 (G26 unused) — moved off G2 (strapping pin)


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

    // BLE — media keys (consumer control) for iOS; layout is irrelevant
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {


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
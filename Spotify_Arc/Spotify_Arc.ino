#include <HijelHID_BLEKeyboard.h>
#include <ESP32Encoder.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Spotify-Arc");   // <-- rename if needed

// ----------- BLE Keyboard layout ---------
//#define KEYBOARD_LAYOUT   HIDLayout_German_Mac

// ---------- Pins ----------
#define PIN_VOL_A      32     // volume encoder, CW
#define PIN_VOL_B      33     // volume encoder, CCW
#define PIN_PLAY       26     // play/pause, G25/G26 plug
#define PIN_PREV       27     // segment 1, G14/G27 plug
#define PIN_NEXT       13     // segment 2, G12/G13 plug
#define PIN_LIKE       19     // segment 3, G18/G19 plug

// ---------- Encoder ----------
ESP32Encoder encVol;

int64_t lastVol = 0;

// ---------- Buttons state ----------
bool lastPlay  = false;
bool lastPrev  = false;
bool lastNext  = false;
bool lastLike  = false;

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
    pinMode(PIN_PLAY, INPUT_PULLUP);
    pinMode(PIN_PREV, INPUT_PULLUP);
    pinMode(PIN_NEXT, INPUT_PULLUP);
    pinMode(PIN_LIKE, INPUT_PULLUP);

    // Encoder (hardware quadrature, internal pullups)
    ESP32Encoder::useInternalWeakPullResistors = puType::up;

    encVol.attachFullQuad(PIN_VOL_A, PIN_VOL_B);

    encVol.clearCount();
    lastVol = 0;

    // BLE
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {

    // --- Volume encoder: full quad = 4 counts per detent,
    //     one media key per 3 detents => divide by 12 ---
    int64_t c = encVol.getCount() / 12;
    while (c > lastVol) { keyboard.tap(MEDIA_VOLUME_UP);   lastVol++; }  // CW
    while (c < lastVol) { keyboard.tap(MEDIA_VOLUME_DOWN); lastVol--; }  // CCW

    // --- Core: play/pause on press ---
    if (edge(PIN_PLAY, lastPlay)) {
        keyboard.tap(MEDIA_PLAY_PAUSE);
    }

    // --- Segment 1: previous track on press ---
    if (edge(PIN_PREV, lastPrev)) {
        keyboard.tap(MEDIA_PREV_TRACK);
    }

    // --- Segment 2: next track on press ---
    if (edge(PIN_NEXT, lastNext)) {
        keyboard.tap(MEDIA_NEXT_TRACK);
    }

    // --- Segment 3: Like = Option + Shift + B on press ---
    if (edge(PIN_LIKE, lastLike)) {
        keyboard.press(KEY_LALT);
        keyboard.press(KEY_LSHIFT);
        delay(30);
        keyboard.tap(KEY_B);
        keyboard.release(KEY_LSHIFT);
        keyboard.release(KEY_LALT);
    }
}
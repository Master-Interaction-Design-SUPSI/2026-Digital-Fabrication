#include <HijelHID_BLEKeyboard.h>
#include <ESP32Encoder.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Scatto");

// ----------- BLE Keyboard layout ---------
//#define KEYBOARD_LAYOUT   HIDLayout_German_Mac

// ---------- Pins ----------
#define PIN_ENC_A     22
#define PIN_ENC_B     21
#define PIN_PHOTO     35
#define PIN_VIDEO     19
#define PIN_FILTER    16

// ---------- Encoder ----------
ESP32Encoder encZoom;

int64_t lastZoom = 0;

// ---------- Buttons state ----------
bool lastPhoto  = false;
bool lastVideo  = false;
bool lastFilter = false;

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
    pinMode(PIN_PHOTO,  INPUT_PULLUP);
    pinMode(PIN_VIDEO,  INPUT_PULLUP);
    pinMode(PIN_FILTER, INPUT_PULLUP);

    // Encoder (hardware quadrature, internal pullups)
    ESP32Encoder::useInternalWeakPullResistors = puType::up;

    encZoom.attachFullQuad(PIN_ENC_A, PIN_ENC_B);

    encZoom.clearCount();
    lastZoom = 0;

    // BLE
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {

    // --- Encoder: full quad = 4 counts per detent, so divide by 4
    //     to get exactly one keystroke per click ---
    int64_t c = encZoom.getCount() / 4;
    while (c > lastZoom) { keyboard.tap(KEY_KP_PLUS); lastZoom++; }   // CW  = '+'
    while (c < lastZoom) { keyboard.tap(KEY_KP_MINUS); lastZoom--; }   // CCW = '-'

    // --- Photo: Space on press ---
    if (edge(PIN_PHOTO, lastPhoto)) {
        keyboard.tap(KEY_SPACE);
    }

    // --- Video: 'V' on press ---
    if (edge(PIN_VIDEO, lastVideo)) {
        keyboard.tap(KEY_V);
    }

    // --- Filter: 'F' on press ---
    if (edge(PIN_FILTER, lastFilter)) {
        keyboard.tap(KEY_F);
    }
}
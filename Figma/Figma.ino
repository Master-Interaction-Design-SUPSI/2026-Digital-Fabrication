#include <HijelHID_BLEKeyboard.h>
#include <ESP32Encoder.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Figma");   // <-- rename if the group has another name

// ----------- BLE Keyboard layout ---------
//#define KEYBOARD_LAYOUT   HIDLayout_German_Mac

// ---------- Pins ----------
#define PIN_TEXT_A      2     // text-size encoder, CW
#define PIN_TEXT_B     15     // text-size encoder, CCW
#define PIN_ZOOM_A     27     // zoom encoder, CW
#define PIN_ZOOM_B     14     // zoom encoder, CCW
#define PIN_CREATE     19     // Cmd+Option+K
#define PIN_COMMENT    13     // 'C'
#define PIN_DUPLICATE  33     // Cmd+D

// ---------- Encoders ----------
ESP32Encoder encText;
ESP32Encoder encZoom;

int64_t lastText  = 0;
int64_t lastZoom  = 0;

// ---------- Buttons state ----------
bool lastCreate    = false;
bool lastComment   = false;
bool lastDuplicate = false;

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
    pinMode(PIN_CREATE,    INPUT_PULLUP);
    pinMode(PIN_COMMENT,   INPUT_PULLUP);
    pinMode(PIN_DUPLICATE, INPUT_PULLUP);

    // Encoders (hardware quadrature, internal pullups)
    ESP32Encoder::useInternalWeakPullResistors = puType::up;

    encText.attachFullQuad(PIN_TEXT_A, PIN_TEXT_B);
    encZoom.attachFullQuad(PIN_ZOOM_A, PIN_ZOOM_B);

    encText.clearCount();
    encZoom.clearCount();
    lastText = lastZoom = 0;

    // BLE
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {

    // --- Text size encoder: Cmd+Shift+'>' CW, Cmd+Shift+'<' CCW ---
    int64_t c = encText.getCount() / 4;
    while (c > lastText) {
        keyboard.press(KEY_LGUI);
        keyboard.press(KEY_LSHIFT);
        delay(30);
        keyboard.tap(KEY_DOT);   // Shift+. = '>'
        keyboard.release(KEY_LSHIFT);
        keyboard.release(KEY_LGUI);
        lastText++;
    }
    while (c < lastText) {
        keyboard.press(KEY_LGUI);
        keyboard.press(KEY_LSHIFT);
        delay(30);
        keyboard.tap(KEY_COMMA);    // Shift+, = '<'
        keyboard.release(KEY_LSHIFT);
        keyboard.release(KEY_LGUI);
        lastText--;
    }

    // --- Zoom encoder: '+' CW, '-' CCW ---
    c = encZoom.getCount() / 4;
    while (c > lastZoom) { keyboard.tap(KEY_MINUS); lastZoom++; }
    while (c < lastZoom) { keyboard.tap(KEY_EQUAL); lastZoom--; }

    // --- Create component: Cmd+Option+K on press ---
    if (edge(PIN_CREATE, lastCreate)) {
        keyboard.press(KEY_LGUI);
        keyboard.press(KEY_LALT);
        delay(30);
        keyboard.tap(KEY_K);
        keyboard.release(KEY_LALT);
        keyboard.release(KEY_LGUI);
    }

    // --- Comment: 'C' on press ---
    if (edge(PIN_COMMENT, lastComment)) {
        keyboard.tap(KEY_C);
    }

    // --- Duplicate: Cmd+D on press ---
    if (edge(PIN_DUPLICATE, lastDuplicate)) {
        keyboard.press(KEY_LGUI);
        delay(30);
        keyboard.tap(KEY_D);
        keyboard.release(KEY_LGUI);
    }
}
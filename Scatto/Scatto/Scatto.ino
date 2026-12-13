// Scatto

#include <HijelHID_BLEKeyboard.h>
#include <ESP32Encoder.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Scatto");

// ----------- BLE Keyboard layout ---------
//#define KEYBOARD_LAYOUT   HIDLayout_German_Mac

// ---------- Pins ----------
#define PIN_PHOTO    2
#define PIN_VIDEO    16
#define PIN_FILTER     13
#define PIN_ZOOM_IN     19
#define PIN_ZOOM_OUT    18

// ---------- Encoders ----------
ESP32Encoder encZoom;

int64_t lastZoom = 0;

// ---------- Buttons state ----------
bool lastPhoto = false;
bool lastVideo = false;
bool lastFilter   = false;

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
    pinMode(PIN_PHOTO, INPUT_PULLUP);
    pinMode(PIN_VIDEO, INPUT_PULLUP);
    pinMode(PIN_FILTER,   INPUT_PULLUP);

    // Encoders (hardware quadrature, internal pullups)
    ESP32Encoder::useInternalWeakPullResistors = puType::up;

    encZoom.attachFullQuad(PIN_ZOOM_IN, PIN_ZOOM_OUT);


    encZoom.clearCount();
    lastZoom = 0;

    // BLE
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {

    // --- Encoders: full quad = 4 counts per detent, so divide by 4
    //     to get exactly one keystroke per click ---
    int64_t c = encZoom.getCount() / 4;
    while (c > lastLens) { keyboard.tap(KEY_KP_PLUS);   lastLens++; }
    while (c < lastLens) { keyboard.tap(KEY_KP_MINUS); lastLens--; }

    // --- Shutter: 'P' on press ---
    if (edge(PIN_SHUTTER, lastShutter)) {
        keyboard.tap(KEY_P);
    }

    // --- Preview: send '\' on press AND on release (hold = before view) ---
    bool v = (digitalRead(PIN_PREVIEW) == LOW);
    if (v != lastPreview) {
        delay(20);
        v = (digitalRead(PIN_PREVIEW) == LOW);
        if (v != lastPreview) {
            keyboard.tap(KEY_BACKSLASH); // to check!
            lastPreview = v;
        }
    }

    // --- Trash: Cmd+Z on press (modifier first, hold, then key) ---
    if (edge(PIN_TRASH, lastTrash)) {
        Serial.println("Trash button pressed");
        keyboard.press(KEY_LGUI);     // hold Cmd down
        delay(30);               // let the host register the modifier
        keyboard.tap(KEY_Y);          // press Z while Cmd is held (Z on swiss keyboard is Y! swapped!)
        keyboard.release(KEY_LGUI);
    }

}
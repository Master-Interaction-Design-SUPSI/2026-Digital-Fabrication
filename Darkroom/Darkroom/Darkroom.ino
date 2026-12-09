#include <HijelHID_BLEKeyboard.h>
#include <ESP32Encoder.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Darkroom");

// ----------- BLE Keyboard layout ---------
//#define KEYBOARD_LAYOUT   HIDLayout_German_Mac

// ---------- Pins ----------
#define PIN_LENS_A    32
#define PIN_LENS_B    33
#define PIN_TOP_A     19
#define PIN_TOP_B     18
#define PIN_REAR_A     4
#define PIN_REAR_B     5
#define PIN_SHUTTER   16
#define PIN_PREVIEW   26
#define PIN_TRASH     27

// ---------- Encoders ----------
ESP32Encoder encLens;
ESP32Encoder encTop;
ESP32Encoder encRear;

int64_t lastLens = 0;
int64_t lastTop  = 0;
int64_t lastRear = 0;

// ---------- Buttons state ----------
bool lastShutter = false;
bool lastPreview = false;
bool lastTrash   = false;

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
    pinMode(PIN_SHUTTER, INPUT_PULLUP);
    pinMode(PIN_PREVIEW, INPUT_PULLUP);
    pinMode(PIN_TRASH,   INPUT_PULLUP);

    // Encoders (hardware quadrature, internal pullups)
    ESP32Encoder::useInternalWeakPullResistors = puType::up;

    encLens.attachFullQuad(PIN_LENS_A, PIN_LENS_B);
    encTop.attachFullQuad (PIN_TOP_A,  PIN_TOP_B);
    encRear.attachFullQuad(PIN_REAR_A, PIN_REAR_B);

    encLens.clearCount();
    encTop.clearCount();
    encRear.clearCount();
    lastLens = lastTop = lastRear = 0;

    // BLE
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {

    // --- Encoders: full quad = 4 counts per detent, so divide by 4
    //     to get exactly one keystroke per click ---
    int64_t c = encLens.getCount() / 4;
    while (c > lastLens) { keyboard.tap(KEY_UP);   lastLens++; }
    while (c < lastLens) { keyboard.tap(KEY_DOWN); lastLens--; }

    c = encTop.getCount() / 4;
    while (c > lastTop)  { keyboard.tap(KEY_DOT);   lastTop++; }
    while (c < lastTop)  { keyboard.tap(KEY_COMMA); lastTop--; }

    c = encRear.getCount() / 4;
    while (c > lastRear) { keyboard.tap(KEY_RIGHT); lastRear++; }
    while (c < lastRear) { keyboard.tap(KEY_LEFT);  lastRear--; }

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
#include <HijelHID_BLEKeyboard.h>

// ---------- BLE keyboard ----------
HijelHID_BLEKeyboard keyboard("Spacy");

// ---------- Pins ----------
// Grove ports: yellow = signal, white = unused, black = GND
#define PIN_ONE      5    // button one:    G5
#define PIN_TWO      16   // button two:    G16
#define PIN_THREE      26   // button three:   G26


// ---------- Buttons state ----------
bool buttonOne = false;
bool buttonTwo = false;
bool buttonThree = false;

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
    pinMode(PIN_ONE, INPUT_PULLUP);
    pinMode(PIN_TWO, INPUT_PULLUP);
    pinMode(PIN_THREE, INPUT_PULLUP);

    // BLE — media keys (consumer control) for iOS; layout is irrelevant
    //keyboard.setKeyboardLayout(KEYBOARD_LAYOUT);
    keyboard.begin();
}

void loop() {


    // --- Next track ---
    if (edge(PIN_ONE, buttonOne)) {
        keyboard.tap(KEY_1);
    }

    // --- Play / pause (single button, iOS toggles) ---
    if (edge(PIN_TWO, buttonTwo)) {
        keyboard.tap(KEY_2);
    }

    // --- Previous track ---
    if (edge(PIN_THREE, buttonThree)) {
        keyboard.tap(KEY_3);
    }
}
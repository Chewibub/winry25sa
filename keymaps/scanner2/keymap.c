/* Full direct-pin scanner for Winry 25SA
 * All GPIO pins configured as inputs with pull-ups.
 * When any pin goes LOW, its name is typed out.
 */

#include QMK_KEYBOARD_H
#include "gpio.h"

typedef struct {
    pin_t pin;
    const char *name;
} pin_entry_t;

static const pin_entry_t scan_pins[] = {
    {A0,  "A0 "},
    {A1,  "A1 "},
    {A2,  "A2 "},
    {A3,  "A3 "},
    {A4,  "A4 "},
    {A5,  "A5 "},
    {A6,  "A6 "},
    {A7,  "A7 "},
    {A8,  "A8 "},
    {A9,  "A9 "},
    {A10, "A10 "},
    {A15, "A15 "},
    {B0,  "B0 "},
    {B1,  "B1 "},
    {B2,  "B2 "},
    {B3,  "B3 "},
    {B4,  "B4 "},
    {B5,  "B5 "},
    {B6,  "B6 "},
    {B7,  "B7 "},
    {B8,  "B8 "},
    {B9,  "B9 "},
    {B10, "B10 "},
    {B11, "B11 "},
    {B12, "B12 "},
    {B13, "B13 "},
    {B14, "B14 "},
    {B15, "B15 "},
    {C13, "C13 "},
    {C14, "C14 "},
    {C15, "C15 "},
    {F0,  "F0 "},
    {F1,  "F1 "},
};

#define NUM_SCAN_PINS (sizeof(scan_pins) / sizeof(scan_pins[0]))

static bool pin_was_low[NUM_SCAN_PINS] = {false};
static uint32_t last_scan_time = 0;

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO,
        KC_NO, KC_NO, KC_NO, KC_NO, KC_NO
    ),
};

static void send_string_immediate(const char *str) {
    while (*str) {
        uint8_t keycode = 0;
        bool shift = false;
        char c = *str;
        if (c >= 'a' && c <= 'z') {
            keycode = KC_A + (c - 'a');
        } else if (c >= 'A' && c <= 'Z') {
            keycode = KC_A + (c - 'A');
            shift = true;
        } else if (c >= '0' && c <= '9') {
            keycode = (c == '0') ? KC_0 : KC_1 + (c - '1');
        } else if (c == ' ') {
            keycode = KC_SPC;
        } else if (c == ':') {
            keycode = KC_SCLN;
            shift = true;
        } else if (c == '\n') {
            keycode = KC_ENT;
        }
        if (keycode) {
            if (shift) register_code(KC_LSFT);
            tap_code(keycode);
            if (shift) unregister_code(KC_LSFT);
        }
        str++;
    }
}

void keyboard_post_init_user(void) {
    for (uint8_t i = 0; i < NUM_SCAN_PINS; i++) {
        gpio_set_pin_input_high(scan_pins[i].pin);
        pin_was_low[i] = false;
    }
}

void matrix_scan_user(void) {
    if (timer_elapsed32(last_scan_time) < 100) {
        return;
    }
    last_scan_time = timer_read32();

    for (uint8_t i = 0; i < NUM_SCAN_PINS; i++) {
        bool is_low = (gpio_read_pin(scan_pins[i].pin) == 0);

        if (is_low && !pin_was_low[i]) {
            /* Pin just went LOW — key pressed */
            send_string_immediate(scan_pins[i].name);
            send_string_immediate("\n");
        }
        pin_was_low[i] = is_low;
    }
}

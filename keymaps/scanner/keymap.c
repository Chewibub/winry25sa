/* Pin scanner firmware for Winry 25SA
 * Configures all candidate GPIO pins as inputs with pull-ups.
 * When a pin transitions LOW, it types out the pin name.
 * Press each key individually and record which pins are printed.
 */

#include QMK_KEYBOARD_H
#include "gpio.h"

/* All candidate GPIO pins on STM32F072CBT6 (LQFP48)
 * Excluding: A11/A12 (USB), A13/A14 (SWD)
 * Excluding: A0,A1,A2,B2,B9 (confirmed column pins - we'll drive these)
 */
typedef struct {
    pin_t pin;
    const char *name;
} pin_entry_t;

/* Pins to scan as inputs (potential row pins) */
static const pin_entry_t scan_pins[] = {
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
    {B3,  "B3 "},
    {B4,  "B4 "},
    {B5,  "B5 "},
    {B6,  "B6 "},
    {B7,  "B7 "},
    {B8,  "B8 "},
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

/* Column pins to drive LOW one at a time */
static const pin_t col_pins[] = {A0, A1, A2, B2, B9};
static const char *col_names[] = {"c0:", "c1:", "c2:", "c3:", "c4:"};
#define NUM_COLS 5

static bool scanner_fired = false;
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
    /* Set all scan pins as inputs with pull-ups */
    for (uint8_t i = 0; i < NUM_SCAN_PINS; i++) {
        gpio_set_pin_input_high(scan_pins[i].pin);
    }
    /* Set all col pins as inputs initially (high-z) */
    for (uint8_t i = 0; i < NUM_COLS; i++) {
        gpio_set_pin_input_high(col_pins[i]);
    }
}

void matrix_scan_user(void) {
    /* Only scan every 500ms to avoid flooding */
    if (timer_elapsed32(last_scan_time) < 500) {
        return;
    }
    last_scan_time = timer_read32();

    for (uint8_t c = 0; c < NUM_COLS; c++) {
        /* Drive this column LOW */
        gpio_set_pin_output(col_pins[c]);
        gpio_write_pin_low(col_pins[c]);
        wait_us(30);

        /* Read all scan pins */
        for (uint8_t r = 0; r < NUM_SCAN_PINS; r++) {
            if (gpio_read_pin(scan_pins[r].pin) == 0) {
                /* This pin went LOW — it's connected through a key+diode */
                if (!scanner_fired) {
                    scanner_fired = true;
                    send_string_immediate(col_names[c]);
                    send_string_immediate(scan_pins[r].name);
                }
            }
        }

        /* Release column */
        gpio_set_pin_input_high(col_pins[c]);
        wait_us(30);
    }

    if (scanner_fired) {
        send_string_immediate("\n");
        scanner_fired = false;
    }
}

/* Copyright 2021 Andrzej Ressel (andrzej.ressel@gmail.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include QMK_KEYBOARD_H

enum my_layers {
    _FIRST_LAYER,
};

enum custom_keycodes {
    MS_SIDE = SAFE_RANGE,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_FIRST_LAYER] = LAYOUT(
        KC_ESC,  KC_PSLS, KC_PAST, KC_PMNS, MS_SIDE,
        QK_BOOT, KC_P8,   KC_P9,   KC_PPLS, KC_F6,
        KC_P4,   KC_P5,   KC_P6,   KC_PENT, KC_F5,
        KC_P1,   KC_P2,   KC_P3,   KC_UP,   KC_Y,
        KC_P0,   KC_PDOT, KC_LEFT, KC_DOWN, KC_RGHT
    ),
};

#define MACRO_TOTAL_RUNTIME_MS (16UL * 60UL * 1000UL)

enum {
    SECONDARY_MIN_INTERVAL_MS = 20000,
    SECONDARY_MAX_INTERVAL_MS = 35000,
    PRIMARY_MIN_INTERVAL_MS = 90000,
    PRIMARY_MAX_INTERVAL_MS = 110000,
    TAP_HOLD_MIN_MS = 105,
    TAP_HOLD_MAX_MS = 270,
    LONG_GAP_MIN_MS = 210,
    LONG_GAP_MAX_MS = 660,
};

static bool side_macro_enabled = false;
static uint32_t next_secondary_loop_time = 0;
static uint32_t next_primary_loop_time = 0;
static uint32_t macro_start_time = 0;
static uint32_t rng_state = 0;

static void seed_rng_if_needed(void) {
    if (rng_state == 0) {
        rng_state = timer_read32();
        if (rng_state == 0) {
            rng_state = 0xA341316CU;
        }
    }
}

static uint32_t random_u32(void) {
    seed_rng_if_needed();
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static uint32_t random_between(uint32_t min_ms, uint32_t max_ms) {
    if (max_ms <= min_ms) {
        return min_ms;
    }

    return min_ms + (random_u32() % (max_ms - min_ms + 1));
}

static void human_tap(uint16_t keycode, uint32_t gap_min_ms, uint32_t gap_max_ms) {
    register_code16(keycode);
    wait_ms((uint16_t)random_between(TAP_HOLD_MIN_MS, TAP_HOLD_MAX_MS));
    unregister_code16(keycode);
    wait_ms((uint16_t)random_between(gap_min_ms, gap_max_ms));
}

static void run_primary_loop(void) {
    for (uint8_t i = 0; i < 3; i++) {
        human_tap(KC_5, LONG_GAP_MIN_MS, LONG_GAP_MAX_MS);
        human_tap(KC_UP, LONG_GAP_MIN_MS, LONG_GAP_MAX_MS);
    }
}

static void run_secondary_loop(void) {
    for (uint8_t i = 0; i < 3; i++) {
        human_tap(KC_UP, LONG_GAP_MIN_MS, LONG_GAP_MAX_MS);
    }
}

static void stop_side_macro(void) {
    side_macro_enabled = false;
    next_secondary_loop_time = 0;
    next_primary_loop_time = 0;
    macro_start_time = 0;
}

static void start_side_macro(void) {
    side_macro_enabled = true;
    macro_start_time = timer_read32();

    // Run 5+up loop immediately when enabled.
    run_primary_loop();

    next_secondary_loop_time = timer_read32() + random_between(SECONDARY_MIN_INTERVAL_MS, SECONDARY_MAX_INTERVAL_MS);
    next_primary_loop_time = timer_read32() + random_between(PRIMARY_MIN_INTERVAL_MS, PRIMARY_MAX_INTERVAL_MS);
}

void matrix_scan_user(void) {
    if (!side_macro_enabled) {
        return;
    }

    if (timer_elapsed32(macro_start_time) >= MACRO_TOTAL_RUNTIME_MS) {
        stop_side_macro();
        return;
    }

    uint32_t now = timer_read32();

    // Primary takes priority — check it first.
    if ((int32_t)(now - next_primary_loop_time) >= 0) {
        run_primary_loop();
        now = timer_read32();
        next_primary_loop_time = now + random_between(PRIMARY_MIN_INTERVAL_MS, PRIMARY_MAX_INTERVAL_MS);
        // Put secondary on cooldown so it cannot fire right after primary.
        next_secondary_loop_time = now + random_between(SECONDARY_MIN_INTERVAL_MS, SECONDARY_MAX_INTERVAL_MS);
        return;
    }

    if ((int32_t)(now - next_secondary_loop_time) >= 0) {
        run_secondary_loop();
        now = timer_read32();
        next_secondary_loop_time = now + random_between(SECONDARY_MIN_INTERVAL_MS, SECONDARY_MAX_INTERVAL_MS);
    }
}

static bool is_arrow_key(uint16_t keycode) {
    return keycode == KC_UP || keycode == KC_DOWN || keycode == KC_LEFT || keycode == KC_RGHT;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed && side_macro_enabled) {
        if (keycode == MS_SIDE || is_arrow_key(keycode)) {
            stop_side_macro();
            if (keycode == MS_SIDE) {
                return false;
            }
        }
    }

    if (keycode == MS_SIDE && record->event.pressed) {
        if (side_macro_enabled) {
            stop_side_macro();
        } else {
            start_side_macro();
        }
        return false;
    }

    return true;
}

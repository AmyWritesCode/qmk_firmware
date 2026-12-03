/* Copyright 2026 AmyWritesCode
 * Copyright 2020 Christopher Courtney, aka Drashna Jael're  (@drashna) <drashna@live.com>
 * Copyright 2019 Sunjun Kim
 * Copyright 2020 Ploopy Corporation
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

#include "ploopyco.h"
#include <math.h>
#include "config.h"
#include "debug.h"
#include "quantum.h"
#include "timer.h"
#include "trackball.h"
#include "util.h"

#ifndef PLOOPY_DPI_OPTIONS
#    define PLOOPY_DPI_OPTIONS { 600, 900, 1200, 1600, 2400 }
#    ifndef PLOOPY_DPI_DEFAULT
#        define PLOOPY_DPI_DEFAULT 1
#    endif
#endif
#ifndef PLOOPY_DPI_DEFAULT
#    define PLOOPY_DPI_DEFAULT 0
#endif
#ifndef PLOOPY_BULLET_TIME_DPI
#   define PLOOPY_BULLET_TIME_DPI 400
#endif
#ifndef PLOOPY_BULLET_TIME_MAX_DIVISOR
#   define PLOOPY_BULLET_TIME_MAX_DIVISOR 4
#endif
#ifndef PLOOPY_DRAGSCROLL_ACCEL_DISTANCE
#   define PLOOPY_DRAGSCROLL_ACCEL_DISTANCE 5000
#endif
#ifndef PLOOPY_SCROLL_DIV_OPTIONS
#    define PLOOPY_SCROLL_DIV_OPTIONS { 0.5, 1.0, 1.5, 2.0, 4.0 }
#    ifndef PLOOPY_SCROLL_DIV_DEFAULT
#        define PLOOPY_SCROLL_DIV_DEFAULT 0
#    endif
#endif
#ifndef PLOOPY_SCROLL_DIV_DEFAULT
#    define PLOOPY_SCROLL_DIV_DEFAULT 0
#endif
#ifndef PLOOPY_DRAGSCROLL_H_COEF
#    define PLOOPY_DRAGSCROLL_H_COEF 1.0
#endif
#ifndef PLOOPY_HRSCROLL_DEBOUNCE
#    define PLOOPY_HRSCROLL_DEBOUNCE 16
#endif
#ifndef PLOOPY_VOLUME_SCROLL_DEBOUNCE
#   define PLOOPY_VOLUME_SCROLL_DEBOUNCE 50
#endif
#ifndef PLOOPY_VOLUME_SCROLL_MODIFIER
#   define PLOOPY_VOLUME_SCROLL_MODIFIER MOD_MASK_SHIFT
#endif
#ifndef HYPER_SCROLL_MULTIPLIER
#    define HYPER_SCROLL_MULTIPLIER 2
#endif
#ifndef HYPER_SCROLL_MULTIPLIER
#    define HYPER_SCROLL_MULTIPLIER 2
#endif

keyboard_config_t keyboard_config;
uint16_t dpi_array[]        = PLOOPY_DPI_OPTIONS;
float    scroll_div_array[] = PLOOPY_SCROLL_DIV_OPTIONS;
#define DPI_OPTION_SIZE ARRAY_SIZE(dpi_array)
#define SCROLL_DIV_OPTION_SIZE ARRAY_SIZE(scroll_div_array)

float    scroll_accumulated_h         = 0;
float    scroll_accumulated_v         = 0;
uint8_t  bullet_time_divisor          = 1;
uint8_t  scroll_accel_modifier        = 0;
uint16_t hr_scroll_debounce_timer     = 0;
uint16_t vlm_scroll_debounce_timer    = 0;
uint16_t drag_scroll_press_timer      = 0;
uint16_t cycle_dpi_press_timer        = 0;
uint16_t cycle_scroll_div_press_timer = 0;
uint16_t bullet_time_idle_timer       = 0;
bool     mouse_moved                  = false;

/** @internal
 * ═══════════════════════ *
 *     Core Processing     *
 * ═══════════════════════ */

static inline int16_t get_emulated_standard_scroll_distance(float hires_scroll_distance, uint16_t resolution) {
    return ((int16_t)(hires_scroll_distance / resolution)) * resolution;
}

static inline void on_keycode_pressed(keyrecord_t* record, void (*on_pressed)(void)) {
    if (on_pressed && record->event.pressed) {
        on_pressed();
    }
}

report_mouse_t pointing_device_task_kb(report_mouse_t mouse_report) {
    static uint16_t hires_scroll_resolution = 1;
    float scroll_div = 0;

    mouse_moved = mouse_report.x != 0 || mouse_report.y != 0;

    if (mouse_moved) {
        bullet_time_idle_timer = 0;
        reset_scroll_on_idle();

        if (get_volume_scroll()) {
            if(timer_elapsed(vlm_scroll_debounce_timer) > PLOOPY_VOLUME_SCROLL_DEBOUNCE) {
                vlm_scroll_debounce_timer = timer_read();

                #ifdef PLOOPY_VOLUME_SCROLL_MODIFIER
                uint8_t mods_state = get_weak_mods();
                add_weak_mods(PLOOPY_VOLUME_SCROLL_MODIFIER);
                #endif
                if ((float) mouse_report.y < 0) {
                    tap_code(KC_AUDIO_VOL_UP);
                } else if ((float) mouse_report.y > 0) {
                    tap_code(KC_AUDIO_VOL_DOWN);
                }
                #ifdef PLOOPY_VOLUME_SCROLL_MODIFIER
                set_weak_mods(mods_state);
                #endif
            }

            // Clear the X and Y values of the mouse report
            mouse_report.x = 0;
            mouse_report.y = 0;
        } else if (get_drag_scroll()
#ifdef PLOOPY_DRAGSCROLL_SCROLLOCK
            || host_keyboard_led_state().scroll_lock
#endif
        ) {
            mouse_report = pointing_device_task_scroll_snap(mouse_report);
            scroll_div = get_hyper_scroll()
                ? scroll_div_array[keyboard_config.scroll_div_config] / (float)HYPER_SCROLL_MULTIPLIER
                : scroll_div_array[keyboard_config.scroll_div_config];

            if (scroll_accel_modifier) {
                scroll_div *= (expf((float)scroll_accel_modifier) / 20) + 1;
            }

            // Based on: https://github.com/adept-hires-scroll-mod/qmk_firmware
            if (get_snapped_vertical()) {
                scroll_accumulated_h = 0;
            } else {
                scroll_accumulated_h += ((float)mouse_report.x / scroll_div) * PLOOPY_DRAGSCROLL_H_COEF;
            }

            if (get_snapped_horizontal()) {
                scroll_accumulated_v = 0;
            } else {
                scroll_accumulated_v += (float)mouse_report.y / scroll_div;
            }

#ifdef POINTING_DEVICE_HIRES_SCROLL_ENABLE
            if (timer_elapsed32(hr_scroll_debounce_timer) < PLOOPY_HRSCROLL_DEBOUNCE) {
                mouse_report.h = 0;
                mouse_report.v = 0;
            } else {
                hr_scroll_debounce_timer = timer_read32();

                if (get_hires_scroll()) {
                    // Assign integer parts of accumulated scroll values to the mouse report
                    mouse_report.h = (int16_t)scroll_accumulated_h;
    #ifdef PLOOPY_DRAGSCROLL_INVERT
                    mouse_report.v = -(int16_t)scroll_accumulated_v;
    #else
                    mouse_report.v = (int16_t)scroll_accumulated_v;
    #endif
                    // Update accumulated scroll values by subtracting the integer parts
                    scroll_accumulated_h -= (int16_t)scroll_accumulated_h;
                    scroll_accumulated_v -= (int16_t)scroll_accumulated_v;
                } else {
                    // Emulate no hires scrolling by only reporting in increments of the resolution
                    hires_scroll_resolution = pointing_device_get_hires_scroll_resolution();
                    mouse_report.h = get_emulated_standard_scroll_distance(scroll_accumulated_h, hires_scroll_resolution);
    #ifdef PLOOPY_DRAGSCROLL_INVERT
                    mouse_report.v = -get_emulated_standard_scroll_distance(scroll_accumulated_v, hires_scroll_resolution);
                    scroll_accumulated_v += mouse_report.v;
    #else
                    mouse_report.v = get_emulated_standard_scroll_distance(scroll_accumulated_v, hires_scroll_resolution);
                    scroll_accumulated_v -= mouse_report.v;
    #endif
                    scroll_accumulated_h -= mouse_report.h;
                }
            }
#else
            mouse_report.h = (int8_t)scroll_accumulated_h;
    #ifdef PLOOPY_DRAGSCROLL_INVERT
            mouse_report.v = -(int8_t)scroll_accumulated_v;
            scroll_accumulated_v += (int8_t)scroll_accumulated_v;
    #else
            mouse_report.v = (int8_t)scroll_accumulated_v;
            scroll_accumulated_v -= (int8_t)scroll_accumulated_v;
    #endif
            // Update accumulated scroll values by subtracting the integer parts
            scroll_accumulated_h -= (int8_t)scroll_accumulated_h;
#endif

            // Clear the X and Y values of the mouse report
            mouse_report.x = 0;
            mouse_report.y = 0;
        }
    } else {
#ifdef PLOOPY_CURSOR_MODE_IDLE_TIMEOUT
        if (bullet_time_divisor > 1) {
            if (!bullet_time_idle_timer) {
                bullet_time_idle_timer = timer_read();
            } else if (timer_elapsed32(bullet_time_idle_timer) > PLOOPY_CURSOR_MODE_IDLE_TIMEOUT) {
                // set_bullet_time(false);
                set_bullet_time_divisor(1);
                bullet_time_idle_timer = 0;
            }
        }
#endif
        process_scroll_on_idle();
    }

    return pointing_device_task_user(mouse_report);
}

bool process_record_kb(uint16_t keycode, keyrecord_t* record) {
    if (debug_mouse) {
    #ifdef KEYCODE_STRING_ENABLE
        dprintf("KL: kc=0x%04X, kcs=%s, row/col=%2u/%2u, pressed=%u, time=%u",
            keycode, get_keycode_string(keycode), record->event.key.row, record->event.key.col,
            record->event.pressed, record->event.time
        );
    #else
        dprintf("KL: kc=0x%04X, row/col=%2u/%2u, pressed=%u, int=%u, count=%u\n",
            keycode, record->event.key.row, record->event.key.col,
            record->event.pressed, record->tap.interrupted, record->tap.count
        );
    #endif
    }

    if (!process_record_user(keycode, record)) {
        return false;
    }

    switch (keycode) {
        case DRAG_SCROLL:
            set_drag_scroll(record->event.pressed);
            if (record->event.pressed) {
                mouse_moved = false;
                scroll_accumulated_h = 0;
                scroll_accumulated_v = 0;
                scroll_accel_modifier = 0;
                drag_scroll_press_timer = timer_read();
                reset_autosnap_axis();
            } else if (!mouse_moved && timer_elapsed(drag_scroll_press_timer) < TAPPING_TERM) {
                tap_code16(MS_BTN3);
                drag_scroll_press_timer = 0;
            } else if (get_volume_scroll()) {
                // If volume-scrolling was turned on while drag-scrolling, turn it back off now
                set_volume_scroll(false);
            } else if (debug_mouse) {
                dprintf("KL: scroll_h=%d, scroll_v=%d\n", (int)scroll_accumulated_h, (int)scroll_accumulated_v);
            }
            break;
        case CYCLE_DPI:
            if (record->event.pressed) {
                cycle_dpi_press_timer = timer_read();
            } else {
                if (timer_elapsed(cycle_dpi_press_timer) < TAPPING_TERM) {
                    cycle_dpi();
                } else {
                    cycle_dpi_reverse();
                }
                cycle_dpi_press_timer = 0;
            }
            break;
        case CYCLE_SCROLL_DIV:
            if (record->event.pressed) {
                cycle_scroll_div_press_timer = timer_read();
            } else {
                if (timer_elapsed(cycle_scroll_div_press_timer) < TAPPING_TERM) {
                    cycle_scroll_div();
                } else {
                    cycle_scroll_div_reverse();
                }
                cycle_scroll_div_press_timer = 0;
            }
            break;
        case HIRES_SCROLL:
            on_keycode_pressed(record, toggle_hires_scroll);
            break;
        case SCROLL_SNAP_H:
            on_keycode_pressed(record, toggle_snap_horizontal);
            break;
        case SCROLL_SNAP_V:
            on_keycode_pressed(record, toggle_snap_vertical);
            break;
        case SCROLL_AUTOSNAP:
            on_keycode_pressed(record, toggle_autosnap);
            break;
        case SCROLL_SNAP_CLEAR:
            on_keycode_pressed(record, clear_snapped_axis);
            break;
        case VOLUME_SCROLL:
            on_keycode_pressed(record, toggle_volume_scroll);
            break;
        case BULLET_TIME:
            on_keycode_pressed(record, cycle_bullet_time);
            break;
        case HYPER_SCROLL:
            on_keycode_pressed(record, toggle_hyper_scroll);
            break;
        case SAVE_CONFIG:
#ifdef PLOOPY_MANUALLY_SAVE_CONFIG
            eeconfig_update_kb(keyboard_config.raw);
            if (debug_mouse) {
                dprint("Settings saved to EEPROM\n");
            }
#endif
            break;
    }
    return true;
}

/** @internal
 * ═════════════════════════ *
 *     Cursor Resolution     *
 * ═════════════════════════ */

/** */
void set_bullet_time_divisor(uint8_t value) {
    if (bullet_time_divisor != value) {
        bullet_time_divisor = value;
        bullet_time_idle_timer = 0;

        uint16_t dpi = ceilf((float)dpi_array[keyboard_config.dpi_config] / (float)bullet_time_divisor);
        pointing_device_set_cpi(dpi);

        if (debug_mouse) {
            dprintf("Bullet-time divisor is %u, DPI=%u\n", bullet_time_divisor, dpi);
        }
    }
}


void reset_bullet_time(void) {
    set_bullet_time_divisor(0);
}

void cycle_bullet_time(void) {
    set_bullet_time_divisor(((bullet_time_divisor + 1) % PLOOPY_BULLET_TIME_MAX_DIVISOR) + 1);
}

static inline void cycle_dpi_directional(bool reverse) {
    uint8_t prev_config = keyboard_config.dpi_config;
    keyboard_config.dpi_config = reverse
        ? (keyboard_config.dpi_config + DPI_OPTION_SIZE - 1) % DPI_OPTION_SIZE
        : (keyboard_config.dpi_config + 1) % DPI_OPTION_SIZE;

    #ifndef PLOOPY_MANUALLY_SAVE_CONFIG
    eeconfig_update_kb(keyboard_config.raw);
    #endif
    pointing_device_set_cpi(dpi_array[keyboard_config.dpi_config]);
    if (debug_mouse) {
        dprintf("dpi=%u->%u (%u->%u), resolution=%u\n",
                dpi_array[prev_config],
                dpi_array[keyboard_config.dpi_config],
                prev_config, keyboard_config.dpi_config,
                pointing_device_get_hires_scroll_resolution()
        );
    }
}

void cycle_dpi(void) {
    cycle_dpi_directional(false);
}

void cycle_dpi_reverse(void) {
    cycle_dpi_directional(true);
}

/** @internal
 * ═════════════════════════ *
 *     Scroll Resolution     *
 * ═════════════════════════ */

/** */
static void cycle_scroll_div_directional(bool reverse) {
    uint8_t prev_config = keyboard_config.scroll_div_config;
    keyboard_config.scroll_div_config = reverse
        ? (keyboard_config.scroll_div_config + SCROLL_DIV_OPTION_SIZE - 1) % SCROLL_DIV_OPTION_SIZE
        : (keyboard_config.scroll_div_config + 1) % SCROLL_DIV_OPTION_SIZE;

    #ifndef PLOOPY_MANUALLY_SAVE_CONFIG
    eeconfig_update_kb(keyboard_config.raw);
    #endif
    if (debug_mouse) {
        dprintf("scroll-div=%u.%u->%u.%u (%u->%u)\n",
                (uint8_t)scroll_div_array[prev_config],
                (uint8_t)(scroll_div_array[prev_config] * 10) % 10,
                (uint8_t)scroll_div_array[keyboard_config.scroll_div_config],
                (uint8_t)(scroll_div_array[keyboard_config.scroll_div_config] * 10) % 10,
                prev_config, keyboard_config.scroll_div_config
        );
    }
}

void cycle_scroll_div(void) {
    cycle_scroll_div_directional(false);
}

void cycle_scroll_div_reverse(void) {
    cycle_scroll_div_directional(true);
}

/** @internal
 * ══════════════════════ *
 *     Hardware Setup     *
 * ══════════════════════ */

/** */
void keyboard_pre_init_kb(void) {
    // debug_enable  = true;
    // debug_matrix  = true;
    // debug_mouse   = true;
    // debug_encoder = true;

    /* Ground all output pins connected to ground. This provides additional
     * pathways to ground. If you're messing with this, know this: driving ANY
     * of these pins high will cause a short. On the MCU. Ka-blooey.
     */
#ifdef UNUSABLE_PINS
    const pin_t unused_pins[] = UNUSABLE_PINS;

    for (uint8_t i = 0; i < ARRAY_SIZE(unused_pins); i++) {
        gpio_set_pin_output_push_pull(unused_pins[i]);
        gpio_write_pin_low(unused_pins[i]);
    }
#endif

    // This is the debug LED.
#if defined(DEBUG_LED_PIN)
    gpio_set_pin_output_push_pull(DEBUG_LED_PIN);
    gpio_write_pin(DEBUG_LED_PIN, debug_enable);
#endif

    keyboard_pre_init_user();
}

/** @internal
 * ════════════════════ *
 *     EEPROM Setup     *
 * ════════════════════ */

/** */
void pointing_device_init_kb(void) {
    keyboard_config.raw = eeconfig_read_kb();
    if (keyboard_config.dpi_config >= DPI_OPTION_SIZE) {
        eeconfig_init_kb();
    }
    else if (keyboard_config.scroll_div_config >= SCROLL_DIV_OPTION_SIZE) {
        eeconfig_init_kb();
    }
    pointing_device_set_cpi(dpi_array[keyboard_config.dpi_config]);
}

void eeconfig_init_kb(void) {
    keyboard_config.dpi_config = PLOOPY_DPI_DEFAULT;
    keyboard_config.scroll_div_config = PLOOPY_SCROLL_DIV_DEFAULT;
    eeconfig_update_kb(keyboard_config.raw);
    eeconfig_init_user();
}

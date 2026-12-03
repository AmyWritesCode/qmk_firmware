/* Copyright 2026 AmyWritesCode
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
#include "ploopyco.h"
#include "process_tap_dance.h"
#include "tap_dance_user.h"
#include "trackball.h"

/** @internal
 * ════════════════════ *
 *     Declarations     *
 * ════════════════════ */

// Layers
#define FOR_LAYERS(X) \
    X(L_BASE)         \
    X(L_UTILS)        \
    X(L_SCROLL)       \
    X(L_MEDIA)        \
    X(L_CONFIG)       \
    X(L_BOOT)

typedef enum {
#define TO_ENUM(name) name,
    FOR_LAYERS(TO_ENUM)
#undef TO_ENUM
} layer_t;

#ifdef CONSOLE_ENABLE
static char * layer_names[] = {
    #define TO_STR(name) #name,
        FOR_LAYERS(TO_STR)
    #undef TO_STR
};
#endif

#define USR_BULLET_TIME_UTILS         LT(L_UTILS,  KC_NO)
// #define USR_LOCK_UTILS                LT(L_UTILS,  KC_NO)
#define USR_SCROLL_SNAP_AUTO_OR_CLEAR LT(L_SCROLL, KC_1)
#define USR_SCROLL_SNAP_MANUAL        LT(L_SCROLL, KC_2)
#define USR_BOOT_CONFIG               LT(L_BOOT,   KC_NO)

// Tap-dances
enum td_keycodes_user {
    // PLAY_PAUSE_OR_MEDIA_TOGGLE,
    HYPR_MACROS,
    SWAP_HANDS_OR_CONFIG_ON,
    EXIT_OR_SAVE_CONFIG,
};

// td_step_state_t td_play_pause_or_media_toggle_state = TD_NONE;
td_step_state_t td_hypr_macros_state = TD_NONE;
td_step_state_t td_exit_or_save_config_state = TD_NONE;

// void td_play_pause_or_media_toggle_finished(tap_dance_state_t *state, void *user_data);
// void td_play_pause_or_media_toggle_reset(tap_dance_state_t *state, void *user_data);
void td_hypr_macros_each(tap_dance_state_t *state, void *user_data);
void td_hypr_macros_finished(tap_dance_state_t *state, void *user_data);
void td_hypr_macros_reset(tap_dance_state_t *state, void *user_data);

void td_swap_hands_or_config_on_finished(tap_dance_state_t *state, void *user_data);
void td_exit_or_save_config_finished(tap_dance_state_t *state, void *user_data);
void td_exit_or_save_config_reset(tap_dance_state_t *state, void *user_data);

tap_dance_action_t tap_dance_actions[] = {
    // [PLAY_PAUSE_OR_MEDIA_TOGGLE] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, td_play_pause_or_media_toggle_finished, td_play_pause_or_media_toggle_reset),
    [HYPR_MACROS] = ACTION_TAP_DANCE_FN_ADVANCED(td_hypr_macros_each, td_hypr_macros_finished, td_hypr_macros_reset),
    [SWAP_HANDS_OR_CONFIG_ON] = ACTION_TAP_DANCE_FN(td_swap_hands_or_config_on_finished),
    [EXIT_OR_SAVE_CONFIG] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, td_exit_or_save_config_finished, td_exit_or_save_config_reset),
};

static void print_config_layout(void);
static void print_boot_layout(void);

const keypos_t PROGMEM hand_swap_config[MATRIX_ROWS][MATRIX_COLS] = {
    {{5, 0}, {4, 0}, {3, 0}, {2, 0}, {1, 0}, {0, 0}},
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    /*
     * Layer flow:
     * L_BASE <──┬───> L_UTILS  ────┐
     *    ʌ      ├───> L_SCROLL ──┐ │
     *    │      └───> L_MEDIA <──┘ │
     *    └─────────── L_CONFIG <───┘
     */
    [L_BASE] = LAYOUT(
        USR_BULLET_TIME_UTILS,  LT(L_MEDIA, KC_MEDIA_PLAY_PAUSE),   DRAG_SCROLL,    MS_BTN2,
        MS_BTN1,                                                                    TD(HYPR_MACROS)
    ),
    [L_UTILS] = LAYOUT(
        _______,    HYPR(KC_2), HYPR(KC_3),  HIRES_SCROLL,
        HYPR(KC_1),                          TD(SWAP_HANDS_OR_CONFIG_ON)
    ),
    [L_SCROLL] = LAYOUT(
        USR_SCROLL_SNAP_MANUAL,   VOLUME_SCROLL,  _______,    HYPER_SCROLL,
        _______,                                    USR_SCROLL_SNAP_AUTO_OR_CLEAR
    ),
    [L_MEDIA] = LAYOUT(
        KC_MNXT,    _______,    HYPR(KC_4), KC_MEDIA_FAST_FORWARD,
        KC_MPRV,                            KC_MEDIA_REWIND
    ),
    [L_CONFIG] = LAYOUT(
        CYCLE_SCROLL_DIV,   USR_BOOT_CONFIG,    DRAG_SCROLL,    CYCLE_DPI,
        XXX,                                                    TD(EXIT_OR_SAVE_CONFIG)
    ),
    [L_BOOT] = LAYOUT(
        QK_DEBUG_TOGGLE,    _______,    XXX,    QK_BOOTLOADER,
        QK_REBOOT,                              XXX
    ),
};

/** @internal
 * ═══════════════════════ *
 *     Core Processing     *
 * ═══════════════════════ */

/** */
void keyboard_post_init_user(void) {
    debug_enable=true;
    // debug_matrix=true;
    // debug_keyboard=true;
    debug_mouse=true;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case DRAG_SCROLL:
            if (record->event.pressed) {
                layer_on(L_SCROLL);
            } else {
                layer_off(L_SCROLL);
            }
            break;
        case USR_BULLET_TIME_UTILS:
            if (record->event.pressed && record->tap.count) {
                dprint("process_record_user");
                cycle_bullet_time();
                return false;
            }
            break;
        case USR_SCROLL_SNAP_AUTO_OR_CLEAR:
            if (record->event.pressed) {
                if (record->tap.count) {
                    toggle_autosnap();
                } else {
                    clear_snapped_axis();
                }
                return false;
            }
            break;
        case USR_SCROLL_SNAP_MANUAL:
            if (record->event.pressed) {
                if (record->tap.count) {
                    toggle_snap_vertical();
                } else {
                    toggle_snap_horizontal();
                }
                return false;
            }
            break;
        case USR_BOOT_CONFIG:
#ifdef CONSOLE_ENABLE
            if (record->event.pressed && record->tap.count) {
                print_boot_layout();
            }
#else
            // Don't process momentary layer action if config not enabled
            return false;
#endif
            break;
        default:
            break;
    }
    return true;
}

layer_state_t layer_state_set_user(layer_state_t state) {
    uint8_t current_layer = get_highest_layer(state);

    if (debug_mouse) {
#ifdef CONSOLE_ENABLE
        dprintf("Current layer: %s (%d)\n", layer_names[current_layer], current_layer);
#else
        dprintf("Current layer #: %d\n", current_layer);
#endif
    }

    if (current_layer == L_MEDIA) {
        set_volume_scroll(true);
    } else {
        set_volume_scroll(false);
    }

    return state;
}

/** @internal
 * ═════════════════ *
 *     Tap-dance     *
 * ═════════════════ */

// void td_play_pause_or_media_toggle_finished(tap_dance_state_t *state, void *user_data) {
//     td_play_pause_or_media_toggle_state = td_get_step_state(state);
//     switch (td_play_pause_or_media_toggle_state) {
//         case TD_SINGLE_TAP:
//             register_code(KC_MEDIA_PLAY_PAUSE);
//             break;
//         case TD_SINGLE_HOLD:
//             if (!is_layer_locked(L_MEDIA)) {
//                 layer_on(L_MEDIA);
//             }
//             break;
//         case TD_DOUBLE_TAP:
//             layer_lock_invert(L_MEDIA);
//             break;
//         default:
//             break;
//     }
// }
//
// void td_play_pause_or_media_toggle_reset(tap_dance_state_t *state, void *user_data) {
//     switch (td_play_pause_or_media_toggle_state) {
//         case TD_SINGLE_TAP:
//             unregister_code(KC_MEDIA_PLAY_PAUSE);
//             break;
//         case TD_SINGLE_HOLD:
//             if (!is_layer_locked(L_MEDIA)) {
//                 layer_off(L_MEDIA);
//             }
//             break;
//         default:
//             break;
//     }
//     td_play_pause_or_media_toggle_state = TD_NONE;
// }

/** */
void td_hypr_macros_each(tap_dance_state_t *state, void *user_data) {
    if (state->count == 2) {
        td_hypr_macros_state = TD_DOUBLE_TAP;
        register_code16(HYPR(KC_3));
        state->finished = true;
    }
}

void td_hypr_macros_finished(tap_dance_state_t *state, void *user_data) {
    td_hypr_macros_state = td_get_step_state(state);
    switch (td_hypr_macros_state) {
        case TD_SINGLE_TAP:
            register_code16(HYPR(KC_1));
            break;
        case TD_SINGLE_HOLD:
            register_code16(HYPR(KC_2));
            break;
        default:
            break;
    }
}

void td_hypr_macros_reset(tap_dance_state_t *state, void *user_data) {
    switch (td_hypr_macros_state) {
        case TD_SINGLE_TAP:
            unregister_code16(HYPR(KC_1));
            break;
        case TD_SINGLE_HOLD:
            unregister_code16(HYPR(KC_2));
            break;
        case TD_DOUBLE_TAP:
            unregister_code16(HYPR(KC_3));
            break;
        default:
            break;
    }
    td_hypr_macros_state = TD_NONE;
}



void td_swap_hands_or_config_on_finished(tap_dance_state_t *state, void *user_data) {
    switch (td_get_step_state(state)) {
        case TD_SINGLE_TAP:
            swap_hands_toggle();
            break;
        case TD_SINGLE_HOLD:
            break;
        case TD_DOUBLE_TAP:
            layer_lock_on(L_CONFIG);
            print_config_layout();
            break;
        default:
            break;
    }
    reset_tap_dance(state);
}

void td_exit_or_save_config_finished(tap_dance_state_t *state, void *user_data) {
    if (debug_mouse) {
        dprintf("KL: td: EXIT_SAVE_CONFIG, pressed: %d, count: %u, int: %d\n", state->pressed, state->count, state->interrupted);
    }
    td_exit_or_save_config_state = td_get_step_state(state);
    switch (td_exit_or_save_config_state) {
        case TD_SINGLE_TAP:
            layer_lock_off(L_CONFIG);
            break;
        case TD_TRIPLE_TAP:
            register_code16(SAVE_CONFIG);
            layer_lock_off(L_CONFIG);
            break;
        default:
            break;
    }
}

void td_exit_or_save_config_reset(tap_dance_state_t *state, void *user_data) {
    if (td_exit_or_save_config_state == TD_TRIPLE_TAP) {
        unregister_code16(SAVE_CONFIG);
    }
    td_exit_or_save_config_state = TD_NONE;
}


static void print_config_layout(void) {
    char msg_out[101];

#ifdef CONSOLE_ENABLE
    snprintf(msg_out, 101, is_swap_hands_on()
        ? "| DPI        | Drag scr | Boot     | Scroll div |\n"
          "| Exit/save  |                     | Hi-res scr |\n"
        : "| Scroll div | Boot     | Drag scr | DPI        |\n"
          "| Hi-res scr |                     | Exit/save  |\n"
#else
    snprintf(msg_out, 101, is_swap_hands_on()
        ? "| DPI        | Drag scr |          | Scroll div |\n"
          "| Exit/save  |                     | Hi-res scr |\n"
        : "| Scroll div |          | Drag scr | DPI        |\n"
          "| Hi-res scr |                     | Exit/save  |\n"
#endif
    );

    if (debug_mouse) {
        dprintf("Config options:\n%s", msg_out);
    }
    #ifdef SEND_STRING_ENABLE
    else {
        send_string(msg_out);
    }
    #endif
}

static void print_boot_layout(void) {
    char msg_out[80];

    snprintf(msg_out, 80, is_swap_hands_on()
        ? "| Bootloader |    |    | Debug      |\n"
          "|            |         | Reboot     |\n"
        : "| Debug      |    |    | Bootloader |\n"
          "| Reboot     |         |            |\n");

    if (debug_mouse) {
        dprintf("Config options:\n%s", msg_out);
    }
#ifdef SEND_STRING_ENABLE
    else {
        send_string(msg_out);
    }
#endif
}

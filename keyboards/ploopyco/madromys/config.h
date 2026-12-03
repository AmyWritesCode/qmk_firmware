/* Copyright 2023 Colin Lam (Ploopy Corporation)
 * Copyright 2020 Christopher Courtney, aka Drashna Jael're  (@drashna) <drashna@live.com>
 * Copyright 2019 Sunjun Kim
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

#pragma once

#define LAYER_LOCK_IDLE_TIMEOUT 20000
// #define ROTATIONAL_TRANSFORM_ANGLE 0
#define POINTING_DEVICE_INVERT_Y
#define PLOOPY_MANUALLY_SAVE_CONFIG
#define TAPPING_TERM_PER_KEY
#define LOCK_MOUSE_BUTTON_IDLE_TIMEOUT 5000

/* ═════════════════ *
 *     Scrolling     *
 * ═════════════════ */
#define PLOOPY_CURSOR_MODE_IDLE_TIMEOUT 5000

/* Hi-res scrolling */
#define POINTING_DEVICE_HIRES_SCROLL_ENABLE
#define POINTING_DEVICE_HIRES_SCROLL_MULTIPLIER 120
#define WHEEL_EXTENDED_REPORT // Necessary to send wheel reports with 16-bit values to avoid overflowing
#define PLOOPY_HRSCROLL_DEBOUNCE 16

/* Drag-scroll */
#define PLOOPY_DRAGSCROLL_MOMENTARY
#define PLOOPY_DRAGSCROLL_INVERT
#define PLOOPY_DRAGSCROLL_SCROLLOCK
#define PLOOPY_DRAGSCROLL_MODE_IDLE_TIMEOUT 5000

/* Snap to axis */
// #define SCROLL_HISTORY_SIZE 25
// #define SCROLL_HISTORY_FREQ 16
// #define SCROLL_AUTOSNAP_IDLE_TIMEOUT 5000
#define SCROLL_AUTOSNAP_TOLERANCE 80

/* ════════════════ *
 *     Hardware     *
 * ════════════════ */
#define UNUSABLE_PINS \
{ GP1, GP3, GP4, GP6, GP8, GP10, GP14, GP16, GP18, GP20, GP22, GP24, GP25, GP26, GP27, GP28, GP29 }

/* PMW3360 Settings */
#define PMW33XX_LIFTOFF_DISTANCE 0x00
#define PMW33XX_CS_PIN GP5
#define SPI_SCK_PIN GP2
#define SPI_MISO_PIN GP0
#define SPI_MOSI_PIN GP7

/* Remove RGB lighting effects */
#undef RGBLIGHT_EFFECT_BREATHING
#undef RGBLIGHT_EFFECT_RAINBOW_MOOD
#undef RGBLIGHT_EFFECT_RAINBOW_SWIRL

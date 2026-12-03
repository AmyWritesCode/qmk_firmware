/* Copyright 2020 Christopher Courtney, aka Drashna Jael're  (@drashna) <drashna@live.com>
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

#pragma once

#include "quantum.h"

typedef union {
    uint32_t raw;
    struct {
        uint8_t dpi_config;
        uint8_t scroll_div_config;
    };
} keyboard_config_t;

extern keyboard_config_t keyboard_config;

enum ploopy_keycodes {
    DRAG_SCROLL = QK_KB,
    HIRES_SCROLL,
    SCROLL_SNAP_H,
    SCROLL_SNAP_V,
    SCROLL_AUTOSNAP,
    SCROLL_SNAP_CLEAR,
    BULLET_TIME,
    HYPER_SCROLL,
    VOLUME_SCROLL,
    CYCLE_DPI,
    CYCLE_SCROLL_DIV,
    SAVE_CONFIG,
};

// void toggle_dpi_bullet_time(void);
// void toggle_hyper_scroll(void);
bool encoder_update_user(uint8_t index, bool clockwise);
bool encoder_update_kb(uint8_t index, bool clockwise);
void cycle_dpi(void);
void cycle_dpi_reverse(void);
void cycle_scroll_div(void);
void cycle_scroll_div_reverse(void);
// void set_bullet_time(bool on);
// void toggle_bullet_time(void);

void reset_bullet_time(void);
void set_bullet_time_divisor(uint8_t value);
void cycle_bullet_time(void);

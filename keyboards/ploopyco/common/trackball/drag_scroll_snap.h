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

#pragma once

#include "quantum.h"

#if !defined(SCROLL_HISTORY_SIZE) || SCROLL_HISTORY_SIZE <= 0
#   if defined(QMK_MCU_RP2040)
#       define SCROLL_HISTORY_SIZE 25
#   else
#       define SCROLL_HISTORY_SIZE 10
#   endif
#endif
#if !defined(SCROLL_HISTORY_FREQ) || SCROLL_HISTORY_FREQ <= 0
#   if defined(QMK_MCU_RP2040)
#       define SCROLL_HISTORY_FREQ 10
#   else
#       define SCROLL_HISTORY_FREQ 25
#   endif
#endif
#if !defined(SCROLL_AUTOSNAP_IDLE_TIMEOUT)
#   define SCROLL_AUTOSNAP_IDLE_TIMEOUT 500
#elif SCROLL_AUTOSNAP_IDLE_TIMEOUT < 0
#   define SCROLL_AUTOSNAP_IDLE_TIMEOUT 0
#endif
#if !defined(SCROLL_AUTOSNAP_TOLERANCE)
#   define SCROLL_AUTOSNAP_TOLERANCE 20
#elif SCROLL_AUTOSNAP_TOLERANCE < 0
#   define SCROLL_AUTOSNAP_TOLERANCE 0
#endif

typedef enum {
    AXIS_OFF,
    AXIS_NONE,
    AXIS_HORZ,
    AXIS_VERT,
} snap_axis_t;

bool get_snapped_horizontal(void);
bool get_snapped_vertical(void);
bool get_autosnap_enabled(void);

void toggle_snap_horizontal(void);
void toggle_snap_vertical(void);
void toggle_autosnap(void);
void reset_autosnap_axis(void);
void clear_snapped_axis(void);

report_mouse_t pointing_device_task_scroll_snap(report_mouse_t mouse_report);

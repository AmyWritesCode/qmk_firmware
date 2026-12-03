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

#define PLOOPY_DRAGSCROLL_ACCEL_TIMEOUT 3000

#include <stdbool.h>
#include "modifiers.h"
#include "ploopyco.h"

bool get_hires_scroll(void);
void toggle_hires_scroll(void);

bool get_drag_scroll(void);
void set_drag_scroll(bool on);
void toggle_drag_scroll(void);

bool get_hyper_scroll(void);
void set_hyper_scroll(bool on);
void toggle_hyper_scroll(void);
// void process_hyper_scroll_idle(void);

bool get_volume_scroll(void);
void set_volume_scroll(bool on);
void toggle_volume_scroll(void);
// void process_volume_scroll_idle(void);


void reset_scroll_on_idle(void);
void process_scroll_on_idle(void);

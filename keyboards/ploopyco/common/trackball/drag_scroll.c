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

#include "drag_scroll.h"
#include "drag_scroll_snap.h"
#include "modifiers.h"
#include "ploopyco.h"

bool is_hires_scroll  = true;
bool is_drag_scroll   = false;
bool is_hyper_scroll  = false;
bool is_volume_scroll = false;
uint16_t hyper_scroll_idle_timer  = 0;
uint16_t volume_scroll_idle_timer = 0;
uint16_t scroll_debounce_timer    = 0;
uint32_t scroll_accel_timer       = 0;
uint8_t scroll_accel_exp          = 0;
uint8_t scroll_accel_exp_max      = 6;

bool get_hires_scroll(void) {
    return is_hires_scroll;
}

void toggle_hires_scroll(void) {
    is_hires_scroll ^= 1;
    if (debug_mouse) {
        dprintf("Hi-res scrolling is %s\n", is_hires_scroll ? "ON" : "OFF");
    }
}

static void reset_scroll_accel(void) {
    scroll_accel_timer = 0;
    scroll_accel_exp = 0;
}

void set_drag_scroll(bool on) {
    if (is_drag_scroll != on) {
        is_drag_scroll = on;
        if (debug_mouse) {
            dprintf("Drag-scrolling is %s\n", is_drag_scroll ? "ON" : "OFF");
        }
        reset_autosnap_axis();
        reset_scroll_accel();
        if (is_drag_scroll) {
            set_volume_scroll(false);
        } else {
            set_hyper_scroll(false);
        }
    }
}

bool get_drag_scroll(void) {
    return is_drag_scroll;
}

void toggle_drag_scroll(void) {
    set_drag_scroll(!is_drag_scroll);
}

bool get_hyper_scroll(void) {
    return is_hyper_scroll;
}

void set_hyper_scroll(bool on) {
    if (is_hyper_scroll != on) {
        is_hyper_scroll = on;
        hyper_scroll_idle_timer = 0;
        if (debug_mouse) {
            dprintf("Hyper-scrolling is %s\n", is_hyper_scroll ? "ON" : "OFF");
        }
        if (is_hyper_scroll) {
            set_volume_scroll(false);
        }
    }
}

void toggle_hyper_scroll(void) {
    set_hyper_scroll(!is_hyper_scroll);
}

void reset_scroll_on_idle(void) {
    hyper_scroll_idle_timer = 0;
    volume_scroll_idle_timer = 0;
}

void process_scroll_on_idle(void) {
    if (is_hyper_scroll) {
        if (!hyper_scroll_idle_timer) {
            hyper_scroll_idle_timer = timer_read();
        }
#ifdef PLOOPY_DRAGSCROLL_MODE_IDLE_TIMEOUT
        else if (timer_elapsed(hyper_scroll_idle_timer) > PLOOPY_DRAGSCROLL_MODE_IDLE_TIMEOUT) {
            set_hyper_scroll(false);
            hyper_scroll_idle_timer = 0;
        }
#endif
    }
    if (is_volume_scroll) {
        if (!volume_scroll_idle_timer) {
            volume_scroll_idle_timer = timer_read();
        }
#ifdef PLOOPY_DRAGSCROLL_MODE_IDLE_TIMEOUT
        else if (timer_elapsed(volume_scroll_idle_timer) > PLOOPY_DRAGSCROLL_MODE_IDLE_TIMEOUT) {
            set_volume_scroll(false);
            volume_scroll_idle_timer = 0;
        }
#endif
    }
}

bool get_volume_scroll(void) {
    return is_volume_scroll;
}

void set_volume_scroll(bool on) {
    if (is_volume_scroll != on) {
        is_volume_scroll = on;
        scroll_debounce_timer = 0;

        if (debug_mouse) {
            dprintf("Volume scrolling is %s\n", is_volume_scroll ? "ON" : "OFF");
        }
        if (is_volume_scroll) {
            // set_drag_scroll(false);
            set_hyper_scroll(false);
        }
    }
}

void toggle_volume_scroll(void) {
    set_volume_scroll(!is_volume_scroll);
}

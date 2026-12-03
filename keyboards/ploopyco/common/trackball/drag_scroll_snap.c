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

#include <math.h>
#include <stdint.h>
#include "drag_scroll_snap.h"

#define TOLERANCE_ADJUSTED_VEL(vel) (float)(vel * SCROLL_AUTOSNAP_TOLERANCE) / (float)100

static snap_axis_t snapped_axis     = AXIS_OFF;
static snap_axis_t autosnapped_axis = AXIS_NONE;
static uint16_t autosnap_idle_timer = 0;
static uint8_t scroll_history_head  = 0;
static uint8_t scroll_history_tail  = 0;
static int8_t scroll_history_x[SCROLL_HISTORY_SIZE];
static int8_t scroll_history_y[SCROLL_HISTORY_SIZE];
static uint16_t scroll_history_t[SCROLL_HISTORY_SIZE];

#ifdef CONSOLE_ENABLE
char axis_names[4][5] = { "OFF", "NONE", "HORZ", "VERT" };
#endif

static void set_scroll_autosnap_axis(snap_axis_t axis);

static void set_scroll_snap_axis(snap_axis_t axis) {
    if (snapped_axis != axis) {
        snapped_axis = axis == AXIS_NONE ? AXIS_OFF : axis;
        if (debug_mouse) {
            #ifdef CONSOLE_ENABLE
            dprintf("Snapped axis is %s\n", axis_names[axis]);
            #else
            dprintf("Snapped axis # is %u\n", axis);
            #endif
        }

        reset_autosnap_axis();
    }
}

static void toggle_snap_axis(snap_axis_t axis) {
    if (snapped_axis != axis) {
        reset_autosnap_axis();
        set_scroll_snap_axis(axis);
    } else {
        set_scroll_snap_axis(AXIS_OFF);
    }
}

static void reset_scroll_history_buffer(void) {
    scroll_history_tail = scroll_history_head;
    scroll_history_t[scroll_history_head] = 0;
    scroll_history_x[scroll_history_head] = 0;
    scroll_history_y[scroll_history_head] = 0;
    autosnap_idle_timer = 0;
}

static void set_scroll_autosnap_axis(snap_axis_t axis) {
    if (autosnapped_axis != axis) {
        autosnapped_axis = axis;
        autosnap_idle_timer = 0;
        if (debug_mouse) {
            #ifdef CONSOLE_ENABLE
            dprintf("Auto-snapped axis is %s\n", axis_names[axis]);
            #else
            dprintf("Auto-snapped axis # is %u\n", axis);
            #endif
        }

        if (axis == AXIS_OFF) {
            reset_scroll_history_buffer();
        } else {
            set_scroll_snap_axis(AXIS_OFF);
        }
    }
}

bool get_snapped_horizontal(void) {
    return snapped_axis == AXIS_HORZ || autosnapped_axis == AXIS_HORZ;
}

bool get_snapped_vertical(void) {
    return snapped_axis == AXIS_VERT || autosnapped_axis == AXIS_VERT;
}

bool get_autosnap_enabled(void) {
    return autosnapped_axis != AXIS_OFF && SCROLL_AUTOSNAP_TOLERANCE != 0;
}

void toggle_snap_horizontal(void) {
    toggle_snap_axis(AXIS_HORZ);
}

void toggle_snap_vertical(void) {
    toggle_snap_axis(AXIS_VERT);
}

void toggle_autosnap(void) {
    set_scroll_autosnap_axis(autosnapped_axis == AXIS_OFF ? AXIS_NONE : AXIS_OFF);
}

void reset_autosnap_axis(void) {
    if (autosnapped_axis != AXIS_OFF) {
        set_scroll_autosnap_axis(AXIS_NONE);
    }
    reset_scroll_history_buffer();
}

void clear_snapped_axis(void) {
    set_scroll_snap_axis(AXIS_OFF);
    if (autosnapped_axis != AXIS_OFF) {
        set_scroll_autosnap_axis(AXIS_NONE);
    } else {
        reset_autosnap_axis();
    }
}

report_mouse_t pointing_device_task_scroll_snap(report_mouse_t mouse_report) {
    if (snapped_axis != AXIS_OFF || !get_autosnap_enabled()) {
        // No need to process auto-snapping when the snap axis has been manually set, or if auto-snapping is off
        return mouse_report;
    }

    if (!mouse_report.x && !mouse_report.y) {
        #ifdef SCROLL_AUTOSNAP_IDLE_TIMEOUT
        if (!autosnap_idle_timer) {
            autosnap_idle_timer = timer_read();
        } else if (timer_elapsed(autosnap_idle_timer) > SCROLL_AUTOSNAP_IDLE_TIMEOUT) {
            // Reset the auto-snap axis if no scrolling has occurred for a while
            reset_autosnap_axis();
        }
        #endif
    }

    if (timer_elapsed(scroll_history_t[scroll_history_head]) > SCROLL_HISTORY_FREQ) {
        // Advance the buffer head when sampling frequency period has elapsed
        scroll_history_head = (scroll_history_head + 1) % SCROLL_HISTORY_SIZE;

        if (scroll_history_head == scroll_history_tail) {
            // If head has met the tail, advance the tail accordingly
            scroll_history_tail = (scroll_history_tail + 1) % SCROLL_HISTORY_SIZE;
        }

        // Initialise the new buffer frame
        scroll_history_t[scroll_history_head] = timer_read();
        scroll_history_x[scroll_history_head] = 0;
        scroll_history_y[scroll_history_head] = 0;
    }

    // Update current buffer frame
    // Not worrying about scroll multipliers here; this is just to determine the scroll direction
    scroll_history_x[scroll_history_head] += mouse_report.x;
    scroll_history_y[scroll_history_head] += mouse_report.y;

    // Calculate the absolute x/y velocities for each sample in the buffer
    float vel_x = 0.0;
    float vel_y = 0.0;
    uint8_t frame_count = 0;
    int8_t i_tail = scroll_history_tail;
    int8_t i = (scroll_history_tail + 1) % SCROLL_HISTORY_SIZE;

    while (i != (scroll_history_head + 1) % SCROLL_HISTORY_SIZE) {
        uint16_t t_elapsed = timer_elapsed(scroll_history_t[i]) - timer_elapsed(scroll_history_t[i_tail]);
        vel_x += (float)abs(scroll_history_x[i]) / (float)t_elapsed;
        vel_y += (float)abs(scroll_history_y[i]) / (float)t_elapsed;
        ++frame_count;
        i_tail = i;
        i = (i + 1) % SCROLL_HISTORY_SIZE;
    }

    // Take the average velocities over the full buffer period
    vel_x = fabsf(vel_x / (float)frame_count);
    vel_y = fabsf(vel_y / (float)frame_count);

    if (vel_x > 0 || vel_y > 0) {
        autosnap_idle_timer = 0;
        if (TOLERANCE_ADJUSTED_VEL(vel_y) > vel_x) {
            set_scroll_autosnap_axis(AXIS_VERT);
        } else if (TOLERANCE_ADJUSTED_VEL(vel_x) > vel_y) {
            set_scroll_autosnap_axis(AXIS_HORZ);
        }
    }
    #ifdef SCROLL_AUTOSNAP_IDLE_TIMEOUT
    else if (!autosnap_idle_timer) {
        autosnap_idle_timer = timer_read();
    } else if (timer_elapsed(autosnap_idle_timer) > SCROLL_AUTOSNAP_IDLE_TIMEOUT) {
        // Reset the auto-snap axis if no scrolling has occurred for a while
        reset_autosnap_axis();
    }
    #endif

    return mouse_report;
}

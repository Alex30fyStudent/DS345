#ifndef DS45_GESTURE_H
#define DS45_GESTURE_H

/* DS345 addition: configurable DualSense tap and swipe recognition, 2026-12-30. */
#include <stdint.h>

enum {
	DS45_GESTURE_NONE = 0,
	DS45_GESTURE_TAP,
	DS45_GESTURE_SWIPE_UP,
	DS45_GESTURE_SWIPE_RIGHT,
	DS45_GESTURE_SWIPE_DOWN,
	DS45_GESTURE_SWIPE_LEFT
};

typedef struct {
	uint16_t x;
	uint16_t y;
	uint16_t last_x;
	uint16_t last_y;
	uint16_t started_ms;
	uint8_t  id;
	uint8_t  active;
	uint8_t  cancelled;
	uint8_t  moved;       /* left the tap radius once: can never be a tap */
} ds45_gesture_state_t;

static inline void ds45_gesture_reset(ds45_gesture_state_t *state)
{
	state->active = 0;
	state->cancelled = 0;
}

static inline uint32_t ds45_abs_delta(uint16_t a, uint16_t b)
{
	return a > b ? (uint32_t)a - b : (uint32_t)b - a;
}

#define DS45_SWIPE_MIN 350
#define DS45_TAP_RADIUS 80
#define DS45_TAP_MS     250
#define DS45_SWIPE_MS   800

static inline int ds45_gesture_feed_min(ds45_gesture_state_t *state,
                                        int active, uint8_t id,
                                        uint16_t x, uint16_t y,
                                        uint32_t now_ms, int second_active,
                                        uint32_t swipe_min)
{
	uint32_t dx, dy, elapsed;

	if (second_active) {
		if (state->active)
			state->cancelled = 1;
		return DS45_GESTURE_NONE;
	}

	if (active) {
		if (!state->active) {
			state->x = x;
			state->y = y;
			state->id = id;
			state->active = 1;
			state->cancelled = 0;
			state->moved = 0;
			state->started_ms = (uint16_t)now_ms;
		} else if (state->id != id) {
			state->cancelled = 1;
		}
		state->last_x = x;
		state->last_y = y;
		if (ds45_abs_delta(state->x, x) > DS45_TAP_RADIUS ||
		    ds45_abs_delta(state->y, y) > DS45_TAP_RADIUS)
			state->moved = 1;
		return DS45_GESTURE_NONE;
	}

	if (!state->active)
		return DS45_GESTURE_NONE;

	state->active = 0;
	if (state->cancelled) {
		state->cancelled = 0;
		return DS45_GESTURE_NONE;
	}

	dx = ds45_abs_delta(state->x, state->last_x);
	dy = ds45_abs_delta(state->y, state->last_y);
	elapsed = (uint16_t)((uint16_t)now_ms - state->started_ms);
	if (!state->moved)
		return elapsed <= DS45_TAP_MS ? DS45_GESTURE_TAP : DS45_GESTURE_NONE;
	if (elapsed > DS45_SWIPE_MS)
		return DS45_GESTURE_NONE;
	if (dx >= swipe_min && dx > dy)
		return state->last_x > state->x ? DS45_GESTURE_SWIPE_RIGHT :
		                      DS45_GESTURE_SWIPE_LEFT;
	if (dy >= swipe_min && dy > dx)
		return state->last_y > state->y ? DS45_GESTURE_SWIPE_DOWN :
		                      DS45_GESTURE_SWIPE_UP;
	return DS45_GESTURE_NONE;
}

static inline int ds45_gesture_feed(ds45_gesture_state_t *state,
                                    int active, uint8_t id,
                                    uint16_t x, uint16_t y,
                                    uint32_t now_ms, int second_active)
{
	return ds45_gesture_feed_min(state, active, id, x, y, now_ms,
	                             second_active, DS45_SWIPE_MIN);
}

#endif

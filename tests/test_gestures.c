#include <assert.h>

/* DS345 gesture recognizer tests, 2026-12-30. */
#include "../src/gesture.h"

static int feed(int start_x, int start_y, int end_x, int end_y,
                unsigned elapsed_ms)
{
	ds45_gesture_state_t state = { 0 };

	assert(ds45_gesture_feed(&state, 1, 7, (uint16_t)start_x,
	                         (uint16_t)start_y, 100, 0) == DS45_GESTURE_NONE);
	assert(ds45_gesture_feed(&state, 1, 7, (uint16_t)end_x,
	                         (uint16_t)end_y, 100 + elapsed_ms - 1, 0) ==
	       DS45_GESTURE_NONE);
	return ds45_gesture_feed(&state, 0, 7, (uint16_t)end_x,
	                         (uint16_t)end_y, 100 + elapsed_ms, 0);
}

int main(void)
{
	ds45_gesture_state_t state = { 0 };

	assert(feed(900, 500, 920, 510, 200) == DS45_GESTURE_TAP);
	assert(feed(900, 500, 900, 100, 500) == DS45_GESTURE_SWIPE_UP);
	assert(feed(900, 500, 1400, 500, 500) == DS45_GESTURE_SWIPE_RIGHT);
	assert(feed(900, 500, 900, 1000, 500) == DS45_GESTURE_SWIPE_DOWN);
	assert(feed(900, 500, 400, 500, 500) == DS45_GESTURE_SWIPE_LEFT);
	assert(feed(900, 500, 940, 510, 300) == DS45_GESTURE_NONE);
	assert(feed(900, 500, 1300, 510, 900) == DS45_GESTURE_NONE);

	assert(ds45_gesture_feed(&state, 1, 4, 500, 500, 100, 0) ==
	       DS45_GESTURE_NONE);
	assert(ds45_gesture_feed(&state, 1, 4, 900, 500, 200, 0) ==
	       DS45_GESTURE_NONE);
	assert(ds45_gesture_feed(&state, 0, 4, 0, 0, 300, 0) ==
	       DS45_GESTURE_SWIPE_RIGHT);

	ds45_gesture_feed(&state, 1, 1, 800, 500, 10, 0);
	ds45_gesture_feed(&state, 1, 1, 900, 500, 20, 1);
	assert(ds45_gesture_feed(&state, 0, 1, 900, 500, 100, 0) ==
	       DS45_GESTURE_NONE);

	ds45_gesture_feed(&state, 1, 2, 800, 500, 200, 0);
	assert(ds45_gesture_feed(&state, 1, 3, 800, 500, 250, 0) ==
	       DS45_GESTURE_NONE);
	assert(ds45_gesture_feed(&state, 0, 3, 800, 500, 300, 0) ==
	       DS45_GESTURE_NONE);
	return 0;
}

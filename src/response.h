#ifndef DS45_RESPONSE_H
#define DS45_RESPONSE_H

/* DS345 addition: dead zones and outer range of sticks and triggers.
 * Integers only and no tables, so it also builds into a kernel payload.
 * app/template.html has the same steps in JavaScript (stick(), trigger());
 * tests/vectors.json holds both to the same results. */
#include <stdint.h>

#define DS45_FULL_MIN 50         /* percent */
#define DS45_DEAD_MAX 40

struct ds45_range {
	uint8_t dead;            /* percent of the travel that does nothing */
	uint8_t full;            /* percent of the travel that gives 100 % */
};

static inline int ds45_range_ok(const struct ds45_range *r)
{
	return r->dead <= DS45_DEAD_MAX && r->full >= DS45_FULL_MIN && r->full <= 100;
}

/* One stick, p[0] = x, p[1] = y, 128 = centre. The dead zone is round and the
 * rest is stretched over the whole travel. "full" works per axis: that is what
 * fills the corners, as on a DualShock 3, which reaches them further than a
 * DualSense does. 0 and 100 leave the bytes as they are. */
static inline __attribute__((always_inline)) void
ds45_stick(uint8_t *p, const struct ds45_range *r)
{
	int32_t v[2], dz = r->dead * 1024 / 100, i;
	uint32_t n, m = 0, b;
	int64_t o;

	if (!r->dead && r->full == 100)
		return;
	for (i = 0; i < 2; i++) {        /* 128 steps below the centre, 127 above */
		v[i] = (int32_t)p[i] - 128;
		v[i] = v[i] < 0 ? v[i] * 8 : v[i] * 1024 / 127;
	}
	n = (uint32_t)(v[0] * v[0] + v[1] * v[1]);
	for (b = 1U << 10; b; b >>= 1)   /* square root */
		if ((m | b) * (m | b) <= n)
			m |= b;
	for (i = 0; i < 2; i++) {
		o = 0;
		if ((int32_t)m > dz)
			o = (int64_t)v[i] * ((int32_t)m - dz) * 102400 /
			    ((int64_t)(1024 - dz) * (int32_t)m * r->full);
		if (o > 1024)
			o = 1024;
		if (o < -1024)
			o = -1024;
		p[i] = (uint8_t)(128 + (o < 0 ? (o * 128 - 512) / 1024 : (o * 127 + 512) / 1024));
	}
}

/* One trigger. Inside the dead zone its button bit goes too: a game may look
 * at either. */
static inline __attribute__((always_inline)) void
ds45_trigger(uint8_t *v, uint8_t *buttons, uint8_t bit, const struct ds45_range *r)
{
	int32_t lo = r->dead * 255 / 100, hi = r->full * 255 / 100, o;

	if (!r->dead && r->full == 100)
		return;
	if (*v <= lo) {
		*v = 0;
		if (r->dead)
			*buttons = (uint8_t)(*buttons & ~bit);
		return;
	}
	o = (*v - lo) * 255 / (hi - lo);
	*v = (uint8_t)(o > 255 ? 255 : o < 1 ? 1 : o);
}

#endif

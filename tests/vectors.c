/* Prints tests/vectors.json: what src/response.h and src/gesture.h give for a
 * set of inputs. tests/test_app.py holds the app's JavaScript to the same. */
#include <stdio.h>
#include "../src/response.h"
#include "../src/gesture.h"

static uint32_t seed = 345;
static uint32_t rnd(uint32_t n)
{
	seed = seed * 1103515245U + 12345U;
	return (seed >> 16) % n;
}

int main(void)
{
	static const struct ds45_range R[] = { { 0, 100 }, { 0, 90 }, { 8, 100 }, { 5, 80 }, { 40, 50 }, { 1, 99 } };
	unsigned i, k, n;
	const char *sep = "";

	printf("{\n\"stick\":[");            /* dead, full, x, y -> x, y */
	for (i = 0; i < sizeof R / sizeof *R; i++)
		for (k = 0; k < 300; k++) {
			static const uint8_t edge[] = { 0, 1, 127, 128, 129, 254, 255 };
			uint8_t in[2] = { (uint8_t)rnd(256), (uint8_t)rnd(256) }, p[2];

			if (k < 49) {
				in[0] = edge[k / 7];
				in[1] = edge[k % 7];
			}
			p[0] = in[0]; p[1] = in[1];
			ds45_stick(p, &R[i]);
			printf("%s[%d,%d,%d,%d,%d,%d]", sep, R[i].dead, R[i].full, in[0], in[1], p[0], p[1]);
			sep = ",";
		}
	printf("],\n\"trigger\":[");         /* dead, full, value -> value, bit kept */
	for (i = 0, sep = ""; i < sizeof R / sizeof *R; i++)
		for (k = 0; k < 256; k += k > 120 && k < 130 ? 1 : 3) {
			uint8_t v = (uint8_t)k, b = 0x24;

			ds45_trigger(&v, &b, 4, &R[i]);
			printf("%s[%d,%d,%u,%d,%d]", sep, R[i].dead, R[i].full, k, v, b == 0x24);
			sep = ",";
		}
	printf("],\n\"gesture\":[");         /* swipe length, then [touching, id, x, y, ms, second finger, event]... */
	for (i = 0, sep = ""; i < 400; i++) {
		ds45_gesture_state_t s = { 0 };
		uint32_t x = 300 + rnd(1300), y = 200 + rnd(600), t = 65000 + rnd(1000);
		uint32_t min = 150 + 50 * rnd(14), range = i % 3 ? 500 : 60;
		int dx = (int)rnd(range) - (int)range / 2, dy = (int)rnd(range) - (int)range / 2;

		printf("%s[%u", sep, min);
		sep = ",";
		n = 2 + rnd(4);
		for (k = 0; k <= n; k++) {
			int on = k < n, two = !rnd(25);
			uint8_t id = (uint8_t)(rnd(30) ? 5 : 6);
			int e = ds45_gesture_feed_min(&s, on, id, (uint16_t)x, (uint16_t)y, t, two, min);

			printf(",[%d,%d,%u,%u,%u,%d,%d]", on, id, x, y, t, two, e);
			t += rnd(120);
			if (k + 1 < n) {
				x = (uint32_t)((int)x + dx) & 2047;
				y = (uint32_t)((int)y + dy) & 1023;
			}
		}
		printf("]");
	}
	printf("]\n}\n");
	return 0;
}

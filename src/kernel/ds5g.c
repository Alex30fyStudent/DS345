/*
 * DS345 touchpad overlay for the DualSense and DualShock 4 kernel report path:
 * three click zones, three tap zones and four swipes become PS3 buttons, and
 * sticks and triggers get the user's dead zones and outer range.
 * DS345 addition, 2026-12-30; GPLv2, see LICENSE.
 *
 * Input layouts (Linux hid-playstation), from the first byte after the id
 * (USB 0x01) or the BT header (DualSense 0x31: 2 bytes, DS4 0x11: 3 bytes):
 *   DualSense: L2 R2 [4..5], buttons [7..9], two touch points [32..39]
 *   DS4:       buttons [4..6], L2 R2 [7..8], number of touch packets [32],
 *              then packets of 9 bytes: time, two touch points
 *   touch point: bit 7 set = no finger, id; x 12 bits; y 12 bits
 * The third button byte is PS 1, touchpad click 2, and on the DualSense mute 4,
 * which is left as it is.
 */
#include "kcommon.h"
#include "../gesture.h"
#include "../map.h"

#define DS4_PACKETS_USB 3
#define DS4_PACKETS_BT  4

static inline struct ds5g_ctx *ctx_of(u64 base)
{
	return (struct ds5g_ctx *)(base + DS5G_CTX_OFF);
}

/* 0 DualSense (Edge), 1 DualShock 4, -1 anything else: index of cfg.map */
static int pad_type(u64 dev)
{
	u16 pid;

	if (U16(dev, DEV_VID) != 0x054C)
		return -1;
	pid = U16(dev, DEV_PID);
	if (pid == 0x0CE6 || pid == 0x0DF2)
		return 0;
	if (pid == 0x05C4 || pid == 0x09CC)
		return 1;
	return -1;
}

static struct ds5g_touch_slot *slot_of(struct ds5g_ctx *c, u64 dev)
{
	struct ds5g_touch_slot *free = 0;
	int i;

	for (i = 0; i < DS5K_SLOTS; i++) {
		if (c->slot[i].dev == dev) {
			if (c->slot[i].id == S32(dev, DEV_ID))
				return &c->slot[i];
			free = &c->slot[i];
			goto reset;
		}
		if (!c->slot[i].dev && !free)
			free = &c->slot[i];
	}
	if (!free) {
		free = &c->slot[c->next_slot++ % DS5K_SLOTS];
	}
reset:
	for (i = 0; i < (int)sizeof *free; i++)
		((u8 *)free)[i] = 0;
	free->dev = dev;
	free->id = S32(dev, DEV_ID);
	return free;
}

/* e = the first button byte (same layout on both pads), t = L2, R2 travel */
static void apply_map(u8 *e, u8 *t, u32 map)
{
	switch (map) {
	case DS45_MAP_CROSS:    e[0] |= 0x20; break;
	case DS45_MAP_CIRCLE:   e[0] |= 0x40; break;
	case DS45_MAP_SQUARE:   e[0] |= 0x10; break;
	case DS45_MAP_TRIANGLE: e[0] |= 0x80; break;
	case DS45_MAP_L1:       e[1] |= 0x01; break;
	case DS45_MAP_R1:       e[1] |= 0x02; break;
	case DS45_MAP_L2:       e[1] |= 0x04; t[0] = 255; break;   /* and full analog travel */
	case DS45_MAP_R2:       e[1] |= 0x08; t[1] = 255; break;
	case DS45_MAP_L3:       e[1] |= 0x40; break;
	case DS45_MAP_R3:       e[1] |= 0x80; break;
	case DS45_MAP_START:    e[1] |= 0x20; break;
	case DS45_MAP_SELECT:   e[1] |= 0x10; break;
	case DS45_MAP_PS:       e[2] |= 0x01; break;
	case DS45_MAP_UP:       e[0] = (u8)((e[0] & 0xF0) | 0); break;
	case DS45_MAP_RIGHT:    e[0] = (u8)((e[0] & 0xF0) | 2); break;
	case DS45_MAP_DOWN:     e[0] = (u8)((e[0] & 0xF0) | 4); break;
	case DS45_MAP_LEFT:     e[0] = (u8)((e[0] & 0xF0) | 6); break;
	default:                break;
	}
}

static inline u32 zone(const struct ds5g_pad *p, u32 x)
{
	return x < p->zone[0] * 8U ? 0 : x < p->zone[1] * 8U ? 1 : 2;
}

static inline u16 touch_x(const u8 *t)
{
	return (u16)(t[1] | (t[2] & 0x0F) << 8);
}

/* one sample of both touch points; returns the button to press, if any */
static __attribute__((noinline)) u8 feed(struct ds5g_ctx *c, struct ds5g_touch_slot *s,
                                         int type, const u8 *t, u64 now)
{
	const struct ds5g_map *m = &c->cfg.map[type];
	int event = ds45_gesture_feed_min(&s->gesture, !(t[0] & 0x80), t[0] & 0x7F,
	                                  touch_x(t), (u16)(t[2] >> 4 | t[3] << 4),
	                                  (u32)(now / TB_PER_MS), !(t[4] & 0x80),
	                                  c->cfg.swipe_min);

	if (event == DS45_GESTURE_TAP)
		return m->tap[zone(&c->cfg.pad[type], s->gesture.x)];
	if (event >= DS45_GESTURE_SWIPE_UP)     /* up, right, down, left */
		return m->swipe[event - DS45_GESTURE_SWIPE_UP];
	return DS45_MAP_NONE;
}

/* ------------------------------------------------------------------------ */
/* Lightbar. ds5k and ds4k build and send every output report; they ask here
 * for the colour, and light_tick() asks them for a new report when a pattern
 * has moved on. So there is still only one sender per controller.           */
/* ------------------------------------------------------------------------ */

#define LIGHT_STEP_MS 40

static u32 player_rgb(int port, int ds4)
{
	/* ds5k's and ds4k's own colours */
	if (port == 1) return ds4 ? 0x000040 : 0x0000FF;
	if (port == 2) return ds4 ? 0x400000 : 0xFF0000;
	if (port == 3) return ds4 ? 0x004000 : 0x00FF00;
	if (port == 4) return ds4 ? 0x200020 : 0xFF00FF;
	if (port == 5) return ds4 ? 0x201000 : 0xFF8000;
	if (port == 6) return ds4 ? 0x001010 : 0x00FFFF;
	return ds4 ? 0x101010 : 0xFFFFFF;
}

/* a to b, f 0..256; both scaled by the brightness */
static __attribute__((noinline)) u32 mix(const u8 *a, const u8 *b, u32 f, u32 bright)
{
	u32 rgb = 0;
	int i;

	for (i = 0; i < 3; i++)
		rgb = rgb << 8 | ((a[i] * (256 - f) + b[i] * f) >> 8) * bright / 255;
	return rgb;
}

long ds5g_light(u64 dev, u64 port, u64 battery, u64 base)
{
	struct ds5g_ctx *c = ctx_of(base);
	int type = pad_type(dev);
	const struct ds5g_light *l;
	u8 col[3];
	u32 p, tri, i, seg, up, lv;

	if (!port || type < 0)               /* no player yet: dark */
		return 0;
	l = &c->cfg.light[type];
	p = (u32)(timebase() / TB_PER_MS % l->period) * 512 / l->period;
	tri = p < 256 ? p : 512 - p;         /* 0..256..0 over one period */
	col[0] = col[1] = col[2] = 0;

	switch (l->mode) {
	case LIGHT_PLAYER:
		return player_rgb((int)port, type);
	case LIGHT_OFF:
		return 0;
	case LIGHT_BREATHE:
		return mix(col, l->rgb[0], tri, l->bright);
	case LIGHT_BLINK:
		return mix(l->rgb[0], col, p < 256 ? 0 : 256, l->bright);
	case LIGHT_FADE:
		return mix(l->rgb[0], l->rgb[1], tri, l->bright);
	case LIGHT_FLASH:
		return mix(l->rgb[0], l->rgb[1], p < 256 ? 0 : 256, l->bright);
	case LIGHT_RAINBOW:                  /* red yellow green cyan blue magenta */
		p *= 3;                      /* 0..1535: six parts of 256 */
		seg = p >> 8;
		up = p & 255;
		i = ((seg + 1) >> 1) % 3;    /* the full channel */
		col[i] = 255;
		if (seg & 1)
			col[(i + 2) % 3] = (u8)(255 - up);
		else
			col[(i + 1) % 3] = (u8)up;
		return mix(col, col, 0, l->bright);
	case LIGHT_BATTERY:
		lv = battery & 15;
		if (lv > 10)
			lv = 10;
		col[0] = (u8)(lv <= 5 ? 255 : (10 - lv) * 51);
		col[1] = (u8)(lv >= 5 ? 255 : lv * 51);
		return mix(col, col, 0, l->bright);
	default:
		return mix(l->rgb[0], col, 0, l->bright);
	}
}

/* Ask ds5k / ds4k to send the colour again. This report is on its way to them,
 * and they send with it. */
static void light_tick(struct ds5g_ctx *c, struct ds5g_touch_slot *s, int type, u64 dev, u64 now)
{
	int mode = c->cfg.light[type].mode, i;
	u64 step = mode == LIGHT_BATTERY ? 5000 : LIGHT_STEP_MS;
	struct ds5k_slot *k;

	if (!c->k || mode == LIGHT_PLAYER)
		return;
	if (s->light_tb && (mode == LIGHT_OFF || mode == LIGHT_SOLID ||
	                    now - s->light_tb < step * TB_PER_MS))
		return;
	k = type ? ((struct ds4k_ctx *)c->k4)->slot : ((struct ds5k_ctx *)c->k)->slot;
	for (i = 0; i < DS5K_SLOTS; i++, k++)
		if (k->dev == dev && k->id == s->id) {
			k->led_port |= 0x80;
			k->pending = 1;
			s->light_tb = now;
			return;
		}
}

/* Before the touchpad: a gesture mapped to L2 or R2 is always a full press. */
static __attribute__((noinline)) void response(const struct ds5g_pad *p, u8 *e, u8 *b, u8 *trig)
{
	int i;

	for (i = 0; i < 2; i++) {
		ds45_stick(e + 2 * i, &p->stick[i]);
		ds45_trigger(trig + i, b + 1, (u8)(4 << i), &p->trigger);
	}
}

/* In front of ds4k and ds5k: turns touchpad input into button bits of the same
 * report, which they and the kernel then handle like real buttons. The report
 * is changed in place: over USB the kernel queues the next read from here, so
 * it must never see a copy on our stack. */
long ds5g_report(u64 dev, u8 *buf, u64 len, u64 flag, u64 base)
{
	struct ds5g_ctx *c = ctx_of(base);
	struct ds5g_touch_slot *s;
	const struct ds5g_pad *p;
	const u8 *t;                         /* newest touch points */
	u8 *e, *b, *trig, map = DS45_MAP_NONE, r;
	u64 now;
	int type, i, n;

	if (flag || !buf || len < 64)
		goto out;
	type = pad_type(dev);
	if (type < 0 || B8(dev, DEV_UNREG))
		goto out;
	if (buf[0] == 0x01)                  /* USB */
		e = buf + 1;
	else if (buf[0] == 0x31 && type == 0)
		e = buf + 2;
	else if (buf[0] == 0x11 && type == 1)
		e = buf + 3;
	else
		goto out;

	s = slot_of(c, dev);
	p = &c->cfg.pad[type];
	now = timebase();
	light_tick(c, s, type, dev, now);
	if (type == 0) {
		b = e + 7;
		trig = e + 4;
		t = e + 32;
		response(p, e, b, trig);
		map = feed(c, s, type, t, now);
	} else {
		b = e + 4;
		trig = e + 7;
		n = e[32];
		if (n > (buf[0] == 0x01 ? DS4_PACKETS_USB : DS4_PACKETS_BT))
			n = 0;
		t = e + 34;
		response(p, e, b, trig);
		for (i = 0; i < n; i++) {    /* 0: nothing new on the touchpad */
			t = e + 34 + 9 * i;
			r = feed(c, s, type, t, now);
			if (r)
				map = r;
		}
	}

	/* The zone is chosen when the click goes down. A click is no tap or
	 * swipe, and cancels the one that was under way. */
	if (b[2] & 0x02) {
		b[2] = (u8)(b[2] & ~0x02);
		if (!s->clicked) {
			s->clicked = 1;
			s->click_map = c->cfg.map[type].click[zone(p, s->gesture.active ? s->gesture.last_x : touch_x(t))];
		}
		s->gesture.cancelled = s->gesture.active;
		map = DS45_MAP_NONE;
		apply_map(b, trig, s->click_map);
	} else {
		s->clicked = 0;
	}

	if (map) {
		c->n_event++;
		s->map = map;
		s->hold_until = now + c->cfg.hold_ms * TB_PER_MS;
	}
	if (s->map) {
		if (now < s->hold_until)
			apply_map(b, trig, s->map);
		else
			s->map = DS45_MAP_NONE;
	}
out:
	return CALL4(c->prev_report, dev, buf, len, flag);
}

long payload_entry(u64 base, u64 *stubs)
{
	_Static_assert(DS5G_CTX_OFF + sizeof(struct ds5g_ctx) <= DS4P_CTX_OFF,
	               "gesture context reaches ds4p's");
	_Static_assert(sizeof(struct ds5g_cfg) == 72 && __builtin_offsetof(struct ds5g_cfg, pad) == 52,
	               "app/template.html writes it");
	struct ds5g_ctx *c = ctx_of(base);
	u64 vt = DS5K_VTABLE;
	u64 prev = U64(vt, DS5K_VT_REPORT);
	struct ds4k_ctx *k4;
	int i;

	if (U64(DS5K_OPD_REPORT, 8) != DS5K_TOC)
		return -1;
	if (prev == DS5K_OPD_REPORT || U64(prev, 8) != DS5K_TOC)
		return -2;

	if (c->cfg.magic != DS5G_CFG_MAGIC || !c->cfg.light[0].period || !c->cfg.light[1].period)
		return -3;
	for (i = 0; i < 2; i++) {            /* a bad range could divide by zero */
		const struct ds5g_pad *p = &c->cfg.pad[i];

		if (!ds45_range_ok(&p->stick[0]) || !ds45_range_ok(&p->stick[1]) ||
		    !ds45_range_ok(&p->trigger) || p->zone[0] > p->zone[1])
			return -3;
	}

	c->magic = DS5G_MAGIC;
	c->base = base;
	c->prev_report = prev;
	set_opd(c->opd_report, base + stubs[0]);
	/* lightbar: only on top of ds4k over ds5k, as they installed themselves */
	k4 = (struct ds4k_ctx *)(prev - __builtin_offsetof(struct ds4k_ctx, opd_report));
	if (k4->magic == DS4K_MAGIC && ((struct ds5k_ctx *)k4->k)->magic == DS5K_MAGIC &&
	    (c->cfg.light[0].mode || c->cfg.light[1].mode)) {
		c->k4 = (u64)k4;
		c->k = k4->k;
		set_opd(c->opd_light, base + stubs[1]);
		sync();
		((struct ds5k_ctx *)c->k)->light = (u64)c->opd_light;
	}
	sync();
	U64(vt, DS5K_VT_REPORT) = (u64)c->opd_report;
	sync();
	return 0;
}

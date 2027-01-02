/*
 * Runs the compiled PowerPC payloads against a fake LV2 (tests/run_payload.sh):
 * ds5k, ds4k and the touch payload are loaded in the plugin's order, reports go
 * in through the vtable, and the fake kernel decoder at the end records them.
 * It proves the logic and the hook chain, not the behaviour of a real console.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "../src/kernel/kcommon.h"
#include "../src/map.h"

static u8 got[96], dev[0x400] __attribute__((aligned(16)));
static u64 got_len, got_ptr, zero[64];

long k_report(u64 d, u8 *buf, u64 len, u64 flag)
{
	(void)d; (void)flag;
	memcpy(got, buf, len);
	got_len = len;
	got_ptr = (u64)buf;
	return 0;
}
/* the hooked kernel OPD carries the kernel's TOC: switch to ours (kept at +0x10) */
__asm__(".text\n k_tramp: lis 2,DS5K_BASE@h; ld 2,0x10(2); b .k_report\n"
        ".set DS5K_BASE,0x40000000\n .globl k_tramp\n");
extern char k_tramp[];

/* output reports, over USB and Bluetooth: the last one and how many */
static u8 out[96];
static int out_len, n_out;
long k_usb(u64 id, u8 *b, u64 len)
{
	(void)id;
	memcpy(out, b, out_len = (int)len);
	n_out++;
	return 0;
}
long k_bt(u64 addr, u64 zero_, u64 chan, u8 *b, u64 len)
{
	assert(addr == 0x112233445566ULL && !zero_ && chan == 2);
	return k_usb(0, b, len);
}
__asm__(".text\n k_tramp_usb: lis 2,DS5K_BASE@h; ld 2,0x10(2); b .k_usb\n"
        " k_tramp_bt: lis 2,DS5K_BASE@h; ld 2,0x10(2); b .k_bt\n .globl k_tramp_usb, k_tramp_bt\n");
extern char k_tramp_usb[], k_tramp_bt[];

static long load(const char *file, const struct ds5g_cfg *cfg, u8 **where)
{
	u8 *m = mmap(0, 0x4000, 7, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	u64 opd[3] = { (u64)m, DS5K_TOC, 0 };
	FILE *f = fopen(file, "rb");

	assert(f && fread(m, 1, 0x2000, f) == 0x2000 && fgetc(f) == EOF);
	fclose(f);
	if (cfg) {
		memcpy(m + DS5G_CTX_OFF, cfg, sizeof *cfg);
		/* the prebuilt plugin fills in ds4p's context before loading */
		memset(m + DS4P_CTX_OFF, 0xA5, 0x2000 - DS4P_CTX_OFF);
	}
	*where = m;
	__sync_synchronize();
	return ((long (*)(void))opd)();
}

static void ms(unsigned n)
{
	*(volatile u64 *)DS5K_K(0x20) += n * TB_PER_MS;
}

#ifdef PLUGIN
/* The plugin's own loader (src/native.c), its system calls sent to the fake
 * kernel and its files to a directory. */
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
static const char *dir;
static char marks[8192];
static u64 fake_sc(u64 n, u64 a, u64 b, u64 c, u64 d)
{
	static u64 next;
	(void)b;
	if (n == 6)                             /* peek */
		return U64(a, 0);
	if (n == 7)                             /* poke */
		return U64(a, 0) = b;
	assert(n == 8 && a == 0x6CE1 && c == 0x2000);   /* Cobra: run payload */
	{
		u8 *m = (u8 *)DS5K_K(0x500000 + 0x4000 * next++);
		u64 opd[3] = { (u64)m, DS5K_TOC, 0 };
		memcpy(m, (void *)b, c);
		*(u64 *)d = (u64)m;
		__sync_synchronize();
		return ((long (*)(void))opd)();
	}
}
#define system_call_1(n, a)          u64 p1 = fake_sc(n, a, 0, 0, 0); (void)p1
#define system_call_2(n, a, b)       u64 p1 = fake_sc(n, a, b, 0, 0); (void)p1
#define system_call_4(n, a, b, c, d) u64 p1 = fake_sc(n, a, b, c, d); (void)p1
#define return_to_user_prog(t)       return (t)p1
#define CELL_FS_SUCCEEDED 0
#define CELL_FS_O_WRONLY O_WRONLY
#define CELL_FS_O_CREAT  O_CREAT
#define CELL_FS_O_TRUNC  O_TRUNC
static int cellFsOpen(const char *f, int fl, int *fd, void *a, int n)
{
	char path[512];
	(void)a; (void)n;
	snprintf(path, sizeof path, "%s/%s", dir, strrchr(f, '/') + 1);
	*fd = open(path, fl, 0666);
	return *fd < 0;
}
static int cellFsWrite(int fd, const void *p, uint64_t n, uint64_t *w) { *w = write(fd, p, n); return 0; }
static void cellFsClose(int fd) { close(fd); }
#include "../src/native.c"
int ds45_read_file(const char *f, char *out, int cap)
{
	int fd, n;
	if (cellFsOpen(f, O_RDONLY, &fd, 0, 0))
		return -1;
	n = read(fd, out, cap);
	close(fd);
	return n;
}
void ds45_boot_mark(const char *m) { strcat(strcat(marks, m), "\n"); }
void ds45_boot_mark_hex(const char *m, uint32_t v)
{
	sprintf(marks + strlen(marks), "%s=0x%08X\n", m, v);
}
#endif

static int usb, ds4;
static u8 st[4] = { 0x80, 0x80, 0x80, 0x80 }, l2;       /* sticks and L2 to send */

/* one report; returns the kernel's view of the three button bytes, L2 above */
static u32 rep(int touching, int x, int y, int click)
{
	static u8 buf[96];
	u8 *e = buf + (usb ? 1 : ds4 ? 3 : 2), *t = e + (ds4 ? 34 : 32);
	u8 *b = e + (ds4 ? 4 : 7);
	u64 opd = U64(DS5K_VTABLE, DS5K_VT_REPORT);

	memset(buf, 0, sizeof buf);
	buf[0] = usb ? 0x01 : ds4 ? 0x11 : 0x31;
	memcpy(e, st, 4);
	e[ds4 ? 7 : 4] = l2;
	b[1] = l2 ? 0x04 : 0;
	b[0] = 0x08;                            /* d-pad released */
	b[2] = click ? 0x02 : 0;
	if (ds4)
		e[32] = 1;
	else
		b[2] |= 0x04;                   /* mute held: must arrive untouched */
	t[0] = touching ? 0x05 : 0x85;
	t[1] = (u8)x;
	t[2] = (u8)((x >> 8) | (y & 15) << 4);
	t[3] = (u8)(y >> 4);
	t[4] = 0x80;
	CALL4(opd, dev, buf, usb ? 64 : 78, 0);
	if (usb) {
		assert(got_len == 64 && got_ptr == (u64)buf);   /* never a copy */
		b = got + 1 + (ds4 ? 4 : 7);
		if (!ds4)
			assert(b[2] & 4);
		return b[0] | b[1] << 8 | (b[2] & 3) << 16 | (u32)got[1 + (ds4 ? 7 : 4)] << 24;
	}
	assert(got_len == 10 && got[0] == 1);
	return got[5] | got[6] << 8 | (got[7] & 3) << 16 | (u32)got[8] << 24;
}

static u32 swipe(int x0, int y0, int x1, int y1)
{
	u32 r;
	assert(rep(1, x0, y0, 0) == 0x08);
	ms(20);
	assert(rep(1, x1, y1, 0) == 0x08);
	r = rep(0, x1, y1, 0);
	ms(20);
	assert(rep(0, x1, y1, 0) == r);         /* held, however fast reports are */
	ms(60);
	assert(rep(0, x1, y1, 0) == 0x08);      /* and released */
	return r;
}

static u32 crc(const u8 *p, int n)
{
	u32 c = ~0U;
	int k;
	while (n--)
		for (c ^= *p++, k = 0; k < 8; k++)
			c = c >> 1 ^ (0xEDB88320U & -(c & 1));
	return ~c;
}

/* flash red and blue on the DualSense, one dimmed colour on the DS4 */
static void test_light(u8 *ds5k, u8 *ds4k)
{
	struct ds5k_slot *s5 = ((struct ds5k_ctx *)(ds5k + DS5K_CTX_OFF))->slot;
	struct ds5k_slot *s4 = ((struct ds4k_ctx *)(ds4k + DS4K_CTX_OFF))->slot;
	static u64 hgm[32], arr[16];
	static u8 pm[64];
	int i, j, n, red, blue, player;
	const u8 *m, *rgb;

	arr[0] = (u64)dev;                      /* the pad is player 1 */
	hgm[0x60 / 8] = (u64)arr;
	pm[DS5K_PADMGR_PORTS] = 0x40;
	{
		static u64 ph, pp;
		ph = (u64)hgm; pp = (u64)pm;
		U64(DS5K_HGM_PP, 0) = (u64)&ph;
		U64(DS5K_PADMGR_PP, 0) = (u64)&pp;
	}
	for (i = 0; i < 4; i++) {
		usb = i & 1;
		ds4 = i >> 1;
		U16(dev, DEV_PID) = ds4 ? 0x09CC : 0x0CE6;
		S32(dev, DEV_ID) = 10 + i;
		rep(0, 0, 0, 0);
		for (j = 0; j < DS5K_SLOTS; j++) {
			if (s5[j].dev == (u64)dev) s5[j].bdaddr = 0x112233445566ULL;
			if (s4[j].dev == (u64)dev) s4[j].bdaddr = 0x112233445566ULL;
		}
		ms(20);
		n_out = red = blue = player = 0;
		for (j = 0; j < 210; j++, ms(4)) {      /* over two rounds */
			n = n_out;
			rep(0, 0, 0, 0);
			if (n_out == n)
				continue;
			assert(out_len == (usb ? ds4 ? 32 : 48 : 79));
			if (!usb) {
				u32 c = crc(out, 75);
				assert(out[0] == 0xA2 && out[1] == (ds4 ? 0x11 : 0x31));
				assert(out[75] == (u8)c && out[78] == (u8)(c >> 24));
			}
			m = out + (usb ? 1 : 4);
			rgb = m + (ds4 ? 5 : 44);
			if (ds4) {
				assert(m[0] & 2);
				if (rgb[2])
					assert(rgb[0] == 8 && rgb[1] == 16 && rgb[2] == 24);
				blue += rgb[2] == 24;
				continue;
			}
			assert(m[1] == 0x14 || m[1] == 0x04);
			player += m[1] == 0x14;         /* player LEDs: only on a change */
			red += rgb[0] == 255 && !rgb[2];
			blue += rgb[2] == 255 && !rgb[0];
		}
		printf("light %s %s: %d reports, %d with player LEDs\n", ds4 ? "DS4" : "DS5",
		       usb ? "USB" : "BT", n_out, player);
		if (ds4)
			assert(blue && n_out <= 3);
		else
			assert(red >= 6 && blue >= 6 && player <= 2 && n_out <= 30);
	}
	{       /* the other patterns, straight from the callback */
		struct ds5k_ctx *k = (struct ds5k_ctx *)(ds5k + DS5K_CTX_OFF);
		struct ds5g_light *l = &((struct ds5g_ctx *)(k->light - __builtin_offsetof(struct ds5g_ctx, opd_light)))->cfg.light[0];
		U16(dev, DEV_PID) = 0x0CE6;
#define RGB(port, bat) ((u32)CALL3(k->light, dev, port, bat))
		l->mode = LIGHT_BATTERY;
		assert(RGB(1, 10) == 0x00FF00 && RGB(1, 5) == 0xFFFF00 && RGB(1, 0x20) == 0xFF0000);
		assert(RGB(0, 10) == 0);        /* no player yet: dark */
		l->mode = LIGHT_OFF;
		assert(RGB(1, 10) == 0);
		l->mode = LIGHT_PLAYER;
		assert(RGB(1, 10) == 0x0000FF && RGB(2, 10) == 0xFF0000);
		l->mode = LIGHT_RAINBOW;
		for (j = n = 0; j < 100; j++, ms(4)) {
			u32 c = RGB(1, 10), hi = 0, lo = 255;
			for (i = 0; i < 24; i += 8) {
				if ((c >> i & 255) > hi) hi = c >> i & 255;
				if ((c >> i & 255) < lo) lo = c >> i & 255;
			}
			assert(hi == 255 && lo == 0);   /* always a full, pure colour */
			for (i = 0; i < 3; i++)
				if ((c >> 8 * i & 255) == 255) n |= 1 << i;
		}
		assert(n == 7);
		l->mode = LIGHT_BREATHE;
		for (j = 0, red = 255, blue = 0; j < 110; j++, ms(4)) {
			int c = (int)(RGB(1, 10) >> 16);
			if (c < red) red = c;
			if (c > blue) blue = c;
		}
		assert(red < 10 && blue > 245);
	}
}

#define GOT(a, b, c, d) (got[1] == (a) && got[2] == (b) && got[3] == (c) && got[4] == (d))

/* dividers, dead zones and outer range, changed in the running payload */
static void test_response(void)
{
	struct ds5g_pad *p = ((struct ds5g_ctx *)(U64(DS5K_VTABLE, DS5K_VT_REPORT) -
	                      __builtin_offsetof(struct ds5g_ctx, opd_report)))->cfg.pad;
	struct ds5g_pad keep[2];
	int i;

	memcpy(keep, p, sizeof keep);
	for (i = 0; i < 4; i++) {
		usb = i & 1;
		ds4 = i >> 1;
		U16(dev, DEV_PID) = ds4 ? 0x09CC : 0x0CE6;
		S32(dev, DEV_ID) = 20 + i;
		memcpy(p, keep, sizeof keep);
		st[0] = 3; st[1] = 250; st[2] = 131; st[3] = 77; l2 = 9;
		assert(rep(0, 0, 0, 0) == 0x09000408 && GOT(3, 250, 131, 77));  /* off: untouched */

		p[!ds4].zone[0] = p[!ds4].zone[1] = 0;          /* the other pad's: no effect */
		p[!ds4].stick[0].dead = 40;
		p[ds4] = (struct ds5g_pad){ { 30, 210 }, { { 0, 90 }, { 10, 100 } }, { 20, 80 } };
		st[0] = 27; st[1] = 228; st[2] = 120; st[3] = 135; l2 = 51;
		assert(rep(0, 0, 0, 0) == 0x08);                /* L2 inside its dead zone */
		assert(GOT(16, 239, 128, 128));                 /* corner filled, right stick quiet */
		st[0] = 0; st[1] = 128; st[2] = 255; st[3] = 128; l2 = 52;
		assert(rep(0, 0, 0, 0) == 0x01000408 && GOT(0, 128, 255, 128));
		l2 = 210;
		assert(rep(0, 0, 0, 0) == 0xFF000408);
		st[0] = st[1] = st[2] = st[3] = 0x80; l2 = 0;
		assert(rep(0, 0, 0, 0) == 0x08);
		assert(swipe(230, 500, 232, 500) == 0x1008);    /* left of 240 */
		assert(swipe(250, 500, 252, 500) == 0x28);      /* now center */
		assert(swipe(1670, 500, 1672, 500) == 0x28);
		assert(swipe(1690, 500, 1692, 500) == 0x48);    /* right of 1680 */
		assert(swipe(1200, 500, 500, 500) == 0xFF000408);   /* gesture L2: still full */
		assert(rep(1, 250, 500, 1) == 0x2008);          /* click center: Start */
		assert(rep(0, 250, 500, 0) == 0x08);
	}
	memcpy(p, keep, sizeof keep);
}

int main(int argc, char **argv)
{
	/* the DS4 gets the same mapping with left and right click swapped */
	struct ds5g_cfg cfg = { DS5G_CFG_MAGIC, {
		{ { DS45_MAP_L1, DS45_MAP_START, DS45_MAP_R1 },
		  { DS45_MAP_SELECT, DS45_MAP_CROSS, DS45_MAP_CIRCLE },
		  { DS45_MAP_TRIANGLE, DS45_MAP_RIGHT, DS45_MAP_PS, DS45_MAP_L2 } },
		{ { DS45_MAP_R1, DS45_MAP_START, DS45_MAP_L1 },
		  { DS45_MAP_SELECT, DS45_MAP_CROSS, DS45_MAP_CIRCLE },
		  { DS45_MAP_TRIANGLE, DS45_MAP_RIGHT, DS45_MAP_PS, DS45_MAP_L2 } } }, 350, 60,
		{ { LIGHT_PLAYER, 255, 400, { { 255, 0, 0 }, { 0, 0, 255 } } },
		  { LIGHT_PLAYER, 128, 400, { { 0x10, 0x20, 0x30 } } } },
		{ { { 80, 160 }, { { 0, 100 }, { 0, 100 } }, { 0, 100 } },
		  { { 80, 160 }, { { 0, 100 }, { 0, 100 } }, { 0, 100 } } }, 0 };
	u8 *a, *b, *touch;
	u64 v;
	int i;

	assert(argc >= 2);
	assert(mmap((void *)DS5K_K(0), 0x600000, 7, MAP_PRIVATE | MAP_ANONYMOUS |
	            MAP_FIXED_NOREPLACE, -1, 0) == (void *)DS5K_K(0));
	U64(DS5K_K(0x10), 0) = ((u64 *)k_report)[1];
	U64(DS5K_OPD_REPORT, 0) = (u64)k_tramp;
	U64(DS5K_OPD_REPORT, 8) = DS5K_TOC;
	U64(DS5K_VTABLE, DS5K_VT_REPORT) = DS5K_OPD_REPORT;
	U64(DS5K_VTABLE, DS5K_VT_READ) = DS5K_OPD_READ;
	U64(DS5K_VTABLE, DS5K_VT_READ40) = DS5K_OPD_READ40;
	U64(DS5K_VTABLE, DS5K_VT_IOCTL) = DS5K_OPD_IOCTL;
	U64(DS5K_OPD_HID_SEND, 0) = (u64)k_tramp_usb;
	U64(DS5K_OPD_HID_SEND, 8) = DS5K_TOC;
	U64(DS5K_OPD_L2CAP_SEND, 0) = (u64)k_tramp_bt;
	U64(DS5K_OPD_L2CAP_SEND, 8) = DS5K_TOC;
	U64(DS5K_PADMGR_PP, 0) = U64(DS5K_HGM_PP, 0) = U64(DS5K_HIDLIST_PP, 0) = (u64)zero;
	U64(DS5K_TOC_RXBUF, 0) = DS5K_RXBUF_ORIG;
	U64(DS5K_TOC_RXBUF1, 0) = DS5K_RXBUF_ORIG + 1;
	*(u32 *)DS5K_RX_LI1 = 0x38A00041;
	*(u32 *)DS5K_RX_LI2 = *(u32 *)DS5K_RX_LI3 = 0x38E00041;
	U16(dev, DEV_VID) = 0x054C;
	U16(dev, DEV_PID) = 0x0CE6;

#ifdef PLUGIN
	(void)a; (void)b; (void)touch; (void)v; (void)load;
	dir = argv[1];
	{       /* write the mapping into the file, as the app does */
		int fd;
		assert(!cellFsOpen("/ds5g.bin", O_WRONLY, &fd, 0, 0));
		assert(pwrite(fd, &cfg, sizeof cfg, DS5G_CTX_OFF) == sizeof cfg);
		close(fd);
	}
	native_load_kernel();
	fputs(marks, stdout);
	assert(strstr(marks, "ds5k_hooked") && strstr(marks, "ds4k_hooked") && strstr(marks, "ds5g_hooked"));
	for (i = 0; i < 600; i++)
		native_poll();
#else
	assert(load(argv[3], &cfg, &touch) == -2);      /* not without ds5k */
	assert(load(argv[1], 0, &a) == 0);
	assert(load(argv[2], 0, &b) == 0);
	v = U64(DS5K_VTABLE, DS5K_VT_REPORT);
	if (argc > 4) {
		cfg.light[0].mode = LIGHT_FLASH;
		cfg.light[1].mode = LIGHT_SOLID;
	}
	cfg.magic = 0;
	assert(load(argv[3], &cfg, &touch) == -3);      /* no mapping: stays out */
	assert(U64(DS5K_VTABLE, DS5K_VT_REPORT) == v);
	cfg.magic = DS5G_CFG_MAGIC;
	cfg.pad[1].trigger.full = 0;
	assert(load(argv[3], &cfg, &touch) == -3);      /* a range that divides by zero */
	cfg.pad[1].trigger.full = 100;
	assert(load(argv[3], &cfg, &touch) == 0);
	assert(U64(DS5K_VTABLE, DS5K_VT_REPORT) != v);

#endif
	for (i = 0; i < 4; i++) {
		usb = i & 1;
		ds4 = i >> 1;
		U16(dev, DEV_PID) = ds4 ? 0x09CC : 0x0CE6;
		S32(dev, DEV_ID) = i;                   /* a new connection */
		assert(rep(0, 0, 0, 0) == 0x08);
		assert(swipe(300, 500, 305, 502) == 0x1008);    /* tap left: Select */
		assert(swipe(900, 500, 905, 502) == 0x28);      /* center: Cross */
		assert(swipe(1700, 500, 1705, 502) == 0x48);    /* right: Circle */
		assert(swipe(900, 900, 900, 300) == 0x88);      /* up: Triangle */
		assert(swipe(500, 500, 1200, 500) == 0x02);     /* right: d-pad right */
		assert(swipe(900, 300, 900, 900) == 0x010008);  /* down: PS */
		assert(swipe(1200, 500, 500, 500) == 0xFF000408); /* left: L2, full travel */
		/* a swipe is never a tap: too short, or back to where it began */
		assert(swipe(900, 500, 1100, 500) == 0x08);
		assert(rep(1, 900, 500, 0) == 0x08);
		assert(rep(1, 1300, 500, 0) == 0x08);
		assert(rep(1, 900, 500, 0) == 0x08);
		assert(rep(0, 900, 500, 0) == 0x08);
		/* clicks: the third where it went down, no tap afterwards */
		assert(rep(1, 300, 500, 0) == 0x08);
		assert(rep(1, 300, 500, 1) == (ds4 ? 0x0208 : 0x0108));
		assert(rep(1, 1500, 500, 1) == (ds4 ? 0x0208 : 0x0108));
		assert(rep(1, 1500, 500, 0) == 0x08);
		assert(rep(0, 1500, 500, 0) == 0x08);
		assert(rep(1, 960, 500, 1) == 0x2008);          /* center: Start */
		assert(rep(0, 960, 500, 0) == 0x08);
		assert(rep(1, 1500, 500, 1) == (ds4 ? 0x0108 : 0x0208));
		assert(rep(0, 1500, 500, 0) == 0x08);
	}
	test_response();
	if (argc > 4)
		test_light(a, b);
	/* charging only: never touched */
	usb = 1; ds4 = 0;
	U16(dev, DEV_PID) = 0x0CE6;
	B8(dev, DEV_UNREG) = 1;
	assert(rep(1, 300, 500, 1) == 0x020008);
	B8(dev, DEV_UNREG) = 0;
	/* another controller passes through unchanged */
	U16(dev, DEV_PID) = 0x0268;
	assert(rep(1, 300, 500, 1) == 0x020008);
	puts("payload test OK");
	return 0;
}

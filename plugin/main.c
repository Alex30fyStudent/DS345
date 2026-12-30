/*
 * DS345 VSH plugin, built with the open PSL1GHT SDK (no Cell SDK).
 *
 * Only the part of DualBridge that is used in NATIVE mode: load the kernel
 * payloads through Cobra (src/native.c), then keep the pairing files up to
 * date. The older virtual-pad modes stay in src/ for Cell SDK builds.
 * GPLv2, see LICENSE.
 */
#include <string.h>
#include <sys/moduleexport.h>
#include <sys/systime.h>
#include <vsh/plugin.h>
#include <cell/cell_fs.h>
#include "ds45pad.h"

SYS_MODULE_INFO(DS345, 0, 1, 0);
SYS_MODULE_START(ds345_start);
SYS_MODULE_STOP(ds345_stop);

#define POLL_US   10000          /* as POLL_MS = 10 in ds45pad.txt */
#define LOG_MAX   65536

static vsh_plugin_thread worker;
static int s_log_len;

/* Boot trace: one line before each step, the file closed after every line, so
 * it shows how far a hanging console got. A new file per boot. */
static void log_line(const char *line, int len)
{
	uint64_t written;
	int fd, flags = CELL_FS_O_WRONLY | CELL_FS_O_CREAT;

	if (s_log_len > LOG_MAX)
		return;
	flags |= s_log_len ? CELL_FS_O_APPEND : CELL_FS_O_TRUNC;
	if (cellFsOpen(DS45_BOOT_FILE, flags, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return;
	cellFsWrite(fd, line, (uint64_t)len, &written);
	cellFsClose(fd);
	s_log_len += len;
}

void ds45_boot_mark(const char *stage)
{
	char line[64];
	int i;

	for (i = 0; stage[i] && i < (int)sizeof line - 1; i++)
		line[i] = stage[i];
	line[i++] = '\n';
	log_line(line, i);
}

void ds45_boot_mark_hex(const char *stage, uint32_t value)
{
	char line[80];
	int i, d;

	for (i = 0; stage[i] && i < 60; i++)
		line[i] = stage[i];
	line[i++] = '=';
	line[i++] = '0';
	line[i++] = 'x';
	for (d = 28; d >= 0; d -= 4) {
		int n = (int)(value >> d) & 15;
		line[i++] = (char)(n < 10 ? '0' + n : 'A' + n - 10);
	}
	line[i++] = '\n';
	log_line(line, i);
}

int ds45_read_file(const char *path, char *out, int cap)
{
	uint64_t n = 0;
	int fd, r;

	if (cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return -1;
	r = cellFsRead(fd, out, (uint64_t)cap, &n);
	cellFsClose(fd);
	return r == CELL_FS_SUCCEEDED ? (int)n : -1;
}

static void run(vsh_plugin_thread *t)
{
	ds45_boot_mark("start");
	ds45_boot_mark("DS345-psl1ght-3");
	native_load_kernel();
	ds45_boot_mark("native_loop");
	while (!vshPluginShouldStop(t)) {
		sysUsleep(POLL_US);
		native_poll();
	}
	ds45_boot_mark("stopped");       /* the payloads stay in the kernel */
}

int ds345_start(size_t args, void *argp)
{
	(void)args; (void)argp;
	return vshPluginThreadStart(&worker, run, 1000, 0x4000, "ds345") ?
	       SYS_PRX_NO_RESIDENT : SYS_PRX_RESIDENT;
}

int ds345_stop(size_t args, void *argp)
{
	(void)args; (void)argp;
	vshPluginThreadStop(&worker);
	return SYS_PRX_STOP_OK;
}

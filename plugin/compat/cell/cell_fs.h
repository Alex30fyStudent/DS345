/* The Cell SDK file calls src/ uses, on PSL1GHT's LV2 system calls. */
#ifndef DS345_COMPAT_CELL_FS_H
#define DS345_COMPAT_CELL_FS_H
#include <sys/file.h>
#include <lv2/sysfs.h>

#define CELL_FS_SUCCEEDED 0
#define CELL_FS_O_RDONLY  SYS_O_RDONLY
#define CELL_FS_O_WRONLY  SYS_O_WRONLY
#define CELL_FS_O_CREAT   SYS_O_CREAT
#define CELL_FS_O_TRUNC   SYS_O_TRUNC
#define CELL_FS_O_APPEND  SYS_O_APPEND

static inline int cellFsOpen(const char *path, int flags, int *fd, const void *arg, u64 size)
{
	s32 h = -1, r = sysLv2FsOpen(path, flags, &h, 0666, arg, size);

	*fd = h;
	return r;
}
static inline int cellFsClose(int fd) { return sysLv2FsClose(fd); }
static inline int cellFsRead(int fd, void *p, uint64_t n, uint64_t *done)
{
	u64 d = 0;
	s32 r = sysLv2FsRead(fd, p, n, &d);

	if (done)
		*done = d;
	return r;
}
static inline int cellFsWrite(int fd, const void *p, uint64_t n, uint64_t *done)
{
	u64 d = 0;
	s32 r = sysLv2FsWrite(fd, p, n, &d);

	if (done)
		*done = d;
	return r;
}
#endif

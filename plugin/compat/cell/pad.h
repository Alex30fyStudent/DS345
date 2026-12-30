/* ds45pad.h only names the type; the native plugin never uses libpad. */
#ifndef DS345_COMPAT_CELL_PAD_H
#define DS345_COMPAT_CELL_PAD_H
#include <stdint.h>
typedef struct { int32_t len; uint16_t button[64]; } CellPadData;
#endif

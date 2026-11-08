#ifndef DESKLIGHT_FORMAT_H
#define DESKLIGHT_FORMAT_H
#include <stddef.h>
/* Integer-only formats used by the wire protocol: %s, %u, %d, %lu,
 * %ld, %X/%lX and zero-padded widths. snprintf return/truncation rules. */
int desk_format(char *out,size_t capacity,const char *format,...);
#endif

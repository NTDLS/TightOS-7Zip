// What 7-Zip expects of Linux that newlib does not have. TightOS has no device files.
#ifndef _SEVENZIP_PORT_SYSMACROS_H_
#define _SEVENZIP_PORT_SYSMACROS_H_

#include <sys/types.h>

#ifndef major
#define major(Device)	((unsigned)((Device) >> 8))
#define minor(Device)	((unsigned)((Device) & 0xFF))
#define makedev(Major, Minor)	((dev_t)(((Major) << 8) | (Minor)))
#endif

#endif

// What 7-Zip expects of Linux that newlib does not have. TightOS answers with sysconf(), so this one only has to be there.
#ifndef _SEVENZIP_PORT_SYSINFO_H_
#define _SEVENZIP_PORT_SYSINFO_H_

struct sysinfo { unsigned long totalram; unsigned int mem_unit; };

//Nothing is known this way.
static inline int sysinfo(struct sysinfo *pInfo) { (void)pInfo; return -1; }

#endif

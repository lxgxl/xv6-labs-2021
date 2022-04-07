#pragma once

#include "types.h"

struct sysinfo {
  uint64 freemem;   // amount of free memory (bytes)
  uint64 nproc;     // number of process
};

uint64 freemem_info(void);
uint64 get_unusedproc(void);
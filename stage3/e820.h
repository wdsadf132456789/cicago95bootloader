#ifndef STAGE3_E820_H
#define STAGE3_E820_H

#include <stdint.h>
#include "boot/bootinfo.h"

uint32_t e820_get_count(void);
uint64_t e820_total_ram(void);
void e820_report(void);

#endif

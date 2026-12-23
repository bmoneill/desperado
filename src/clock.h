#ifndef DESPERADO_CLOCK_H
#define DESPERADO_CLOCK_H

#include <stdint.h>

/** Milliseconds from an arbitrary point, unaffected by changes to the system time */
uint64_t clock_ms(void);

#endif

#ifndef DESPERADO_CLOCK_H
#define DESPERADO_CLOCK_H

/**
 * @file
 * The clock that time limits are measured with.
 */

#include <stdint.h>

/** Milliseconds from an arbitrary point, unaffected by changes to the system time */
uint64_t clock_ms(void);

#endif

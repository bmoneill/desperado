#ifndef DESPERADO_XBOARD_H
#define DESPERADO_XBOARD_H

/**
 * Plays using the Chess Engine Communication Protocol, which XBoard and WinBoard speak, on standard
 * input and output. Returns on "quit" or at the end of the input.
 *
 * See https://www.gnu.org/software/xboard/engine-intf.html
 */
void xboard_run(void);

#endif

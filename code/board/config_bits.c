/**
 * @file config_bits.c
 * @brief Production oscillator, PPS and debug configuration. Implementation.
 * @details See docs/architecture.md and docs/resources.md for integration boundaries.
 * @note AI-assisted documentation and refactoring. See docs/contributions.md.
 */
#include <xc.h>
#pragma config FNOSC = FRCPLL, POSCMOD = NONE, IESO = OFF
#pragma config FCKSM = CSDCMD, GCP = OFF, GWRP = OFF
#pragma config FWDTEN = OFF, JTAGEN = OFF, ICS = PGx1
/* Audio and the existing display driver each lock PPS after their own pins. */
#pragma config IOL1WAY = OFF

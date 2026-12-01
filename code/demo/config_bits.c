/* STANDALONE INPUT TEST CONFIGURATION, generated with OpenAI Codex.
 * TEAM INTEGRATION: replace these settings with the agreed board config.
 * Keep exactly one set of config pragmas. Current FRC gives nominal
 * FCY = 4 MHz, PGx1 uses pins 4/5. Test PR1 = 499 assumes this clock.
 */
#include <xc.h>
#pragma config FNOSC = FRC
#pragma config POSCMOD = NONE
#pragma config IESO = OFF
#pragma config FWDTEN = OFF
#pragma config JTAGEN = OFF
#pragma config ICS = PGx1

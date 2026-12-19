/* Host stand-ins only. Never put this directory on the XC16 include path. */
extern int _LATB10, _LATB11, _LATB12;
void watch_snapshot(void);
#define Nop() watch_snapshot()

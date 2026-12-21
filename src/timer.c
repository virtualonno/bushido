/* Root counter 1, counting horizontal blanks, free running. */

#include <kernel.h>
#include "main.h"

void InitHBlankRootCounter(void)
{
    /* Original compiled without kernel.h's unsigned short target prototype, passing -1 as 32-bit int. */
    ((long (*)(unsigned long, int, long))SetRCnt)(RCntCNT1, -1, RCntMdNOINTR);
    StartRCnt(RCntCNT1);
}

/* Nothing calls it. */
static int GetHBlankRootCounter(void)
{
    return GetRCnt(RCntCNT1);
}

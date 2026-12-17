// Match Sixify and Netsix's button-only profile while the phone is visible.
#include "quiet_pad.h"
void gameshark_pad(int visible) {
    static ULONGLONG next_check;
    if(!visible) {
        quiet_pad(PAD_NORMAL,0);
        next_check=0;
    } else {
        ULONGLONG now=GetTickCount64();
        if(now>=next_check) {
            quiet_pad(PAD_STICKS,0);
            next_check=now+250;
        }
    }
}

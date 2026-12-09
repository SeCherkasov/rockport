#include "game/frontend/animation/elapsed_time.h"
#include "core/hook.h"
#include <bit>

namespace nfs::str {
void PrintToString_6541b0(char*, unsigned, int, int, int, int);
}
namespace nfs::straight {
void NFS_THISCALL SplitTicks_654710(void* self, int* hours, int* minutes,
                                   int* seconds, int* milliseconds) {
    int ticks = *static_cast<int*>(self);
    int whole = ticks / 4000;
    int fraction = (ticks - whole * 4000) * 1000;
    int hour = whole / 3600;
    *hours = hour;
    whole -= hour * 3600;
    int minute = whole / 60;
    *minutes = minute;
    *seconds = whole - minute * 60;
    *milliseconds = fraction / 4000;
}
} // namespace nfs::straight

namespace nfs::frontend {
void FormatElapsedTimeText(int& timer, char* text, unsigned flags) {
    const int ticks = timer;
    if (ticks == 0 || ticks == 0x7fffffff) {
        str::PrintToString_6541b0(text, flags, 0, 0, 0, 0);
        return;
    }
    int hours = 0, minutes = 0, seconds = 0, milliseconds = 0;
    if (ticks < 0) timer = std::bit_cast<int>(0u - static_cast<unsigned>(ticks));
    straight::SplitTicks_654710(&timer, &hours, &minutes, &seconds, &milliseconds);
    if (ticks < 0) timer = ticks;
    if (timer < 0) flags |= 1;
    str::PrintToString_6541b0(text, flags, hours, minutes, seconds, milliseconds / 10);
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00654710, nfs::straight::SplitTicks_654710);
NFS_DIAGNOSTIC_CODE(0x00654710, nfs::straight::SplitTicks_654710);

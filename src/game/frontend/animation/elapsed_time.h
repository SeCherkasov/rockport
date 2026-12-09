#pragma once
#include "core/original.h"

namespace nfs::straight {
void NFS_THISCALL SplitTicks_654710(void* self, int* hours, int* minutes,
                                   int* seconds, int* milliseconds);
}
namespace nfs::frontend {
// Formats the same mutable tick cell as 6547A0, including sign restoration.
void FormatElapsedTimeText(int& ticks, char* text, unsigned flags);
}

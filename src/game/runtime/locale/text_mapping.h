#pragma once

#include "core/original.h"

namespace nfs::runtime {
// Maps locale text or sort keys, with code-page conversion where the selected
// platform mapping API requires it. A zero destination capacity measures only.
class LocaleTextMapping final {
public:
    static int Map(unsigned locale, unsigned flags, const char* source,
                   int count, char* destination, int capacity,
                   unsigned codePage, int strict);

private:
    // The native recovery frame owns all temporary buffers and eight actual
    // input cells. The high return word requests the next stack allocation;
    // the low word is the full public reply when no allocation is requested.
    static unsigned long long Prepare(void* frame);
    static void ZeroNarrow(void* frame);
    static int FinishNarrow(void* frame);
    static unsigned long long PrepareWideMapping(void* frame);
    static int FinishWideMapping(void* frame);
};
} // namespace nfs::runtime

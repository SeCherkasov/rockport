#pragma once

#include "core/original.h"

namespace nfs::runtime {
class CodePageConversion final {
public:
    static char* Convert(unsigned from, unsigned to, const char* source,
                         int* count, char* destination, int capacity);

private:
    // The native recovery frame owns the temporary buffer and actual inputs.
    static unsigned long long Prepare(void* frame);
    static void ZeroWide(void* frame);
    static char* Finish(void* frame);
};
} // namespace nfs::runtime

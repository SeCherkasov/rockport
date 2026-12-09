#pragma once
#include "core/original.h"

namespace nfs::runtime {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned localeTextClassificationCapability __asm__("localeTextClassificationCapability");
#endif

// Character classes for multibyte text, using the platform's wide API when
// available and a locale-specific converted copy otherwise.
class LocaleTextClassification final {
public:
    static int Classify(unsigned type, const char* source, int count,
                        unsigned short* classes, unsigned page,
                        unsigned locale, int strict);
private:
    static unsigned long long Prepare(void* frame);
    static void ZeroWide(void* frame);
    static int FinishWide(void* frame);
};
} // namespace nfs::runtime

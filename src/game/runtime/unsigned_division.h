#pragma once
#include "core/original.h"

namespace nfs::runtime {
// Unsigned arithmetic shared by game timestamps and numeric formatting.
class UnsignedDivision final {
public:
    static unsigned long long NFS_STDCALL Quotient(unsigned long long dividend,
                                                   unsigned long long divisor);
    static unsigned long long NFS_STDCALL Remainder(unsigned long long dividend,
                                                    unsigned long long divisor);
};
} // namespace nfs::runtime

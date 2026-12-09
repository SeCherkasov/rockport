#pragma once
#include "core/original.h"

namespace nfs::runtime {
// Values arrive in EDX:EAX; only the low byte of the count is consumed.
unsigned long long NFS_REGPARM3 ShiftLeft64(unsigned low, unsigned high, unsigned count);
// Counts 32..63 additionally mask CL, as observed by register-level callers.
long long NFS_REGPARM3 ShiftRightSigned64(unsigned low, int high, unsigned count);
}  // namespace nfs::runtime

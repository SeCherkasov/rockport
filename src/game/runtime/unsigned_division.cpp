#include "game/runtime/unsigned_division.h"
#include "core/hook.h"

namespace nfs::runtime {
unsigned long long NFS_STDCALL UnsignedDivision::Quotient(
    unsigned long long dividend, unsigned long long divisor) {
    return dividend / divisor;
}
unsigned long long NFS_STDCALL UnsignedDivision::Remainder(
    unsigned long long dividend, unsigned long long divisor) {
    return dividend % divisor;
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007dcb40, nfs::runtime::UnsignedDivision::Quotient);
NFS_DIAGNOSTIC_CODE(0x007dcb40, nfs::runtime::UnsignedDivision::Quotient);
NFS_BIND_CODE(0x007dcac0, nfs::runtime::UnsignedDivision::Remainder);
NFS_DIAGNOSTIC_CODE(0x007dcac0, nfs::runtime::UnsignedDivision::Remainder);

#include "game/runtime/unsigned_division.h"
#include "platform/imports.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep11 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::sweep11


namespace nfs::sweep11 {

namespace detail {

// 0x0085EC60. CRT's time(): fetches the system FILETIME through the game's
// own IAT slot for KERNEL32!GetSystemTimeAsFileTime (0x008901CC, the same
// "go through the game's own import slot" approach time/tick.cpp already
// uses for GetTickCount), converts the 100ns-since-1601 count to seconds
// since 1970 by subtracting the epoch offset and dividing by ten million
// through the already-restored 64-bit divide helper, then stores the
// result through `out` when it is not null. The original folds the
// well-known epoch constant 0x019DB1DED53E8000 into two 32-bit
// `sub`/`sbb` immediates; recombined here into the one 64-bit literal they
// spell.

using GetSystemTimeAsFileTimeFn = void NFS_STDCALL(unsigned long long*);

}  // namespace detail

unsigned GetUnixTime_85ec60(unsigned* out) {
    unsigned long long filetime;
    (*Global<detail::GetSystemTimeAsFileTimeFn*>(NFS_IMPORT_AT(GetSystemTimeAsFileTime)))(&filetime);
    const unsigned long long ticks = filetime - 0x019db1ded53e8000ull;
    const unsigned result =
        static_cast<unsigned>(::nfs::runtime::UnsignedDivision::Quotient(ticks, 10000000ull));
    if (out != nullptr) {
        *out = result;
    }
    return result;
}

}  // namespace nfs::sweep11

NFS_BIND_CODE(0x0085ec60, nfs::sweep11::GetUnixTime_85ec60);
NFS_DIAGNOSTIC_CODE(0x0085ec60, nfs::sweep11::GetUnixTime_85ec60);

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// A linear gain turned into decibels through the Q15 table of
// NFSMixShape::GetdBFromQ15 (0x004E4180).

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004E4180 NFSMixShape::GetdBFromQ15, cdecl, one word, int answer.
using Db4ea5b0Fn = int(int q15);

// 0x004EA5B0, 103 bytes. A ratio above 1.0 (0x0089096C; `test ah,0x41` with
// `jne`, so equal, below and unordered take the other side) looks up
// 32767 / ratio (0x008969BC, wide quotient cut by _ftol) and scales the
// decibels by -1.993157 (0x00899084); otherwise ratio * 32767 is looked up
// and scaled by 1.993157 (0x00899080). The product of the whole number and
// the float is cut by _ftol (tail jump to 0x007C4B80); the one caller
// 0x004F18E0 reads eax only. Cdecl, bare `ret`.
int Decibels_4ea5b0(float ratio) {
    if (ratio > Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) {
        const long double q =
            static_cast<long double>(Global<const float>(NFS_AT(rdata_008969BC))) / ratio;
        const int db = ::nfs::CodeAt<Db4ea5b0Fn>(0x004e4180u)(
            static_cast<int>(static_cast<long long>(q)));
        const long double out = static_cast<long double>(db) *
                                Global<const float>(NFS_AT(rdata_00899084));
        return static_cast<int>(static_cast<long long>(out));
    }
    const long double q = static_cast<long double>(ratio) *
                          Global<const float>(NFS_AT(rdata_008969BC));
    const int db = ::nfs::CodeAt<Db4ea5b0Fn>(0x004e4180u)(
        static_cast<int>(static_cast<long long>(q)));
    const long double out =
        static_cast<long double>(db) * Global<const float>(NFS_AT(rdata_00899080));
    return static_cast<int>(static_cast<long long>(out));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004EA5B0, nfs::audio::Decibels_4ea5b0);
NFS_DIAGNOSTIC_CODE(0x004EA5B0, nfs::audio::Decibels_4ea5b0);

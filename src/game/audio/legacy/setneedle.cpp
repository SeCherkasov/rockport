#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// SetNeedle, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}  // namespace

// 0x004EA230. Sets the two numbers of the gauge at +0x4 of the argument from
// the record the argument reaches through +0x0 twice over.
//
// The record holds two ranges packed one to a word: the low twelve bits are a
// length in sixtieths of a second, which the 16.666667 at 0x0089906C turns into
// milliseconds, and bits 12 to 15 are an index into whatever 0x004E42A0 knows
// about. The word at +0x4 of the record is a signed sixteen-bit weight, and the
// original widens it by hand rather than with `movsx`.
//
// Where the gauge stands decides which of the two ranges answers. The float at
// +0x0 of it is a time: below the first length, the answer is the first index
// with the fraction of that length still to go; above it, the answer is the
// second index with the fraction of the second length already gone. Past both
// there is nothing left, and the time is put back to nothing with the needle at
// the far end. The weight then turns the needle into the number at +0x18.
//
// The two `fnstsw` disagree, and the disagreement is the whole of the branch:
// the first hands "no answer" to the second range, the second hands it to the
// end of both. That is what the two `if` below say and why neither is written
// the other way round.
void NFS_THISCALL SetNeedle_4ea230(void* /*self*/, void* pair) {
    void* const record = At<void*>(At<void*>(pair, 0x0), 0x0);

    const unsigned first = At<unsigned>(record, 0xc);
    const unsigned second = At<unsigned>(record, 0x14);
    const int first_index = (static_cast<int>(first) >> 12) & 0xf;
    const int second_index = (static_cast<int>(second) >> 12) & 0xf;

    const float tick = Global<float>(NFS_AT(rdata_0089906C));
    const long double first_span =
        static_cast<long double>(static_cast<int>(first & 0xfffu)) * tick;
    const float second_span = static_cast<float>(
        static_cast<long double>(static_cast<int>(second & 0xfffu)) * tick);

    int weight = static_cast<int>(At<unsigned>(record, 0x4) & 0xffffu);
    if ((weight & 0x8000) != 0) {
        weight = static_cast<int>(static_cast<unsigned>(weight) | 0xffff0000u);
    }

    const long double full = Global<float>(NFS_AT(rdata_008969BC));
    void* gauge = At<void*>(pair, 0x4);
    const long double standing = At<float>(gauge, 0x0);

    if (first_span > standing) {
        const int part = static_cast<int>(standing * full / first_span);
        const int answer =
            ::nfs::CodeAt<int(int, int, int)>(0x004e42a0u)(first_index, part, 0);
        gauge = At<void*>(pair, 0x4);
        At<int>(gauge, 0x1c) = weight >= 0 ? 0x7fff - answer : answer;
    } else {
        const long double gone = standing - first_span;
        if (gone < static_cast<long double>(second_span)) {
            const int part = static_cast<int>(
                full - gone * full / static_cast<long double>(second_span));
            const int answer = ::nfs::CodeAt<int(int, int, int)>(0x004e42a0u)(
                second_index, part, 0);
            gauge = At<void*>(pair, 0x4);
            At<int>(gauge, 0x1c) = weight >= 0 ? 0x7fff - answer : answer;
        } else {
            gauge = At<void*>(pair, 0x4);
            ::nfs::StoreWord(gauge, 0x0, 0u);
            At<int>(At<void*>(pair, 0x4), 0x1c) = 0x7fff;
        }
    }

    void* const needle = At<void*>(pair, 0x4);
    const long double left =
        (full - static_cast<long double>(At<int>(needle, 0x1c))) *
        Global<float>(NFS_AT(sharedSigned16NormalizationScale)) * weight;
    At<int>(needle, 0x18) = static_cast<int>(left);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ea230, nfs::audio::SetNeedle_4ea230);
NFS_DIAGNOSTIC_CODE(0x004ea230, nfs::audio::SetNeedle_4ea230);

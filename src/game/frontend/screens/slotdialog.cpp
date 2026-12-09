#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/map/marker_record_bank.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long long NFS_THISCALL ScaledAttribute_581760(void* self);
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
}  // namespace nfs::frontend



// 0x007A38A0 -- post one of four localised messages about the slot the object
// at +0x8 stands for.
//
// thiscall with nothing on the stack: `mov esi,ecx` is its fifth instruction,
// all four exits end on a bare `ret`, and the only thing the four pops before
// each of them take back is the frame the head reserved.  The `push ecx` at
// 0x007A38A0 is that frame -- four bytes that never hold ecx.  After the four
// saves and one argument push the slot sits at `[esp+0x10]`, and the two float
// instructions that touch it (0x007A38D3 and 0x007A3910) are the only readers.
//
// It is the near twin of 0x007A3A10 (frontend/announce.cpp): the same table
// count, the same empty-string argument, the same family of posting helpers.
// What differs is that this one has a number to announce.
//
// Three things are read before anything is decided.
//
//   The kind record of the slot.  0x0056F120 (ours, frontend/recordat.cpp)
//   indexes the table of 0x38-byte records at +0x8728 of the frontend's slot
//   owner by the slot's kind byte at +0x11, and answers null for an index past
//   0x19 or a record whose first byte is 0xFF.  The original then reads
//   `[edi+0x4]` without looking at that answer, so a null record is a read
//   through address four.  That null comes out of a call, not out of a branch
//   the compiler can see, so it is written plainly here -- as it is in the
//   original.
//
//   The measurement of the slot, quartered.  0x00581760 (ours,
//   frontend/racerrecords.cpp) answers `_ftol(0.25f * (unsigned)attribute)`,
//   and the answer leaves in edx:eax, which is why its own declaration says
//   `long long`.  Only the low half is used here.
//
//   Whether anything in the table at 0x0091D928 matches (0x15, 0).  0x00576F10
//   (ours, frontend/taillink.cpp) counts, and `setg bl` at 0x007A3905 turns the
//   count into a flag.
//
// The number is passed through a float on purpose.  The original stores the
// integer, loads it back with the unsigned fixup (`fild`, then `fadd
// 0x00891214` -- 4294967296.0f -- when the sign bit was set), and stores it
// again as four bytes at 0x007A38E5.  Whatever the two `_ftol` calls below
// read has been through that narrowing, so the slot is `volatile float`:
// naming the type is not enough to make GCC round at -O3, and this value is
// compared against 0x00B4 of the frontend state as an integer.
//
// The four messages differ only in how many words they carry, and the three
// helpers differ only in how many they take: 0x00598A60 six, 0x00598DD0 nine,
// 0x00598FA0 twelve, with the hash of the format always the last named word
// and the announced number arriving after it as the variable part.  The call
// sites here push 6, 10, 10 and 13 words (`add esp,0x18`, `0x28`, `0x28`,
// `0x34`), which is exactly those counts plus the one trailing number on the
// three paths that have one to announce.
//
// 0x00890978 is the pooled empty string -- four zero bytes in `.rdata`, not a
// name.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0056F120 -- ours, thiscall, one stack argument, `ret 0x4`.
using RecordAtFn = void* NFS_THISCALL(void* owner, unsigned char index);

// 0x00581760 -- ours, thiscall, nothing on the stack, bare `ret`.  The answer
// comes back in edx:eax because the body ends in the CRT's _ftol.
using ScaledAttributeFn = long long NFS_THISCALL(void* slot);

// 0x00576F10 -- ours, thiscall, two stack arguments, `ret 0x8`.
using CountMatchesFn = int NFS_THISCALL(void* table, unsigned first,
                                        unsigned second);

// The three posting helpers.  All cdecl; the named words end with the hash of
// the format, and everything after it is the variable part.
using PostSixFn = void(void* owner, const char* text, unsigned count,
                       unsigned first, unsigned second, unsigned hash, ...);
using PostNineFn = void(void* owner, const char* text, unsigned count,
                        unsigned first, unsigned second, unsigned third,
                        unsigned fourth, unsigned fifth, unsigned hash, ...);
using PostTwelveFn = void(void* owner, const char* text, unsigned count,
                          unsigned first, unsigned second, unsigned third,
                          unsigned fourth, unsigned fifth, unsigned sixth,
                          unsigned seventh, unsigned eighth, unsigned hash,
                          ...);

const char* const kEmptyText = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));

// The slot table the kind records hang off, and the word the number is
// measured against; both are re-read out of 0x0091CF90 the way the original
// re-reads them -- once before the lookup and once after the two calls.
constexpr auto kFrontendState = NFS_DATA_LOCATION(bss_0091CF90);
constexpr unsigned kSlotOwnerAt = 0x414u;
constexpr unsigned kThresholdAt = 0xb4u;

// The table 0x00576F10 walks, and the pair it is asked about.
constexpr auto kMatchTable = [] { return ::nfs::frontend::CareerMarkerRecordAddress(); };
constexpr unsigned kMatchFirst = 0x15u;
constexpr unsigned kMatchSecond = 0x0u;

// The kind the first pair of messages belongs to.
constexpr unsigned char kAnnouncedKind = 0x4u;


}  // namespace

void NFS_THISCALL PostSlotMessage_7a38a0(void* self) {
    void* const slot = At<void*>(self, 0x8);

    void* const owner = static_cast<unsigned char*>(
                            At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kFrontendState)), 0x10)) +
                        kSlotOwnerAt;
    void* const record = ::nfs::Named<RecordAtFn>(&::nfs::frontend::RecordAt_56f120)(
        owner, At<unsigned char>(slot, 0x11));

    const int measured = static_cast<int>(
        ::nfs::Named<ScaledAttributeFn>(&::nfs::frontend::ScaledAttribute_581760)(At<void*>(self, 0x8)));

    // The store, the unsigned load and the store back: after this the number
    // is four bytes wide, and both truncations below read those four bytes.
    volatile float quoted = static_cast<float>(static_cast<unsigned>(measured));

    const int threshold =
        At<int>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kFrontendState)), 0x10), kThresholdAt);

    const bool matched = ::nfs::CodeAt<CountMatchesFn>(0x00576f10u)(
                             reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kMatchTable)), kMatchFirst,
                             kMatchSecond) > 0;

    // A null record reads through address four here, as it does at 0x007A3902.
    if (At<unsigned char>(record, 0x4) == kAnnouncedKind) {
        const int announced = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(quoted));
        if (threshold >= announced) {
            if (matched) {
                ::nfs::CodeAt<PostTwelveFn>(0x00598fa0u)(
                    At<void*>(self, 0x14), kEmptyText, 3u, 0xf9c73cc2u,
                    0x4eb9591fu, 0x1a294dadu, 0xe845bc1cu, 0xa0fc39f9u,
                    0x5ee58948u, 0x5ee58948u, 1u, 0xb715ae8fu,
                    static_cast<unsigned>(announced));
            } else {
                ::nfs::CodeAt<PostNineFn>(0x00598dd0u)(
                    At<void*>(self, 0x14), kEmptyText, 3u, 0x417b2601u,
                    0x1a294dadu, 0xa0fc39f9u, 0x5ee58948u, 0u, 0xcad5722eu,
                    static_cast<unsigned>(announced));
            }
            return;
        }
    }

    if (matched) {
        const int announced = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(quoted));
        ::nfs::CodeAt<PostNineFn>(0x00598dd0u)(
            At<void*>(self, 0x14), kEmptyText, 3u, 0x417b2601u, 0x1a294dadu,
            0xe845bc1cu, 0x5ee58948u, 0u, 0xed4dd591u,
            static_cast<unsigned>(announced));
        return;
    }

    ::nfs::CodeAt<PostSixFn>(0x00598a60u)(At<void*>(self, 0x14), kEmptyText, 1u,
                                          0x417b2601u, 0x5ee58948u,
                                          0xe96fa0c5u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a38a0, nfs::frontend::PostSlotMessage_7a38a0);
NFS_DIAGNOSTIC_CODE(0x007a38a0, nfs::frontend::PostSlotMessage_7a38a0);

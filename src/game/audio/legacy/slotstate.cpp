#include "game/audio/state/listener_action_keys.h"
#include "game/audio/state/listener_vectors.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void* NFS_THISCALL EAXSound_GetPlayerTunerCar(void* /*self*/, int key);
}  // namespace nfs::audio
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash
namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math



// 0x004D5D40, 1005 bytes, cdecl with a bare `ret` and no arguments at all.
//
// The frame says so: `and esp,0xfffffff8` and the 0x40 bytes under it hold
// every slot the body touches, ebp is zeroed at 0x004D5D4E before anything
// could be read through it, and ecx, eax and edx are all written before they
// are read. The one caller we have restored (audio/eaxsoundupdate.cpp) already
// calls it as a plain `void()`.
//
// The body runs twice, for slot 0 and slot 1, and republishes a block of
// globals for each: ebx walks 0 and 8 over the pairs, esi walks 0 and 0x10
// over the point blocks, and a third counter -- the slot number itself --
// indexes the four word-wide tables. The loop ends on `cmp ebx,0x10`, so the
// two are all there are.
//
// What is published, per slot, and where it comes from:
//
//   0x009142D0[slot]  the holder 0x004AF050 answers for the slot
//   0x009142AC[slot]  the 0x70-byte record at 0x00919620 -- entry 1 for slot
//                     0 and entry 2 for slot 1, never entry 0
//   0x00914430+       the record's +0x40 point, +0x50 direction, +0x60 pair
//   0x00914490+       that direction, flattened to two axes by 0x0045F3C0,
//                     and the copies of it the positional mixer reads:
//                     0x009144A0, 0x009144C0 and 0x009144D0 all take the same
//                     two words, and 0x009144F0 the difference of the two
//   0x00914520+       the car's +0x50 velocity, +0x10 and +0x40 points
//   0x009142C8[slot]  the length of that velocity
//   0x00914510+       the car's +0x10 point, flattened the same way
//   0x00914768+       the four words at 0x009145D8, carried over only when
//                     they differ from what is already there
//   0x009142B4[slot]  the state that difference means, with the previous one
//                     kept at 0x009142BC[slot]
//
// The globals are the ones audio/step4f0cf0.cpp and audio/hornstep.cpp read
// from the other end -- 0x00914560 is its kPointX..kPointZ, 0x008EF998 the
// count of slots both of them walk -- and 0x004AF050 is ours in
// audio/soundstate.cpp. That is what puts this file here.
//
// The state is chosen by comparing the 64-bit name at 0x00914768 against the
// hash of three literals. "CDActionDrive" splits further on the holder's
// +0xC4 (0 gives 1, 1 gives 2, anything else 0), "CDActionTrackCar" gives 5
// when the car's +0xAC is exactly 0.0f and 3 otherwise, "CDActionIce" gives 4.
// Each of the first two literals is hashed twice, once wide and once narrow,
// and the narrow answer is dropped on the floor; the calls are made all the
// same because the original makes them.
//
// The `fucompp` at 0x004D60BF is read with mask 0x44 and `jp`: C3 and C2 are
// both set only when the pair is unordered and only C3 when it is equal, so
// the jump away covers "not equal" and "unordered" together. Plain `==` in
// C++ answers the same on a NaN, which is why it is written that way.
//
// Rounding. Every `fstp DWORD PTR` here lands on a global and none of those
// values is read again in this body, so the store itself is the rounding and
// no slot is needed. The two that are arithmetic rather than a copy -- the
// difference into 0x009144F0 and the length into 0x009142C8 -- are formed at
// full width and narrowed exactly once, where the original narrows them.
//
// The point at 0x00914560 is published twice, at 0x004D5E99 and again at
// 0x004D5F1B with the same three fields; both are written out here because
// both are there.
//
// Words and floats. The first component of every point block is moved by
// `mov` and the other two by `fld`/`fstp`, which is the split step4f0cf0.cpp
// already reads from the other side; the word ones go through core/field.h so
// that one address is never written under one type and read under another.

namespace nfs::audio {
constinit ListenerVectorStorage listenerVectorStorage{};
alignas(16) constinit ListenerPlanarPositions listenerCarPlanarPositions{};
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit ListenerProjectionStorage listenerProjectionStorage{};
constinit ListenerReferenceStorage listenerReferenceStorage{};
#endif

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A global that the original addresses as base plus a running offset, which
// is how every one of the blocks below is written.
template <class T>
inline T& Cell(unsigned address, unsigned offset) {
    return *reinterpret_cast<T*>(address + offset);
}

inline unsigned LoadWord(const void* base, unsigned offset) {
    unsigned word;
    __builtin_memcpy(&word, static_cast<const unsigned char*>(base) + offset,
                     sizeof word);
    return word;
}

inline unsigned LoadWordAt(unsigned address) {
    return LoadWord(reinterpret_cast<const void*>(address), 0);
}

// 0x004AF050 -- ours, audio/soundstate.cpp. `ret 0x4` and one stack argument;
// it loads its own object out of 0x00911F68, so the `mov ecx,ds:0x911FA8` the
// original puts in front of every one of these calls dies unread and is not
// written out here.
using LookupFn = void* NFS_THISCALL (void* /*self*/, int key);
// 0x0045F3C0 -- ours, math/geom6.cpp (NormalisePlanar). Cdecl, two stack
// arguments, bare `ret`.
using NormaliseFn = void(float* result, const float* source);
// 0x004522F0 -- ours, hash/hash64.cpp. Cdecl, one stack argument, bare `ret`;
// the answer is the pair edx:eax.
using Hash64Fn = unsigned long long(const char* text);
// 0x004519D0 -- ours, core/hash.cpp. Cdecl, one stack argument, bare `ret`.
using HashFn = unsigned(const char* text);
// 0x00453760 -- still the game's. Thiscall, one stack argument, `ret 0x4`; it
// fills sixteen bytes through ecx and answers that same pointer.
using MakeNameFn = unsigned* NFS_THISCALL(void* holder, const char* text);

constexpr auto kSlotCount = NFS_DATA_LOCATION(data_008EF998);   // int, slots published
constexpr auto kRecords = NFS_DATA_LOCATION(bss_00919620);     // 0x70-byte records
constexpr auto kObjects = NFS_DATA_LOCATION(bss_009142AC);     // the record, per slot
constexpr auto kStates = NFS_DATA_LOCATION(bss_009142B4);      // the state, per slot
constexpr auto kPreviousStates = NFS_DATA_LOCATION(bss_009142BC);
constexpr auto kSpeeds = NFS_DATA_LOCATION(bss_009142C8);      // float, per slot
constexpr auto kHolders = NFS_DATA_LOCATION(bss_009142D0);     // the holder, per slot

constexpr auto kSecondPair = [] { return NFS_ADDR(ListenerProjections().auxiliaryVectors); };
constexpr auto kVelocity = NFS_DATA_LOCATION(bss_00914520);
constexpr auto kThirdPoint = NFS_DATA_LOCATION(bss_00914540);
constexpr auto kCarPoint = NFS_DATA_LOCATION(bss_00914560);
constexpr auto kCarPlace = NFS_DATA_LOCATION(bss_00914580);

constexpr auto kFlatDirection = [] { return NFS_ADDR(ListenerProjections().flatDirections); };
constexpr auto kListenerPair = [] { return NFS_ADDR(ListenerProjections().points); };
constexpr auto kCarPair = [] { return NFS_ADDR(ListenerCarPlanarPositions()); };
constexpr auto kFirstCopy = [] { return NFS_ADDR(ListenerReferences().directionCopies); };
constexpr auto kSecondCopy = [] { return NFS_ADDR(ListenerReferences().pointCopies); };
constexpr auto kDelta = [] { return NFS_ADDR(ListenerReferences().carDeltas); };
constexpr auto kFlatPlace = [] { return NFS_ADDR(ListenerReferences().flatCarPlaces); };

constexpr auto kName = [] { return NFS_ADDR(CurrentListenerActionKeys()[0]); };
constexpr auto kSource = [] { return NFS_ADDR(PendingListenerActionKeys()[0]); };

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f

// The image's own literals, named by address: a literal of ours would be a
// different string at a different address, and it is these that are hashed.
constexpr auto kDriveName = NFS_DATA_LOCATION(rdata_00894C1C, 0x4);     // "CDActionDrive"
constexpr auto kTrackCarName = NFS_DATA_LOCATION(rdata_00894FE8);  // "CDActionTrackCar"
constexpr auto kIceName = NFS_DATA_LOCATION(rdata_00894CBC);       // "CDActionIce"

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

void SndCamera_UpdateCameras() {
    Global<int>(NFS_LOCATION_ADDRESS(kSlotCount)) = 0;

    unsigned pair = 0u;  // ebx: 0 and 8
    unsigned slot = 0u;  // esi: 0 and 0x10
    for (int index = 0; pair < 0x10u; ++index, pair += 8u, slot += 0x10u) {
        const unsigned offset = static_cast<unsigned>(index) * 4u;
        // The two indices stay registers added to each table's literal, as
        // in the original; seen as numbers, they let GCC walk a pointer from
        // the start of the data run instead (0x0090E000 plus 0x6430 for
        // 0x00914430).
        pair = ::nfs::Opaque(pair);
        slot = ::nfs::Opaque(slot);

        if (::nfs::Named<LookupFn>(&::nfs::audio::EAXSound_GetPlayerTunerCar)(nullptr, index) == nullptr) {
            continue;
        }
        void* const holder = ::nfs::Named<LookupFn>(&::nfs::audio::EAXSound_GetPlayerTunerCar)(nullptr, index);
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kHolders) + offset, holder);
        if (holder == nullptr) {
            continue;
        }
        void* const car = At<void*>(holder, 0x34);
        if (car == nullptr) {
            continue;
        }
        ++Global<int>(NFS_LOCATION_ADDRESS(kSlotCount));

        // The original keeps the base as its own literal and adds the index
        // in a register: `imul eax,eax,0x70` then `mov ebp,[eax+0x919620]` at
        // 0x004D5DAB. Written as one expression, GCC unrolls the two arms and
        // folds base plus a constant index into a single address -- 0x00919700
        // for the second arm -- which is an address the original never names.
        // The barrier goes on the base, not on the sum.
        unsigned char* const records = ::nfs::OpaqueAt<unsigned char>(NFS_LOCATION_ADDRESS(kRecords));
        void* const record = *reinterpret_cast<void* const*>(
            records + (index != 0 ? 2u : 1u) * 0x70u);
        if (record == nullptr) {
            continue;
        }
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kObjects) + offset, record);

        ::nfs::StoreWordAt(NFS_ADDR(ListenerVectors().points) + slot, LoadWord(record, 0x40));
        Cell<float>(NFS_ADDR(ListenerVectors().points) + 4u, slot) = At<float>(record, 0x44);
        Cell<float>(NFS_ADDR(ListenerVectors().points) + 8u, slot) = At<float>(record, 0x48);

        const unsigned along = LoadWord(record, 0x50);
        ::nfs::StoreWordAt(NFS_ADDR(ListenerVectors().directions) + slot, along);
        Cell<float>(NFS_ADDR(ListenerVectors().directions) + 4u, slot) = At<float>(record, 0x54);
        Cell<float>(NFS_ADDR(ListenerVectors().directions) + 8u, slot) = At<float>(record, 0x58);

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kSecondPair) + slot, LoadWord(record, 0x60));
        // The second word of the pair handed to 0x0045F3C0 is read back out
        // of the global just written, not off the register, which is what the
        // original does at 0x004D5E0A.
        float axes[2];
        ::nfs::StoreWord(axes, 0, along);
        ::nfs::StoreWord(axes, 4, LoadWordAt(NFS_ADDR(ListenerVectors().directions) + 4u + slot));
        Cell<float>(NFS_LOCATION_ADDRESS(kSecondPair) + 4u, slot) = At<float>(record, 0x64);
        Cell<float>(NFS_LOCATION_ADDRESS(kSecondPair) + 8u, slot) = At<float>(record, 0x68);

        ::nfs::Named<NormaliseFn>(&::nfs::math::NormalisePlanar)(
            reinterpret_cast<float*>(NFS_LOCATION_ADDRESS(kFlatDirection) + pair), axes);

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kFirstCopy) + pair, LoadWordAt(NFS_LOCATION_ADDRESS(kFlatDirection) + pair));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kFirstCopy) + 4u + pair,
                           LoadWordAt(NFS_LOCATION_ADDRESS(kFlatDirection) + 4u + pair));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kListenerPair) + pair, LoadWordAt(NFS_ADDR(ListenerVectors().points) + slot));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kListenerPair) + 4u + pair,
                           LoadWordAt(NFS_ADDR(ListenerVectors().points) + 4u + slot));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kSecondCopy) + pair, LoadWordAt(NFS_ADDR(ListenerVectors().points) + slot));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kSecondCopy) + 4u + pair,
                           LoadWordAt(NFS_ADDR(ListenerVectors().points) + 4u + slot));

        Cell<float>(NFS_LOCATION_ADDRESS(kCarPair) + 4u, pair) = At<float>(car, 0x44);
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kCarPair) + pair, LoadWord(car, 0x40));

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kCarPoint) + slot, LoadWord(car, 0x40));
        Cell<float>(NFS_LOCATION_ADDRESS(kCarPoint) + 4u, slot) = At<float>(car, 0x44);
        Cell<float>(NFS_LOCATION_ADDRESS(kCarPoint) + 8u, slot) = At<float>(car, 0x48);

        Cell<float>(NFS_LOCATION_ADDRESS(kDelta), pair) = static_cast<float>(
            static_cast<long double>(Cell<float>(NFS_LOCATION_ADDRESS(kCarPair), pair)) -
            static_cast<long double>(Cell<float>(NFS_LOCATION_ADDRESS(kListenerPair), pair)));
        Cell<float>(NFS_LOCATION_ADDRESS(kDelta) + 4u, pair) = static_cast<float>(
            static_cast<long double>(Cell<float>(NFS_LOCATION_ADDRESS(kCarPair) + 4u, pair)) -
            static_cast<long double>(Cell<float>(NFS_LOCATION_ADDRESS(kListenerPair) + 4u, pair)));

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kThirdPoint) + slot, LoadWord(record, 0x200));
        Cell<float>(NFS_LOCATION_ADDRESS(kThirdPoint) + 4u, slot) = At<float>(record, 0x204);
        Cell<float>(NFS_LOCATION_ADDRESS(kThirdPoint) + 8u, slot) = At<float>(record, 0x208);

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kCarPlace) + slot, LoadWord(car, 0x10));
        Cell<float>(NFS_LOCATION_ADDRESS(kCarPlace) + 4u, slot) = At<float>(car, 0x14);
        Cell<float>(NFS_LOCATION_ADDRESS(kCarPlace) + 8u, slot) = At<float>(car, 0x18);

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kCarPoint) + slot, LoadWord(car, 0x40));
        Cell<float>(NFS_LOCATION_ADDRESS(kCarPoint) + 4u, slot) = At<float>(car, 0x44);
        Cell<float>(NFS_LOCATION_ADDRESS(kCarPoint) + 8u, slot) = At<float>(car, 0x48);

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kVelocity) + slot, LoadWord(car, 0x50));
        Cell<float>(NFS_LOCATION_ADDRESS(kVelocity) + 4u, slot) = At<float>(car, 0x54);
        Cell<float>(NFS_LOCATION_ADDRESS(kVelocity) + 8u, slot) = At<float>(car, 0x58);

        const long double first = At<float>(car, 0x50);
        const long double second = At<float>(car, 0x54);
        const long double third = At<float>(car, 0x58);
        Cell<float>(NFS_LOCATION_ADDRESS(kSpeeds), offset) = static_cast<float>(::nfs::SquareRoot(
            first * first + second * second + third * third));

        float place[2];
        ::nfs::StoreWord(place, 0, LoadWord(car, 0x10));
        ::nfs::StoreWord(place, 4, LoadWord(car, 0x14));
        ::nfs::Named<NormaliseFn>(&::nfs::math::NormalisePlanar)(
            reinterpret_cast<float*>(NFS_LOCATION_ADDRESS(kFlatPlace) + pair), place);

        const unsigned held = Cell<unsigned>(NFS_LOCATION_ADDRESS(kName), slot);
        unsigned* const state = reinterpret_cast<unsigned*>(NFS_LOCATION_ADDRESS(kStates) + offset);
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kPreviousStates) + offset, *state);
        if (held == Cell<unsigned>(NFS_LOCATION_ADDRESS(kSource), slot) &&
            Cell<unsigned>(NFS_LOCATION_ADDRESS(kName) + 4u, slot) ==
                Cell<unsigned>(NFS_LOCATION_ADDRESS(kSource) + 4u, slot)) {
            continue;
        }

        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kName) + 0xcu + slot, Cell<unsigned>(NFS_LOCATION_ADDRESS(kSource) + 0xcu, slot));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kName) + slot, Cell<unsigned>(NFS_LOCATION_ADDRESS(kSource), slot));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kName) + 4u + slot, Cell<unsigned>(NFS_LOCATION_ADDRESS(kSource) + 4u, slot));
        ::nfs::StoreWordAt(NFS_LOCATION_ADDRESS(kName) + 8u + slot, Cell<unsigned>(NFS_LOCATION_ADDRESS(kSource) + 8u, slot));

        const unsigned long long drive =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(Text(NFS_LOCATION_ADDRESS(kDriveName)));
        (void)::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_LOCATION_ADDRESS(kDriveName)));
        if (Cell<unsigned>(NFS_LOCATION_ADDRESS(kName), slot) == static_cast<unsigned>(drive) &&
            Cell<unsigned>(NFS_LOCATION_ADDRESS(kName) + 4u, slot) ==
                static_cast<unsigned>(drive >> 32)) {
            void* const again = ::nfs::Named<LookupFn>(&::nfs::audio::EAXSound_GetPlayerTunerCar)(nullptr, index);
            const int mode = At<int>(again, 0xc4);
            if (mode == 0) {
                *state = 1u;
            } else if (mode == 1) {
                *state = 2u;
            } else {
                *state = 0u;
            }
            continue;
        }

        const unsigned long long tracked =
            ::nfs::Named<Hash64Fn>(&::nfs::hash::Hash64String)(Text(NFS_LOCATION_ADDRESS(kTrackCarName)));
        (void)::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_LOCATION_ADDRESS(kTrackCarName)));
        if (Cell<unsigned>(NFS_LOCATION_ADDRESS(kName), slot) == static_cast<unsigned>(tracked) &&
            Cell<unsigned>(NFS_LOCATION_ADDRESS(kName) + 4u, slot) ==
                static_cast<unsigned>(tracked >> 32)) {
            *state = At<float>(car, 0xac) == Global<float>(NFS_LOCATION_ADDRESS(kZero)) ? 5u : 3u;
            continue;
        }

        unsigned char holder16[0x10];
        const unsigned* const made =
            ::nfs::CodeAt<MakeNameFn>(0x00453760u)(holder16, Text(NFS_LOCATION_ADDRESS(kIceName)));
        if (Cell<unsigned>(NFS_LOCATION_ADDRESS(kName), slot) == made[0] &&
            Cell<unsigned>(NFS_LOCATION_ADDRESS(kName) + 4u, slot) == made[1]) {
            *state = 4u;
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d5d40, nfs::audio::SndCamera_UpdateCameras);
NFS_DIAGNOSTIC_CODE(0x004d5d40, nfs::audio::SndCamera_UpdateCameras);

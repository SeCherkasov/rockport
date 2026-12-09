#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL BlendSkyStates_768ee0(void* self, float blend, void* from, void* to);
}  // namespace nfs::attrib
namespace nfs::math {
void NFS_THISCALL LerpSelectedFields(void* result, float amount, const void* from, const void* to);
}  // namespace nfs::math



// 0x00769580, 299 bytes, thiscall and `ret 0x4`: next door to
// BlendSkyStates (0x00768EE0, attrib/skystates.cpp), which it calls twice,
// and its two callers are 0x006DE300 and 0x00770D70.
//
// It publishes the sky the world is to be lit by. Two pairs of records are
// blended by the key it is given -- one pair when 0x00901828 is set and the
// other when it is not -- and the two answers are then interpolated into
// +0x20 by a weight the object's own +0x188 decides.
//
// The weight is that field held between a quarter and a half, moved down by
// the quarter, stretched by four and taken off one: a quarter and below
// gives one, a half and above gives nought, and in between it falls across
// the whole way. `fsubr` and not `fsub` at 0x007695E0 is what makes it fall
// rather than rise.
//
// Three readings are worth setting down.
//
//   0x007695FA  `test ah,0x1` takes C0 alone, so the branch is by zero and
//               not by parity: "unordered" carries C0 just as "less" does,
//               and `jne` throws both away together. That is plain
//               `0x00905CE8 >= 0`, with no negation anywhere -- the global
//               holds -1 while nothing overrides the key.
//
//   0x0076960B  the answer of 0x006C0A20 picks the pair, and the word at
//               +0x160 is read again after it: the call stands between the
//               store and the read, so the override above has to be in place
//               before it.
//
//   0x00769629  the two blended records are frame objects, and the frame
//               gives each of them 0xA0 bytes -- one at [esp+0x10] and one at
//               [esp+0xB0], with the frame ending at [esp+0x150]. The highest
//               field either of the two callees touches is +0x98, so 0xA0 is
//               the length by both witnesses. The frame is brought to
//               sixteen before they are cut out of it (`and esp,0xFFFFFFF0`
//               and 0x150 a multiple of sixteen), so both of them start on a
//               sixteen; that is what `alignas` below stands for.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline long double Wide(float value) { return value; }

// The `fstp DWORD PTR` of the original: a four-byte slot written and read
// back. A named `float` is not that at -O3.
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

// 0x00768EE0 -- thiscall, three stack words, `ret 0xc`. Ours as
// nfs::attrib::BlendSkyStates_768ee0.
using BlendFn = void NFS_THISCALL(void* self, float blend, void* from,
                                  void* to);

// 0x00769190 -- thiscall, three stack words, `ret 0xc`. Ours as
// nfs::math::LerpSelectedFields.
using LerpFn = void NFS_THISCALL(void* result, float amount, const void* from,
                                 const void* to);

bool VisualTreatmentEnabled() {
    return Global<const volatile unsigned>(NFS_AT(data_00901828)) != 0;
}

constexpr auto kOverride = NFS_DATA_LOCATION(data_00905CE8);
constexpr float kFloor = 0.25f;   // ds:0x008B5B04
constexpr float kCeiling = 0.5f;  // ds:0x008933D4
constexpr float kSpread = 4.0f;   // ds:0x00890E98

}  // namespace

void NFS_THISCALL PublishBlendedSkyState_769580(void* self, float key) {
    const float held = At<float>(self, 0x188);
    long double weight = kFloor;
    if (held > kFloor) {
        weight = kCeiling < held ? kCeiling : held;
    }

    ::nfs::StoreWord(self, 0x160u, key);
    At<float>(self, 0x164) =
        Narrow(1.0f - (weight - kFloor) * kSpread);

    // The original reads the global twice, once onto the coprocessor for the
    // comparison and once as a word for the store.
    if (Global<float>(NFS_LOCATION_ADDRESS(kOverride)) >= 0.0f) {
        ::nfs::StoreWord(self, 0x160u, Global<unsigned>(NFS_LOCATION_ADDRESS(kOverride)));
    }

    const bool visualTreatment = VisualTreatmentEnabled();
    const float chosen = At<const volatile float>(self, 0x160);

    alignas(16) unsigned char target[0xa0];
    alignas(16) unsigned char origin[0xa0];
    void* originFrom = nullptr;
    void* originTo = nullptr;
    if (visualTreatment) {
        ::nfs::Named<BlendFn>(&::nfs::attrib::BlendSkyStates_768ee0)(target, chosen, Byte(self, 0xd4),
                                            Byte(self, 0xfc));
        originFrom = Byte(self, 0xc0);
        originTo = Byte(self, 0xe8);
    } else {
        ::nfs::Named<BlendFn>(&::nfs::attrib::BlendSkyStates_768ee0)(target, chosen, Byte(self, 0x124),
                                            Byte(self, 0x14c));
        originFrom = Byte(self, 0x110);
        originTo = Byte(self, 0x138);
    }
    ::nfs::Named<BlendFn>(&::nfs::attrib::BlendSkyStates_768ee0)(origin, At<float>(self, 0x160),
                                        originFrom, originTo);

    ::nfs::Named<LerpFn>(&::nfs::math::LerpSelectedFields)(Byte(self, 0x20),
                                       At<float>(self, 0x164), origin, target);
    At<float>(self, 0x3c) = 4.0f;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00769580, nfs::attrib::PublishBlendedSkyState_769580);
NFS_DIAGNOSTIC_CODE(0x00769580, nfs::attrib::PublishBlendedSkyState_769580);

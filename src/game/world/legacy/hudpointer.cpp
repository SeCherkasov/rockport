#include "game/sim/object_index_storage.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/race/status/race_publication.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <bit>

namespace nfs::math {
float Clamp_401d70(float value, float low, float high);;
using Clamp_401d70Fn = float(float value, float low, float high);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double UMath_Normalize(float* vector);
void Subtract3(const float* a, const float* b, float* result);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// PointToNearest, zSim.obj.

// zSim.obj bodies from the x87 pass of wave 4.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

long double Wide(float value) {
    return value;
}

unsigned Word_6ede30(const void* cell) {
    unsigned word;
    __builtin_memcpy(&word, cell, 4);
    return word;
}

unsigned Bits_6ede30(const volatile float& value) {
    unsigned word;
    __builtin_memcpy(&word, const_cast<const float*>(&value), 4);
    return word;
}

using Find6ede30Fn = void* NFS_THISCALL(void* list, unsigned id);
using Query6ede30Fn = bool NFS_THISCALL(void* self, void** out);
using Answer6ede30Fn = void* NFS_THISCALL(void* self);
using Pass6ede30Fn = void NFS_THISCALL(void* self, unsigned word);
using Point6ede30Fn = void NFS_THISCALL(void* self, int kind, float amount,
                                        float angle);
// The same slot 0x4 as it is cleared: three pushed zero words (0x006EDE85).
using Clear6ede30Fn = void NFS_THISCALL(void* self, int kind, unsigned amount,
                                        unsigned angle);
using Out6ede30Fn = void NFS_THISCALL(void* self, float* out);
using Vector6ede30Fn = const float* NFS_THISCALL(void* self);
using Int6ede30Fn = int NFS_THISCALL(void* self);
using Flag6ede30Fn = bool NFS_THISCALL(void* self);
using Normalize6ede30Fn = long double(float* vector);
using Sub6ede30Fn = void(const float* a, const float* b, float* out);
using Clamp6ede30Fn = float(float value, float low, float high);
// 0x00401D70 as it is called with the best cosine: the word is pushed
// (0x006EE2A1), not reloaded through the register stack.
using ClampWord6ede30Fn = float(unsigned value, float low, float high);

// The running choice kept in the frame: distance (310.0 at 0x006EDF4A, in
// the first stack word), cosine (1.0 at 0x006EDF52), kind and direction.
struct Best6ede30 {
    unsigned distance;
    volatile float cosine;
    int kind;
    float direction[3];
};

// One candidate once its direction is normalised and its length rounded:
// the forward dot product must not be below the cone (0x5 + jnp: only
// "less" refuses), and the length must not be at or past the best (0x1 +
// je: "less" and "unordered" take it).
void Offer_6ede30(Best6ede30& best, const float* forward,
                  const float* direction, const volatile float& length,
                  const volatile float& cone, int kind) {
    const long double dot = Wide(forward[2]) * direction[2] +
                            Wide(forward[1]) * direction[1] +
                            Wide(direction[0]) * forward[0];
    if (dot < cone) {
        return;
    }
    if (Wide(length) >= __builtin_bit_cast(float, best.distance)) {
        return;
    }
    best.distance = Bits_6ede30(length);
    best.cosine = dot;
    best.kind = kind;
    ::nfs::StoreWord(best.direction, 0x0, Word_6ede30(direction));
    ::nfs::StoreWord(best.direction, 0x4, Word_6ede30(direction + 1));
    ::nfs::StoreWord(best.direction, 0x8, Word_6ede30(direction + 2));
}

// A trigger at `place` (loops at 0x006EDFBF and 0x006EE0CF): the direction
// from the player, each component rounded, and a length strictly past
// 0x008B01C4 or unordered refused (0x41 + jp).
void Trigger_6ede30(Best6ede30& best, const float* forward,
                    const float* position, const float* place,
                    const volatile float& cone) {
    float direction[3];
    direction[0] = Wide(place[0]) - position[0];
    direction[1] = Wide(place[1]) - position[1];
    direction[2] = Wide(place[2]) - position[2];
    const long double wide =
        ::nfs::Named<Normalize6ede30Fn>(&::nfs::math::UMath_Normalize)(direction);
    volatile float length = wide;
    if (!(wide <= NFS_OBJ(rdata_008B01C4, .field_00))) {
        return;
    }
    Offer_6ede30(best, forward, direction, length, cone, 2);
}

}  // namespace

// 0x006EDE30, 1317 bytes. Called from LocalPlayer::UpdateHud (0x006F13F0):
// the HUD pointer to the nearest thing ahead. With a world at 0x0091E000,
// the pointer interface 0x00565A30 of `this`+0x74 list gets both stack words
// (slots 0x8, 0xC); then the owner (`this`+0x2C, slot 0xC) must expose
// 0x004040E0, and that one both 0x004039F0 (0x0040E3D0, stored over the
// first stack word) and 0x004037E0 (0x0040E180); refusal of either of the
// first two clears the pointer (slot 0x4 with zeros), of the last returns.
// Candidates within 0x008B01C4 and inside the cone cos(0x00988E74 *
// 0x0089096C) are compared by distance: the world's triggers of bit 1
// (0x005DDAD0) or, with +0x1960 set and mode 5, the +0x4508 list when the
// 0x004037E0 object's slot 0x50 agrees (kind 2); then every vehicle of the
// vector 0x0092CE9C that is not the player's (slot 0x44), is active (0x88)
// and neither of 0xBC, 0x7C (kind 1; the length test there is 0x41 + je:
// only "greater" refuses). The winner is shown with the clamped arc cosine
// times 0x0089096C, negated when right of the heading (slot 0x38, 0x5 + jp:
// only "less" negates), and the clamped distance times 0x008B058C.
// Thiscall, `ret 0x8`.
void NFS_THISCALL PointToNearest_6ede30(void* self, void* first,
                                        unsigned second) {
    if (Global<void*>(::nfs::race::PublishedRaceStatus::Address()) == nullptr) {
        return;
    }
    void* const pointer = ::nfs::Named<Find6ede30Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(self, 0x74), 0x4), CodeAddress(0x00565a30u));
    if (pointer == nullptr) {
        return;
    }
    Slot<Pass6ede30Fn>(pointer, 0x8)(pointer,
                                      reinterpret_cast<unsigned>(first));
    Slot<Pass6ede30Fn>(pointer, 0xc)(pointer, second);
    void* const owner = static_cast<unsigned char*>(self) + 0x2c;
    void* const answer = Slot<Answer6ede30Fn>(owner, 0xc)(owner);
    if (answer == nullptr) {
        Slot<Clear6ede30Fn>(pointer, 0x4)(pointer, 0, 0u, 0u);
        return;
    }
    void* const inner = ::nfs::Named<Find6ede30Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(answer, 0x4), CodeAddress(0x004040e0u));
    if (inner == nullptr ||
        !::nfs::CodeAt<Query6ede30Fn>(0x0040e3d0u)(inner, &first)) {
        Slot<Clear6ede30Fn>(pointer, 0x4)(pointer, 0, 0u, 0u);
        return;
    }
    void* mode = nullptr;
    if (!::nfs::CodeAt<Query6ede30Fn>(0x0040e180u)(inner, &mode)) {
        return;
    }
    volatile float cone = ::nfs::Cosine(
        Wide(NFS_OBJ(bss_00988E74)) * NFS_OBJ(sharedUnitAndBaseInterface, .unity));
    void* const player = first;
    float forward[3];
    Slot<Out6ede30Fn>(player, 0x34)(player, forward);
    ::nfs::Named<Normalize6ede30Fn>(&::nfs::math::UMath_Normalize)(forward);
    float position[3];
    {
        const float* const from = Slot<Vector6ede30Fn>(player, 0x20)(player);
        ::nfs::StoreWord(position, 0x0, Word_6ede30(from));
        ::nfs::StoreWord(position, 0x4, Word_6ede30(from + 1));
        ::nfs::StoreWord(position, 0x8, Word_6ede30(from + 2));
    }
    unsigned char* const world = Global<unsigned char*>(::nfs::race::PublishedRaceStatus::Address());
    Best6ede30 best;
    best.kind = 0;
    best.distance = 0x439b0000u;
    best.cosine = 1.0f;

    if (At<int>(world, 0x1960) == 0) {
        void* const triggers = ::nfs::attrib::GameplayManager::Current();
        const unsigned count =
            ::nfs::attrib::GameplayManager::ReadSpeedTrapCount(static_cast<const ::nfs::attrib::GameplayManager*>(triggers));
        for (unsigned index = 0; index < count; ++index) {
            unsigned char* const entry =
                reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::attrib::GameplayManager*>(
                    static_cast<void*>(::nfs::attrib::GameplayManager::Current()))->GetSpeedTrap(index));
            if (((entry[0] >> 1) & 1u) == 0) {
                continue;
            }
            void* const trigger =
                ::nfs::CodeAt<Answer6ede30Fn>(0x005de550u)(entry);
            if (trigger == nullptr || At<void*>(trigger, 0x74) == nullptr) {
                continue;
            }
            float place[3];
            ::nfs::CodeAt<Out6ede30Fn>(0x005db5e0u)(trigger, place);
            Trigger_6ede30(best, forward, position, place, cone);
        }
    } else if (::nfs::CodeAt<Int6ede30Fn>(0x00404a70u)(world) == 5 &&
               Slot<Int6ede30Fn>(mode, 0x50)(mode) != 0) {
        unsigned left = At<unsigned>(world, 0x4504);
        void** cell = reinterpret_cast<void**>(world + 0x4508);
        for (; left != 0; --left, ++cell) {
            void* const trigger = *cell;
            if (trigger == nullptr || At<void*>(trigger, 0x74) == nullptr) {
                continue;
            }
            float place[3];
            ::nfs::CodeAt<Out6ede30Fn>(0x005db5e0u)(trigger, place);
            Trigger_6ede30(best, forward, position, place, cone);
        }
    }

    // 0x006EE181: the end is re-read at every step.
    for (void** it = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
         it != Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u))) + Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(4u)));
         ++it) {
        void* const car = *it;
        if (*static_cast<void**>(Slot<Answer6ede30Fn>(car, 0x44)(car)) ==
                reinterpret_cast<void*>(::nfs::car::HelicopterVehicleKind()) ||
            !Slot<Flag6ede30Fn>(car, 0x88)(car) ||
            Slot<Flag6ede30Fn>(car, 0xbc)(car) ||
            Slot<Flag6ede30Fn>(car, 0x7c)(car)) {
            continue;
        }
        float direction[3];
        ::nfs::Named<Sub6ede30Fn>(&::nfs::math::Subtract3)(
            Slot<Vector6ede30Fn>(car, 0xc)(car), position, direction);
        const long double wide =
            ::nfs::Named<Normalize6ede30Fn>(&::nfs::math::UMath_Normalize)(direction);
        volatile float length = wide;
        if (wide > NFS_OBJ(rdata_008B01C4, .field_00)) {
            continue;
        }
        Offer_6ede30(best, forward, direction, length, cone, 1);
    }

    const int kind = best.kind;
    if (kind == 0) {
        Slot<Clear6ede30Fn>(pointer, 0x4)(pointer, 0, 0u, 0u);
        return;
    }
    volatile float angle =
        ::nfs::math::ArcCosine(::nfs::CodeAt<ClampWord6ede30Fn>(0x00401d70u)(
            Bits_6ede30(best.cosine), -1.0f, 1.0f)) *
        NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    float right[3];
    Slot<Out6ede30Fn>(player, 0x38)(player, right);
    const float* const toward = best.direction;
    const long double side = Wide(right[2]) * toward[2] +
                             Wide(right[1]) * toward[1] +
                             Wide(right[0]) * toward[0];
    if (side < NFS_OBJ(sharedFloatZero)) {
        angle = -Wide(angle);
    }
    const unsigned turn = Bits_6ede30(angle);
    const float amount = ::nfs::Named<::nfs::math::Clamp_401d70Fn>(&::nfs::math::Clamp_401d70)(
        static_cast<float>(Wide(__builtin_bit_cast(float, best.distance)) *
                           NFS_OBJ(rdata_008B058C)),
        0.0f, 1.0f);
    Slot<Point6ede30Fn>(pointer, 0x4)(pointer, kind, amount,
                                      __builtin_bit_cast(float, turn));
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeHudPointerConeAngle() {
    NFS_OBJ(bss_00988E74) = std::bit_cast<float>(0x3f490fdbu);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006ede30, nfs::world::PointToNearest_6ede30);
NFS_DIAGNOSTIC_CODE(0x006ede30, nfs::world::PointToNearest_6ede30);

NFS_BIND_CODE(0x00888f00, nfs::world::InitializeHudPointerConeAngle);
NFS_DIAGNOSTIC_CODE(0x00888f00, nfs::world::InitializeHudPointerConeAngle);

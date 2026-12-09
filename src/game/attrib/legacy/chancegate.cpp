#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/roads/wroadnav.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::world {
unsigned char NFS_THISCALL WRoadNav_GetShortcutNumber(void* self);
}  // namespace nfs::world



// 0x0076FF00, 349 bytes. thiscall -- `ret 0xc` at 0x0076FF35, 0x0076FF6A,
// 0x0077004C and 0x0077005A -- with three stack words behind the object in
// ecx. The callers are 0x00773B60 and 0x00774430. The answer is a byte.
//
// The first word is a number, and 0xFF answers yes without looking at
// anything. So does an object whose +0x7C is neither 4 nor 2.
//
// With +0x7C at 4 the answer is whether the number is the one 0x0076FDE0
// gives back, as a byte.
//
// With +0x7C at 2 the number picks a bit, 1 shifted up by it. The second and
// third words are two sets of those bits: once the second word has the bit,
// the answer is settled for good and is whether the third word has it too.
//
// Until then the bit is drawn once and then remembered. What it is drawn
// against are two numbers held for this number by the register at
// [0x0091E000]+0x1968: 0x005FB340 finds the pair, 0x00764DD0 and 0x00764DB0
// read them, and either one above 1 is taken as a hundredth of itself. The
// object's +0x84, when it stands, gives through slot 52 of the table at its
// +0x4C a weight between the two; a missing +0x84 makes that weight zero. The
// number so mixed is compared with 0x0045DA70's draw over 1, and it wins only
// by standing strictly above it -- a draw that cannot be compared at all
// loses.
//
// Whichever way it goes, the bit is put into the second word so the draw is
// not made again, and a bit that won is put into the third word as well. The
// second and third words are each written only when they are there.
//
// The original spends the caller's own first and second argument slots as
// scratch for the two numbers; it owns them, and both words it still needs are
// in registers by then.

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

// 0x0076FDE0, thiscall with nothing on the stack (bare `ret`).
using WhichFn = unsigned char NFS_THISCALL(void* self);
// 0x005FB340, thiscall with one stack word (`ret 0x4`).
// 0x00764DD0 and 0x00764DB0, thiscall with nothing on the stack.
using ReadFn = const float* NFS_THISCALL(void* pair);
// 0x0045DA70, cdecl with one float word (bare `ret`); the answer stays wide.
using DrawFn = long double(float top);
// Slot 0xD0 of the table at +0x4C: the object goes in ecx.
using WeightFn = float NFS_THISCALL(void* object);

// The game's own 1.0 and 0.01.
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);
constexpr auto kHundredth = NFS_DATA_LOCATION(earlySharedFloat0p01);

float Portion(const float* place) {
    const float held = *place;
    if (!(held > Global<const float>(NFS_LOCATION_ADDRESS(kOne)))) {
        return held;
    }
    // The original stores the product back, which rounds it.
    volatile float slot = held * Global<const float>(NFS_LOCATION_ADDRESS(kHundredth));
    return slot;
}

}  // namespace

bool NFS_THISCALL WRoadNav_MakeShortcutDecision(void* self, int number, unsigned* drawn,
                              unsigned* won) {
    auto* const nav = static_cast<::nfs::world::WRoadNav*>(self);
    if (number == 0xff) {
        return true;
    }

    const int mode = nav->field_7c;
    if (mode == 4) {
        return number ==
               static_cast<int>(::nfs::Named<WhichFn>(&::nfs::world::WRoadNav_GetShortcutNumber)(self));
    }
    if (mode != 2) {
        return true;
    }

    const unsigned bit = 1u << (static_cast<unsigned>(number) & 31u);
    if (drawn != nullptr && (*drawn & bit) != 0u) {
        return (*won & bit) != 0u;
    }

    void* const registry = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    if (registry == nullptr) {
        return true;
    }

    float weight;
    void* const source = At<void*>(self, 0x84);
    if (source != nullptr) {
        void* const object = static_cast<unsigned char*>(source) + 0x4c;
        // A real table: it is read out of the object, and the object goes in
        // ecx.
        WeightFn* const slot = reinterpret_cast<WeightFn*>(
            (*reinterpret_cast<void* const* const*>(object))[0xd0 / 4]);
        // The original stores the answer, which rounds it.
        volatile float held = slot(object);
        weight = held;
    } else {
        weight = 0.0f;
    }

    void* const pair = static_cast<void*>(reinterpret_cast<const ::nfs::race::RaceParameters*>(registry)->Shortcut((number)));
    void* const place = static_cast<unsigned char*>(pair) + 4;
    const float low = Portion(::nfs::CodeAt<ReadFn>(0x00764dd0u)(place));
    const float high = Portion(::nfs::CodeAt<ReadFn>(0x00764db0u)(place));

    const long double against =
        ::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(Global<const float>(NFS_LOCATION_ADDRESS(kOne)));
    long double mixed = static_cast<long double>(high);
    mixed = mixed - low;
    mixed = mixed * weight;
    mixed = mixed + low;

    bool answer = false;
    if (mixed > against) {
        answer = true;
        if (won != nullptr) {
            *won |= bit;
        }
    }
    if (drawn != nullptr) {
        *drawn |= bit;
    }
    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0076ff00, nfs::attrib::WRoadNav_MakeShortcutDecision);
NFS_DIAGNOSTIC_CODE(0x0076ff00, nfs::attrib::WRoadNav_MakeShortcutDecision);

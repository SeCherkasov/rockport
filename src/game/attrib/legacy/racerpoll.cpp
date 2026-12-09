#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl



// 0x00422240. Walk the racers of the session at 0x0091E000 twice and, when the
// value the second walk settles on stands above a hundred, move the float at
// 0x008EB200 half a unit and clamp it to the closed unit range.
//
// Cdecl, no stack arguments, and no caller in the image.
//
// The vocabulary is the one the other bodies around this session already use:
// 0x005DBEF0 answers the number of racers, 0x005DBED0 the racer at an index,
// a racer's identity is its +0x00, and the pair run at 0x0092FEB4 whose length
// is at 0x0092FEBC turns that identity into an object at the pair's +0x04
// through 0x005D51F0. An identity of nought and one the run does not hold both
// answer a null object, and the original then reads the object's table through
// that null without a guard -- written as it stands.
//
// The first walk looks for a racer whose +0x21 is set and whose +0x10 is one,
// and stops at the first. Nothing matching means nothing to do. Its object is
// asked slot +0x24, a byte, and that answer decides both of the things below.
//
// The second walk looks at the racers the first one skipped -- those whose
// +0x21 is nought -- and settles on one of their +0xF8. The first candidate is
// always taken, because the running value opens at -1.0f and the test is
// against nought. After that the answer to slot +0x24 decides how: when it was
// set, the smallest wins; when it was not, each racer's own object is asked
// the same slot and every racer that says yes replaces the value, so the last
// one to say yes is what remains.
//
// The step is +0.5f when slot +0x24 said yes and -0.5f when it did not, and
// the sum is written back through a float slot before it is read again --
// `fstp DWORD PTR [esp+0xc]` at 0x0042237D -- so the clamp sees the rounded
// value and not the wide one.
//
// The three float tests are read from the disassembler and not from the shape
// of the expression: `test ah,0x5` with `jnp` at 0x004222EA and 0x004222FD is
// a plain `<`; `test ah,0x41` with `jne` at 0x0042235D and 0x00422392 leaves
// only "greater" falling through, so an unordered answer takes the refusal;
// and `test ah,0x5` with `jp` at 0x004223A7 is `!(1.0f < value)`.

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

// 0x005DBED0 reads the racer record at the supplied index.
using RacerAtFn = void* NFS_THISCALL(void* race, unsigned index);

// 0x005D51F0, ours: stl/rangeops.cpp.
using LookUpFn = void*(const void* first, const void* last, unsigned key);

// Slot +0x24 of the object's own table. The call is
// `mov edx,[eax]; mov ecx,eax; call [edx+0x24]` -- two dereferences, so this
// is a real vtable and the object goes in ecx. The answer is a byte.
using AskFn = unsigned char NFS_THISCALL(void* self);

constexpr auto kRace = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kPairRun = NFS_DATA_LOCATION(bss_0092FEB0, 0x4);
constexpr auto kPairCount = NFS_DATA_LOCATION(bss_0092FEB0, 0xc);
constexpr auto kLevel = NFS_DATA_LOCATION(data_008EB200);

void* ObjectOf(void* racer) {
    const unsigned identity = At<unsigned>(racer, 0x00);
    if (identity == 0u) {
        return nullptr;
    }
    void* const first = Global<void*>(NFS_LOCATION_ADDRESS(kPairRun));
    void* const last = static_cast<unsigned char*>(first) +
                       Global<unsigned>(NFS_LOCATION_ADDRESS(kPairCount)) * 8u;
    void* const found = ::nfs::Named<LookUpFn>(&::nfs::stl::FindPairByKey_5d51f0)(first, last,
                                                             identity);
    if (found == nullptr) {
        return nullptr;
    }
    return At<void*>(found, 0x04);
}

// The original asks the object without looking at it first. The barrier is
// what keeps the compiler from folding the branch above together with the
// read below into nothing at all.
unsigned char Ask(void* object) {
    void* const asked = ::nfs::Opaque(object);
    return At<AskFn*>(At<void*>(asked, 0x00), 0x24)(asked);
}

}  // namespace

void PollRacersAndStepLevel_422240() {
    void* const race = Global<void*>(NFS_LOCATION_ADDRESS(kRace));
    const int count = ::nfs::race::RaceStatus::ReadRacerCount(
        static_cast<const ::nfs::race::RaceStatus*>(race));
    if (count <= 0) {
        return;
    }

    void* chosen = nullptr;
    for (int index = 0; index < count; ++index) {
        void* const racer = ::nfs::Named<RacerAtFn>(&::nfs::race::RecordAt_5dbed0)(
            race, static_cast<unsigned>(index));
        if (At<unsigned char>(racer, 0x21) != 0 &&
            At<int>(racer, 0x10) == 1) {
            chosen = racer;
            break;
        }
    }
    if (chosen == nullptr) {
        return;
    }

    const bool asked = Ask(ObjectOf(chosen)) != 0;

    float best = -1.0f;
    for (int index = 0; index < count; ++index) {
        void* const racer = ::nfs::Named<RacerAtFn>(&::nfs::race::RecordAt_5dbed0)(
            race, static_cast<unsigned>(index));
        if (At<unsigned char>(racer, 0x21) != 0) {
            continue;
        }

        const float candidate = At<float>(racer, 0xf8);
        bool take = best < Global<const float>(NFS_AT(sharedFloatZero));
        if (!take) {
            if (asked) {
                take = candidate < best;
            } else {
                take = Ask(ObjectOf(racer)) != 0;
            }
        }
        if (take) {
            best = candidate;
        }
    }

    if (!(best > Global<const float>(NFS_AT(earlySharedFloatHundred)))) {
        return;
    }

    const long double step = asked ? Global<const float>(NFS_AT(earlySharedFloatHalf))
                                   : Global<const float>(NFS_AT(sharedFloatNegativeHalf));
    volatile float slot = Global<const float>(NFS_LOCATION_ADDRESS(kLevel)) + step;
    const float moved = slot;

    if (moved > Global<const float>(NFS_AT(sharedFloatZero))) {
        Global<float>(NFS_LOCATION_ADDRESS(kLevel)) =
            (Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) < moved)
                ? Global<const float>(NFS_AT(sharedUnitAndBaseInterface))
                : moved;
    } else {
        Global<float>(NFS_LOCATION_ADDRESS(kLevel)) = Global<const float>(NFS_AT(sharedFloatZero));
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00422240, nfs::attrib::PollRacersAndStepLevel_422240);
NFS_DIAGNOSTIC_CODE(0x00422240, nfs::attrib::PollRacersAndStepLevel_422240);

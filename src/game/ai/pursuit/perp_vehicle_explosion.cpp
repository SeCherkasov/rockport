#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/ai/pursuit/aiperpvehicle.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::attrib {
using DefaultValuePtrFn = void*(unsigned);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::ai {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using TimeFn = long double NFS_THISCALL(void*);
using KindFn = int NFS_THISCALL(void*);
using PointerFn = void* NFS_THISCALL(void*);
using TestFn = bool NFS_THISCALL(void*);
using BindFn = void* NFS_THISCALL(void*, const void*);
using FindFn = void* NFS_THISCALL(void*, unsigned);
using HeatFn = void NFS_THISCALL(void*, int);
using NotifyFn = unsigned NFS_THISCALL(void*, unsigned, float);
// This is the existing provider's borrowed instance, not a new owned resource.
struct Instance { unsigned words[5]; };
static_assert(sizeof(Instance) == 0x14);
}

bool AIPerpVehicle::ReadExplosionTime(void* blast, volatile float& when) {
    when = static_cast<float>(Slot<TimeFn>(blast, 0x18)(blast));
    const long double now = sim::SimulationClock::ElapsedSeconds();
    return now - when <= *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatTwo));
}

int AIPerpVehicle::SelectExplosionHeat(void* other) {
    const int kind = Slot<KindFn>(other, 0x4)(other);
    // The driver query is made for every recent event, before selecting kind.
    void* const driver = Slot<PointerFn>(other, 0x80)(other);
    const bool driven = driver != nullptr && Slot<TestFn>(driver, 0x54)(driver);
    int amount = 0;
    if (kind == 2) {
        if (driven) {
            Instance instance;
            CodeAt<BindFn>(0x00407cc0u)(
                &instance, Slot<PointerFn>(other, 0x44)(other));
            const void* found = ::nfs::attrib::GetValuePtr(
                &instance, 0x6db7d192u, 0u);
            if (found == nullptr) {
                found = Named<attrib::DefaultValuePtrFn>(&attrib::DefaultValuePtr)(4u);
            }
            amount = *static_cast<const int*>(found);
            ::nfs::attrib::HandleRelease(
       reinterpret_cast<::nfs::attrib::CollectionHandle*>(&instance));
        }
    } else if (kind == 1) {
        void* const list = At<void*>(other, 0x4);
        void* const party = Named<FindFn>(&stl::SortedFindValue8)(
            list, CodeAddress(0x004040e0u));
        // The first lookup remains unchecked. The second runs only on false.
        if (!Slot<TestFn>(party, 0x7c)(party) &&
            Named<FindFn>(&stl::SortedFindValue8)(
                list, CodeAddress(0x004038e0u)) != nullptr) {
            amount = 0x7d0;
        }
    }
    return amount;
}

void AIPerpVehicle::ApplyExplosionHeat(int amount) {
    void* const vehicle = reinterpret_cast<unsigned char*>(this) + 0x4c;
    if (Slot<PointerFn>(vehicle, 0xa0)(vehicle) != nullptr) {
        void* const heat = &field_758;
        Slot<HeatFn>(heat, 0x18)(heat, amount);
    }
}

unsigned AIPerpVehicle::OnCausedExplosion(void* blast, void* other) {
    volatile float when;
    if (ReadExplosionTime(blast, when)) {
        const int amount = SelectExplosionHeat(other);
        if (amount != 0) ApplyExplosionHeat(amount);
    }
    // Even stale/unsupported events notify. Read the owner after all callbacks
    // and return the complete response, including every high bit.
    return Slot<NotifyFn>(other, 0x84)(other, collisionNoticeOwner, when);
}
}  // namespace nfs::ai

#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/instances/default_value.h"
#include "game/ai/legacy/groundsupportrequest.h"
#include "game/ai/pursuit/aipursuit.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/sim/interface_registry.h"
#include "game/sim/random.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL Attrib_Gen_pursuitsupport_HeavySupportOptions(void*, int);
void* NFS_THISCALL Attrib_Gen_pursuitsupport_LeaderSupportOptions(void*, int);
void* NFS_THISCALL GetValuePtr(void*, unsigned key, int index);
void NFS_THISCALL SplitAcrossRecords_424110(void*, void* output, int* count);
}  // namespace nfs::attrib
namespace nfs::ai {

namespace {
// Borrowed prefixes only: these describe the slots and records consumed by
// 418ee0 and 42b820, without defining another interface's allocation extent.
struct RegistryOwner;
using Query = void* NFS_THISCALL(void*);
using Accept = unsigned char NFS_THISCALL(void*, void* vehicle);
using Drop = void NFS_THISCALL(void*);
struct PursuitSupportTable {
    void* unknown00[2];
    Query* holder;
    void* unknown0c[16];
    Accept* acceptsVehicle;
};
struct __attribute__((may_alias)) PursuitSupportFace {
    PursuitSupportTable* volatile table;
};
struct __attribute__((may_alias)) SupportHolder {
    unsigned char unknown00[0x1c];
    RegistryOwner* volatile owner;
};
struct __attribute__((may_alias)) RegistryOwner {
    unsigned unknown00;
    sim::InterfaceRegistry* volatile registry;
};
struct SupportAttributesTable {
    void* unknown00[5];
    Query* attributes;
};
struct __attribute__((may_alias)) SupportAttributesFace {
    SupportAttributesTable* volatile table;
};
struct SupportVehicleTable {
    void* unknown00[3];
    Drop* dismiss;
};
struct __attribute__((may_alias)) SupportVehicleFace {
    SupportVehicleTable* volatile table;
};
static_assert(offsetof(PursuitSupportTable, holder) == 8);
static_assert(offsetof(PursuitSupportTable, acceptsVehicle) == 0x4c);
static_assert(offsetof(SupportHolder, owner) == 0x1c);
static_assert(offsetof(RegistryOwner, registry) == 4);
static_assert(offsetof(SupportAttributesTable, attributes) == 0x14);
static_assert(offsetof(SupportVehicleTable, dismiss) == 0xc);

struct __attribute__((may_alias)) WeightedSupportOption {
    unsigned unknown00;
    unsigned weight;
    void* vehicle;
};
static_assert(offsetof(WeightedSupportOption, weight) == 4);
static_assert(offsetof(WeightedSupportOption, vehicle) == 8);
static_assert(sizeof(WeightedSupportOption) == 0xc);

struct __attribute__((may_alias)) LeaderSupportOption {
    unsigned unknown00;
    unsigned weight;
    void* vehicle;
    unsigned thresholdChance;
    float threshold;
};
static_assert(offsetof(LeaderSupportOption, weight) == 4);
static_assert(offsetof(LeaderSupportOption, vehicle) == 8);
static_assert(offsetof(LeaderSupportOption, thresholdChance) == 0xc);
static_assert(offsetof(LeaderSupportOption, threshold) == 0x10);
static_assert(sizeof(LeaderSupportOption) == 0x14);

// SplitAcrossRecords fills eight 24-byte records. The final two words are
// intentionally not initialized by the caller.
struct SupportQuota {
    unsigned first;
    unsigned last;
    unsigned key;
    unsigned empty;
    int amount;
    unsigned unknown14;
};
static_assert(offsetof(SupportQuota, amount) == 0x10);
static_assert(sizeof(SupportQuota) == 0x18);

using FirstValue = const float* NFS_THISCALL(void*);
using Count = int NFS_THISCALL(void*);

int SampleBudget() {
    const unsigned sampled = static_cast<unsigned>(sim::SimulationRandom::Shared().Next());
    // Native IMUL truncates to a DWORD before SAR, including overflow.
    return static_cast<int>(sampled * 100u) >> 16;
}

int SubtractWeight(int budget, unsigned weight) {
    return static_cast<int>(static_cast<unsigned>(budget) - weight);
}

}  // namespace

void* AIPursuit::GetSupportAttributes() {
    auto* const face = reinterpret_cast<PursuitSupportFace*>(&field_48);
    if (face->table->holder(face) == nullptr) {
        return nullptr;
    }
    auto* const holder = static_cast<SupportHolder*>(face->table->holder(face));
    RegistryOwner* const owner = holder->owner;
    if (owner == nullptr) {
        return nullptr;
    }
    void* const found = owner->registry->Find(CodeAddress(0x004037e0u));
    if (found == nullptr) {
        return nullptr;
    }
    auto* const attributes = static_cast<SupportAttributesFace*>(found);
    return attributes->table->attributes(attributes);
}

void AIPursuit::SelectThresholdLeader(void* attributes, int budget) {
    int index = 0;
    int count = CodeAt<Count>(0x00403680)(attributes);
    while (count > 0) {
        auto* const entry = static_cast<volatile LeaderSupportOption*>(
            attrib::Attrib_Gen_pursuitsupport_LeaderSupportOptions(attributes, index));
        unsigned char below;
        // Only "less" selects; unordered follows the native JP skip.
        asm volatile("flds %[reading]\n\t"
                     "fcomps %[threshold]\n\t"
                     "fnstsw %%ax\n\t"
                     "testb $5, %%ah"
                     : "=@ccnp"(below)
                     : [reading] "m"(entry->threshold),
                       [threshold] "m"(field_fc)
                     : "eax", "st", "cc", "memory");
        if (below != 0u) {
            leaderThresholdSeen = 1;
            if (entry->thresholdChance > static_cast<unsigned>(budget)) {
                leaderSupportEntry = const_cast<LeaderSupportOption*>(entry);
                selectedSupportVehicle = entry->vehicle;
                supportState = 1;
                break;
            }
        }
        index = static_cast<int>(static_cast<unsigned>(index) + 1u);
        count = CodeAt<Count>(0x00403680)(attributes);
        if (index >= count) {
            break;
        }
    }
}

int AIPursuit::SelectWeightedGroundSupport(void* attributes, int budget) {
    if (static_cast<const volatile AIPursuit*>(this)->field_cc == 0) {
        int index = 0;
        int count = CodeAt<Count>(0x00403600)(attributes);
        while (count > 0) {
            auto* const entry = static_cast<volatile WeightedSupportOption*>(
                attrib::Attrib_Gen_pursuitsupport_HeavySupportOptions(attributes, index));
            budget = SubtractWeight(budget, entry->weight);
            if (budget < 0) {
                heavySupportEntry = const_cast<WeightedSupportOption*>(entry);
                selectedSupportVehicle = entry->vehicle;
                supportState = 1;
                heavySupportDelayBits = 0x41700000u;
                break;
            }
            index = static_cast<int>(static_cast<unsigned>(index) + 1u);
            count = CodeAt<Count>(0x00403600)(attributes);
            if (index >= count) {
                break;
            }
        }
    }
    if (budget >= 0) {
        int index = 0;
        int count = CodeAt<Count>(0x00403680)(attributes);
        while (count > 0) {
            void* entryStorage = attrib::GetValuePtr(attributes, 0xebd53935u, index);
            if (entryStorage == nullptr) {
                entryStorage = ::nfs::attrib::DefaultValuePtr(0x14);
            }
            auto* const entry = static_cast<volatile WeightedSupportOption*>(entryStorage);
            budget = SubtractWeight(budget, entry->weight);
            if (budget < 0) {
                leaderSupportEntry = entryStorage;
                selectedSupportVehicle = entry->vehicle;
                supportState = 1;
                break;
            }
            index = static_cast<int>(static_cast<unsigned>(index) + 1u);
            count = CodeAt<Count>(0x00403680)(attributes);
            if (index >= count) {
                break;
            }
        }
    }
    return budget;
}

void* AIPursuit::RequestGroundSupport() {
    const volatile AIPursuit& live = *this;
    if (live.field_130 != 0) {
        return nullptr;
    }
    if (groundSupportEnabled == 0) {
        return nullptr;
    }
    if (live.field_131 != 0) {
        return nullptr;
    }
    if (supportState != 0) {
        return &field_1dc;
    }
    unsigned char refuse;
    asm volatile("flds %[countdown]\n\t"
                 "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $1, %%ah"
                 : "=@cce"(refuse)
                 : [countdown] "m"(field_258)
                 : "eax", "st", "cc", "memory");
    if (refuse != 0u) {
        return nullptr;
    }
    supportRetryBits = 0x41200000u;
    void* const attributes = GetSupportAttributes();
    const float* const first = CodeAt<FirstValue>(0x004036e0)(attributes);
    unsigned char above;
    asm volatile("flds %[first]\n\t"
                 "fcomps %[threshold]\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $65, %%ah"
                 : "=@cce"(above)
                 : [first] "m"(*first), [threshold] "m"(field_fc)
                 : "eax", "st", "cc", "memory");
    if (above != 0u) {
        return nullptr;
    }
    int budget = SampleBudget();
    if (leaderThresholdSeen == 0) {
        SelectThresholdLeader(attributes, budget);
    }
    if (supportState != 1) {
        budget = SampleBudget();
        budget = SelectWeightedGroundSupport(attributes, budget);
    }
    if (leaderSupportEntry != nullptr && supportState == 1 && live.field_1ac != 0) {
        supportState = 0;
        leaderSupportEntry = nullptr;
    }
    // A threshold selection alone does not make budget negative. Preserve
    // the original nullable reply independently of the published state.
    return budget >= 0 ? nullptr : &field_1dc;
}

void AIPursuit::CullContingent() {
    SupportQuota quotas[8];
    for (auto& quota : quotas) {
        quota.empty = NFS_AT(sharedZeroSentinel);
    }
    for (auto& quota : quotas) {
        quota.first = 0;
        quota.last = 0;
        quota.key = 0;
    }
    int count = 0;
    attrib::SplitAcrossRecords_424110(this, quotas, &count);
    const volatile PursuitContingentPair* pair = contingent.first;
    PursuitContingentPair* const initialEnd = contingent.last;
    int running = 0;
    int chosenWeight = 0;
    unsigned chosen = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(sharedNullGameKey));
    if (pair == initialEnd) {
        return;
    }
    const volatile int& liveCount = count;
    for (;;) {
        const int initialCount = liveCount;
        int weight = static_cast<int>(pair->weight);
        if (initialCount > 0) {
            int i = 0;
            do {
                const unsigned key = pair->key;
                if (quotas[i].key == key) {
                    weight = SubtractWeight(weight, static_cast<unsigned>(quotas[i].amount));
                    break;
                }
                const int freshCount = liveCount;
                ++i;
                if (i >= freshCount) {
                    break;
                }
            } while (true);
        }
        if (weight > 0) {
            struct {
                int sampled;
                int running;
                int total;
            } kernel;
            kernel.sampled = sim::SimulationRandom::Shared().Next();
            kernel.running = running;
            unsigned char select;
            // Preserve integer wrap, x87 width, comparison masks and order.
            asm volatile(
                "fildl 0(%[kernel])\n\t"
                "movl 4(%[kernel]), %%eax\n\t"
                "leal (%%eax,%[weight]), %%ecx\n\t"
                "movl %%ecx, 8(%[kernel])\n\t"
                "fmuls " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
                "fildl 4(%[kernel])\n\t"
                "fidivl 8(%[kernel])\n\t"
                "fcompp\n\t"
                "fnstsw %%ax\n\t"
                "testb $65, %%ah"
                : "=@ccnp"(select), "+m"(kernel)
                : [kernel] "r"(&kernel), [weight] "r"(weight)
                : "eax", "ecx", "st", "st(1)", "cc", "memory");
            if (select != 0u) {
                chosen = pair->key;
                chosenWeight = weight;
                break;
            }
            running = kernel.total;
        }
        PursuitContingentPair* const freshEnd = contingent.last;
        pair = reinterpret_cast<const volatile PursuitContingentPair*>(
            reinterpret_cast<unsigned>(pair) + 8u);
        if (pair == freshEnd) {
            break;
        }
    }
    if (chosen != *reinterpret_cast<const volatile unsigned*>(
                      NFS_AT(sharedNullGameKey))) {
        CullVehicles(chosen, chosenWeight > 2 ? 2 : chosenWeight);
    }
}

void AIPursuit::DismissGroundSupport() {
    if (groundSupportEnabled != 0) {
        return;
    }
    if (supportState != 2) {
        return;
    }
    void* const owner = heavySupportEntry;
    void* const ownerSlot = &field_1dc;
    if (owner == nullptr) {
        return;
    }
    void** item = vehicles;
    unsigned count = vehicleCount;
    void** end = reinterpret_cast<void**>(reinterpret_cast<unsigned>(item) + count * 4u);
    if (item != end) {
        do {
            void* const entry = *item;
            auto* const filter = reinterpret_cast<PursuitSupportFace*>(&field_48);
            if (filter->table->acceptsVehicle(filter, entry) != 0) {
                auto* const record = static_cast<RegistryOwner*>(entry);
                void* const found = record->registry->Find(CodeAddress(0x004038e0u));
                if (found != nullptr) {
                    auto* const vehicle = static_cast<SupportVehicleFace*>(found);
                    vehicle->table->dismiss(vehicle);
                }
            }
            count = vehicleCount;
            void** const freshBase = vehicles;
            item = reinterpret_cast<void**>(reinterpret_cast<unsigned>(item) + 4u);
            end = reinterpret_cast<void**>(reinterpret_cast<unsigned>(freshBase) + count * 4u);
        } while (item != end);
    }
    reinterpret_cast<GroundSupportRequest*>(ownerSlot)->Reset();
}

void AIPursuit::RemoveUnwantedVehicles() {
    CullContingent();
    DismissGroundSupport();
}

}  // namespace nfs::ai

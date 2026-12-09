#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "game/attrib/keys/reference_key.h"
#include "game/attrib/behavior_component.h"
#include "game/sim/packet_dispatch.h"
#include "game/car/effects/soundcar.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
struct Lookup_696690;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}
namespace nfs::car {
void* NFS_THISCALL PostCounted_6f4400(void*, unsigned, const void*);

namespace {
struct __attribute__((may_alias)) SoundCarParameters {
    unsigned unk_00;
    void* volatile parent;
};
struct __attribute__((may_alias)) SoundCarConstructionResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x40];
    sim::RegisteredInterface primaryListener;
    sim::RegisteredInterface secondaryListener;
    void* volatile service;
    unsigned char unk_60[0x24];
    attrib::CollectionHandle specifications;
};
struct __attribute__((may_alias)) SoundCarOwnerTable {
    unsigned char unk_00[0x44];
    void* NFS_THISCALL (*Description)(void*);
    unsigned char unk_48[0x28];
    void* NFS_THISCALL (*Identifier)(void*);
};
struct __attribute__((may_alias)) SoundCarOwner {
    const SoundCarOwnerTable* volatile table;
    void* volatile bindings;
    unsigned volatile count;
};
struct __attribute__((may_alias)) SoundCarPeerTable {
    unsigned char unk_00[0x40];
    unsigned char NFS_THISCALL (*Enabled)(void*);
};
struct __attribute__((may_alias)) SoundCarPeer {
    const SoundCarPeerTable* volatile table;
};
struct __attribute__((may_alias)) SoundCarRecord {
    unsigned unk_00;
    unsigned volatile name;
};
struct __attribute__((may_alias)) SoundCarProfile {
    unsigned char unk_00[0x5c];
    unsigned volatile mappedRange;
};
struct __attribute__((may_alias)) SoundCarRawWord {
    volatile unsigned value;
};
struct SoundCarNotice {
    volatile unsigned table;
    volatile unsigned description;
    void* volatile identifier;
    volatile unsigned extra;
    volatile unsigned char enabled;
    unsigned char unk_11[3];
    volatile unsigned count;
};
static_assert(offsetof(SoundCarConstructionResources, primaryListener) == 0x4c);
static_assert(offsetof(SoundCarConstructionResources, secondaryListener) == 0x54);
static_assert(offsetof(SoundCarConstructionResources, service) == 0x5c);
static_assert(offsetof(SoundCarConstructionResources, specifications) == 0x84);
static_assert(sizeof(SoundCarConstructionResources) == sizeof(SoundCar));
static_assert(offsetof(SoundCarOwnerTable, Description) == 0x44);
static_assert(offsetof(SoundCarOwnerTable, Identifier) == 0x70);
static_assert(offsetof(SoundCarPeerTable, Enabled) == 0x40);
static_assert(offsetof(SoundCarNotice, enabled) == 0x10);
static_assert(offsetof(SoundCarNotice, count) == 0x14);
static_assert(sizeof(SoundCarNotice) == 0x18);

// Native6B4787..479C borrows the physical outgoing hash word, not a copy.
__attribute__((naked, noipa)) void* PublishSoundCarService(
    void*, volatile unsigned*, const SoundCarNotice*, volatile int*) {
    asm volatile("movl 4(%%esp),%%ecx\n\tmovl 8(%%esp),%%edx\n\t"
                 "movl 12(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 4(%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl 24(%%esp),%%eax\n\tmovl $4,(%%eax)\n\t"
                 "movl %%esp,(%%edx)\n\tmovl $0xa3f44e2e,(%%esp)\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&PostCounted_6f4400) : "memory");
}

struct SoundCarConstruction {
    SoundCar* const car;
    volatile unsigned* const originalWords;
    SoundCarParameters* const parameters;
    SoundCarNotice notice;
    volatile int credit;

    SoundCarConstruction(SoundCar* object, volatile unsigned* words,
                         SoundCarParameters* source)
        : car(object), originalWords(words), parameters(source), credit(-1) {}

    SoundCarConstructionResources& Resources() const {
        return *reinterpret_cast<SoundCarConstructionResources*>(car);
    }
    void RegisterListeners() {
        ::nfs::attrib::BehaviorComponent::ConstructEntry(car, parameters, nullptr);
        void* parent = parameters->parent;
        // Native6B45EF reads the held source before arming base cleanup.
        asm volatile("" : "+r"(parent) :: "memory");
        credit = 0;
        void* registry = parent != nullptr
            ? static_cast<unsigned char*>(parent) + 0x10 : nullptr;
        auto& resources = Resources();
        resources.primaryListener.table = NFS_AT(sharedUnitAndBaseInterface, 4);
        resources.primaryListener.registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x694080), &resources.primaryListener);
        resources.primaryListener.table = ::nfs::car::kSoundPrimaryListener.Address();

        parent = parameters->parent;
        // Native6B461E reloads this parent before the first listener credit.
        asm volatile("" : "+r"(parent) :: "memory");
        credit = 1;
        registry = parent != nullptr
            ? static_cast<unsigned char*>(parent) + 0x10 : nullptr;
        resources.secondaryListener.table = NFS_AT(sharedUnitAndBaseInterface, 4);
        resources.secondaryListener.registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x5dbd40), &resources.secondaryListener);
        resources.secondaryListener.table = ::nfs::car::kSoundSecondaryListener.Address();
    }
    void BindSpecifications() {
        void* owner = car->behaviorOwner;
        asm volatile("" : "+r"(owner) :: "memory");
        auto& resources = Resources();
        resources.secondaryListener.table = NFS_AT(rdata_008AB8F8, 0xc4);
        credit = 2;
        resources.primaryTable = NFS_AT(rdata_008AB8F8, 0xdc);
        resources.secondaryTable = NFS_AT(rdata_008AB8F8, 0xd4);
        resources.primaryListener.table = NFS_AT(rdata_008AB8F8, 0xcc);
        resources.service = nullptr;
        reinterpret_cast<volatile SoundCarRawWord*>(&car->mappedRange)->value = 0u;
        const unsigned key = attrib::RefKey<attrib::ReferenceKey::Engine>(owner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696690>(
            &resources.specifications, key);
    }
    void* FindEntry(unsigned key) const {
        auto* const owner = static_cast<SoundCarOwner*>(car->behaviorOwner);
        return stl::SortedFindValue8(owner->bindings, key);
    }
    void GatherSources() {
        auto* const owner = static_cast<SoundCarOwner*>(car->behaviorOwner);
        void* bindings = owner->bindings;
        // Native6B4692 observes this map before arming handle cleanup.
        asm volatile("" : "+r"(bindings) :: "memory");
        credit = 3;
        car->rangeSource = stl::SortedFindValue8(bindings, CodeAddress(0x404020));
        car->controlSource = FindEntry(CodeAddress(0x403f90));
        car->transmissionSource = FindEntry(CodeAddress(0x404010));
        car->entrySource = FindEntry(CodeAddress(0x404040));
        car->meterSource = FindEntry(CodeAddress(0x405000));
        car->stateSource = FindEntry(CodeAddress(0x403700));
        car->stateGate = FindEntry(CodeAddress(0x403770));
        car->stateOverride = reinterpret_cast<unsigned>(FindEntry(CodeAddress(0x445650)));
    }
    void PublishService() {
        auto* profile = static_cast<SoundCarProfile*>(car->mappingProfile);
        asm volatile("" : "+r"(profile) :: "memory");
        auto* owner = static_cast<SoundCarOwner*>(car->behaviorOwner);
        asm volatile("" : "+r"(owner) :: "memory");
        unsigned range = profile->mappedRange;
        asm volatile("" : "+r"(range) :: "memory");
        auto* peer = static_cast<SoundCarPeer*>(car->sourceOwner);
        asm volatile("" : "+r"(peer) :: "memory");
        // The profile word is published as raw bits, with no FP conversion.
        reinterpret_cast<volatile SoundCarRawWord*>(&car->mappedRange)->value = range;
        auto* table = owner->table;
        asm volatile("" : "+r"(table) :: "memory");
        const unsigned count = owner->count;
        auto* const record = static_cast<SoundCarRecord*>(table->Description(owner));
        unsigned description = record->name;
        asm volatile("" : "+r"(description) :: "memory");
        auto* peerTable = peer->table;
        asm volatile("" : "+r"(peerTable) :: "memory");
        originalWords[0] = description;
        const unsigned char enabled = peerTable->Enabled(peer);
        table = owner->table;
        void* const identifier = table->Identifier(owner);
        const unsigned currentDescription = originalWords[0];
        const unsigned extra = originalWords[1];
        notice.table = ::nfs::car::kSoundCarServicePacket.Address();
        notice.description = currentDescription;
        notice.identifier = identifier;
        notice.extra = extra;
        notice.enabled = enabled;
        notice.count = count;
        Resources().service = PublishSoundCarService(car, originalWords, &notice, &credit);
        // Native returns without running any of the five unwind-only actions.
        credit = -1;
    }
    static void Initialize(void* payload) {
        auto& state = *static_cast<SoundCarConstruction*>(payload);
        state.RegisterListeners();
        state.BindSpecifications();
        state.GatherSources();
        state.PublishService();
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SoundCarConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 4: ::nfs::sim::PacketDispatch::RestoreBaseTable(state.notice.table); break;
        case 3: state.Resources().specifications.Release(); break;
        case 2: sim::RegisteredInterface::ReleaseStorage(&state.Resources().secondaryListener); break;
        case 1: sim::RegisteredInterface::ReleaseStorage(&state.Resources().primaryListener); break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(state.car); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SoundCarConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void* SoundCar::ConstructIncoming(SoundCar* car, volatile unsigned* originalWords) {
    auto* const source = reinterpret_cast<SoundCarParameters*>(originalWords[0]);
    SoundCarConstruction construction(car, originalWords, source);
    platform::RunWithRuntimeCleanup(&SoundCarConstruction::Initialize,
                                   &SoundCarConstruction::ReleaseRemaining, &construction);
    return car;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SoundCar::ConstructEntry(void*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&SoundCar::ConstructIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b45c0, nfs::car::SoundCar::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b45c0, nfs::car::SoundCar::ConstructEntry);

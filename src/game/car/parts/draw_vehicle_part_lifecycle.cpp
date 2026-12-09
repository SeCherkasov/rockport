#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/parts/draw_vehicle_interface_tables.h"
#include "game/car/original_data/objects.h"
#include "game/car/damage/smackabletrigger.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/parts/drawvehicle_part.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/model_object.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
}
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using RemoveNodeFn = void NFS_THISCALL(void*, void*);
using BindFn = attrib::CollectionHandle* NFS_THISCALL(
    attrib::CollectionHandle*, void*, unsigned, void*);

volatile Word& LivePartCount() {
    return *reinterpret_cast<volatile Word*>(::nfs::car::kDrawVehiclePartCount.Address());
}

sim::ModelObject* ModelBase(DrawVehicle_Part* part) {
    return static_cast<sim::ModelObject*>(static_cast<void*>(part));
}
}

void DrawVehicle_Part::InstallLifetimeTables() {
    *reinterpret_cast<volatile Word*>(&field_0) = ::nfs::car::kDrawPartPrimary.Address();
    *reinterpret_cast<volatile Word*>(&field_8) = ::nfs::car::kDrawPartTasks.Address();
    *reinterpret_cast<volatile Word*>(&field_2c) = ::nfs::car::kDrawPartAttachments.Address();
    *reinterpret_cast<volatile Word*>(&field_34) = ::nfs::car::kDrawPartModel.Address();
    *reinterpret_cast<volatile Word*>(&field_40) = ::nfs::car::kDrawPartEnrollment.Address();
    *reinterpret_cast<volatile Word*>(&registrationTable) = ::nfs::car::kDrawPartRegistration.Address();
}

attrib::CollectionHandle* NFS_THISCALL DrawVehicle_Part::AttributesEntry(IModel*) {
    // ConstructEntry initializes the handle at whole +0xa4. The 0x008AB260
    // model table receives the +0x34 address point.
    constexpr unsigned offset = offsetof(DrawVehicle_Part, field_a4) -
        offsetof(DrawVehicle_Part, field_34);
    static_assert(offset == 0x70);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

void DrawVehicle_Part::InitializePartRegistration() {
    unsigned address = reinterpret_cast<unsigned>(this);
    asm volatile("" : "+r"(address) :: "memory");
    void* registry = address != 0 ? reinterpret_cast<void*>(address + 0x10u) : nullptr;
    asm volatile("" : "+r"(registry) :: "memory");
    *reinterpret_cast<volatile Word*>(&registrationTable) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    *reinterpret_cast<void* volatile*>(&registrationOwner) = registry;
    stl::SortedInsert8(registry, CodeAddress(0x00667d30u), &registrationTable);
    *reinterpret_cast<volatile Word*>(&registrationTable) = NFS_AT(vehiclePartDrawRegistrationDispatch);
}

void DrawVehicle_Part::UnlinkPartRegistration(volatile int& credit) {
    *reinterpret_cast<volatile Word*>(&registrationTable) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    void* registry = *reinterpret_cast<void* volatile*>(&registrationOwner);
    asm volatile("" : "+r"(registry) :: "memory");
    credit = 0;
    asm volatile("" ::: "memory");
    CodeAt<RemoveNodeFn>(0x005d5a50u)(registry, &registrationTable);
}

void DrawVehicle_Part::ResetSimulationState() {
    if (*reinterpret_cast<volatile unsigned char*>(&resourceFlag) != 0) {
        *reinterpret_cast<volatile unsigned char*>(&resourceFlag) = 0;
        *reinterpret_cast<volatile Word*>(&field_bc) = 0;
    }
}

struct DrawVehicle_Part::Lifetime {
    DrawVehicle_Part* part;
    volatile unsigned* originalArguments = nullptr;
    unsigned first = 0;
    unsigned third = 0;
    unsigned fifth = 0;
    void* heldTrigger = nullptr;
    bool nullableNode = false;
    volatile int credit = -1;

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        asm volatile("" ::: "memory");
        if (credit == 2) {
            auto* instance = reinterpret_cast<attrib::CollectionHandle*>(
                reinterpret_cast<unsigned char*>(state.part) + 0xa4);
            ::nfs::attrib::HandleRelease(instance);
        } else if (credit == 1) {
            // The destruction funclet preserves the nullable base cast;
            // the construction funclet simply adds +0x94 to its held self.
            void* node = state.nullableNode && state.part == nullptr ? nullptr :
                reinterpret_cast<void*>(reinterpret_cast<unsigned>(state.part) + 0x94u);
            sim::RegisteredInterface::ReleaseStorage(node);
        } else if (credit == 0) {
            ModelBase(state.part)->Destroy();
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.credit >= 0) {
            // Advancing the credit before each action also protects the
            // remaining actions when a cleanup itself throws.
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, payload);
        }
    }

    static void Construct(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        DrawVehicle_Part* part = state.part;
        asm volatile("" : "+r"(part) :: "memory");
        sim::ModelObject::Initialize(part, reinterpret_cast<void*>(state.first),
                                    state.third, state.fifth, 2u);
        state.credit = 0;
        asm volatile("" ::: "memory");
        part->InitializePartRegistration();

        // Native reads the fourth incoming word after SortedInsert8 but
        // holds it before arming the node and publishing the final tables.
        void* collection = reinterpret_cast<void*>(state.originalArguments[3]);
        asm volatile("" : "+r"(collection) :: "memory");
        state.credit = 1;
        asm volatile("" ::: "memory");
        part->InstallLifetimeTables();
        *reinterpret_cast<void* volatile*>(&part->pooledRecord) = nullptr;
        CodeAt<BindFn>(0x006698a0u)(
            reinterpret_cast<attrib::CollectionHandle*>(&part->field_a4),
            collection, 0u, nullptr);

        unsigned count = LivePartCount();
        asm volatile("" : "+r"(count) :: "memory");
        const unsigned owner = state.originalArguments[1];
        *reinterpret_cast<volatile unsigned char*>(&part->resourceFlag) = 0;
        *reinterpret_cast<volatile Word*>(&part->field_bc) = 0;
        *reinterpret_cast<volatile Word*>(&part->simulationOwnerWord) = owner;
        LivePartCount() = count + 1u;
        asm volatile("" ::: "memory");
        state.credit = -1;
    }

    static void Destroy(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        DrawVehicle_Part* part = state.part;
        asm volatile("" : "+r"(part) :: "memory");
        part->InstallLifetimeTables();
        state.heldTrigger = *reinterpret_cast<void* volatile*>(&part->pooledRecord);
        asm volatile("" ::: "memory");
        state.credit = 2;
        asm volatile("" ::: "memory");
        void* trigger = state.heldTrigger;
        asm volatile("" : "+r"(trigger) :: "memory");
        if (trigger != nullptr) {
            static_cast<SmackableTrigger*>(trigger)->Destroy();
            memory::FastMemFree(memory::kFastMem, trigger, 8u, nullptr);
            *reinterpret_cast<void* volatile*>(&part->pooledRecord) = nullptr;
        }
        part->ResetSimulationState();
        LivePartCount() = LivePartCount() - 1u;
        state.credit = 1;
        asm volatile("" ::: "memory");
        ::nfs::attrib::HandleRelease(
            reinterpret_cast<::nfs::attrib::CollectionHandle*>(reinterpret_cast<unsigned char*>(part) + 0xa4));

        // Native holds this owner before reducing the node credit. Keep the
        // normal inline unlink distinct from the exceptional node action.
        part->UnlinkPartRegistration(state.credit);
        state.credit = -1;
        asm volatile("" ::: "memory");
        ModelBase(part)->Destroy();
    }
};

struct DrawVehiclePartLifetimeEntries {
    __attribute__((used, noipa, force_align_arg_pointer))
    static DrawVehicle_Part* Construct(DrawVehicle_Part* part, volatile unsigned* incoming) {
        DrawVehicle_Part::Lifetime state{part};
        state.originalArguments = incoming;
        // Original third/fifth/first are read before entering the base.
        state.third = incoming[2];
        state.fifth = incoming[4];
        state.first = incoming[0];
        asm volatile("" ::: "memory");
        platform::RunWithRuntimeCleanup(&DrawVehicle_Part::Lifetime::Construct,
            &DrawVehicle_Part::Lifetime::ReleaseRemaining, &state);
        return part;
    }

    __attribute__((used, noipa, force_align_arg_pointer))
    static void FreeStorage(DrawVehicle_Part* part) {
        memory::FastMemFree(memory::kFastMem, part, 0xc4u, nullptr);
    }
};

__attribute__((naked)) DrawVehicle_Part* NFS_THISCALL
DrawVehicle_Part::ConstructEntry(DrawVehicle_Part*, void*, void*, void*, void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[construct]\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $20"
                 : : [construct] "i"(&DrawVehiclePartLifetimeEntries::Construct) : "memory");
}

void DrawVehicle_Part::Destroy() {
    Lifetime state{this};
    state.nullableNode = true;
    platform::RunWithRuntimeCleanup(&Lifetime::Destroy, &Lifetime::ReleaseRemaining, &state);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DrawVehicle_Part::DestroyEntry(DrawVehicle_Part* part) {
    part->Destroy();
}

__attribute__((naked)) DrawVehicle_Part* NFS_THISCALL
DrawVehicle_Part::DeleteEntry(DrawVehicle_Part*, unsigned) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
                 "movl %%ecx, %%esi\n\t"
                 "call %c[destroy]\n\t"
                 "testb $1, 8(%%esp)\n\t"
                 "jz 1f\n\t"
                 "testl %%esi, %%esi\n\t"
                 "jz 1f\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[free]\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "1: movl %%esi, %%eax\n\t"
                 "popl %%esi\n\t.cfi_restore %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $4"
                 : : [destroy] "i"(&DrawVehicle_Part::DestroyEntry),
                     [free] "i"(&DrawVehiclePartLifetimeEntries::FreeStorage) : "memory");
}

#define PART_DELETE_ADJUST(Name, Offset) \
__attribute__((naked)) void* NFS_THISCALL DrawVehicle_Part::Name(void*, unsigned) { \
    asm volatile("subl $" #Offset ", %%ecx\n\tjmp %c[destroy]" \
        : : [destroy] "i"(&DrawVehicle_Part::DeleteEntry) : "memory"); \
}
PART_DELETE_ADJUST(DeleteFromTasks, 0x08)
PART_DELETE_ADJUST(DeleteFromAttachments, 0x2c)
PART_DELETE_ADJUST(DeleteFromModel, 0x34)
PART_DELETE_ADJUST(DeleteFromEnrollment, 0x40)
PART_DELETE_ADJUST(DeleteFromPartInterface, 0x94)
#undef PART_DELETE_ADJUST

unsigned DrawVehicle_Part::ApplySimulationParameters(void* source) {
    return ApplySimulationParametersEntry(this, source);
}

// Keep the FLD before the aliased BYTE publication, the FSTP after it, and
// the complete native return (source high24/AL1) without a second source load.
__attribute__((naked)) unsigned NFS_THISCALL
DrawVehicle_Part::ApplySimulationParametersEntry(DrawVehicle_Part*, void*) {
    asm volatile("movl 4(%%esp), %%eax\n\t"
                 "flds 8(%%eax)\n\t"
                 "movb 4(%%eax), %%al\n\t"
                 "movb %%al, 0x68(%%ecx)\n\t"
                 "fstps 0x64(%%ecx)\n\t"
                 "movb $1, %%al\n\t"
                 "ret $4" : : : "eax", "st", "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006935a0, nfs::car::DrawVehicle_Part::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006935a0, nfs::car::DrawVehicle_Part::ConstructEntry);
NFS_BIND_CODE(0x006b0300, nfs::car::DrawVehicle_Part::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b0300, nfs::car::DrawVehicle_Part::DestroyEntry);
NFS_BIND_CODE(0x006b4530, nfs::car::DrawVehicle_Part::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b4530, nfs::car::DrawVehicle_Part::DeleteEntry);
NFS_BIND_CODE(0x00696070, nfs::car::DrawVehicle_Part::DeleteFromTasks);
NFS_DIAGNOSTIC_CODE(0x00696070, nfs::car::DrawVehicle_Part::DeleteFromTasks);
NFS_BIND_CODE(0x00696080, nfs::car::DrawVehicle_Part::DeleteFromAttachments);
NFS_DIAGNOSTIC_CODE(0x00696080, nfs::car::DrawVehicle_Part::DeleteFromAttachments);
NFS_BIND_CODE(0x00696090, nfs::car::DrawVehicle_Part::DeleteFromModel);
NFS_DIAGNOSTIC_CODE(0x00696090, nfs::car::DrawVehicle_Part::DeleteFromModel);
NFS_BIND_CODE(0x006960a0, nfs::car::DrawVehicle_Part::DeleteFromEnrollment);
NFS_DIAGNOSTIC_CODE(0x006960a0, nfs::car::DrawVehicle_Part::DeleteFromEnrollment);
NFS_BIND_CODE(0x006960b0, nfs::car::DrawVehicle_Part::DeleteFromPartInterface);
NFS_DIAGNOSTIC_CODE(0x006960b0, nfs::car::DrawVehicle_Part::DeleteFromPartInterface);
NFS_BIND_CODE(0x006938d0, nfs::car::DrawVehicle_Part::ApplySimulationParametersEntry);
NFS_DIAGNOSTIC_CODE(0x006938d0, nfs::car::DrawVehicle_Part::ApplySimulationParametersEntry);
NFS_BIND_CODE(0x006936e0, nfs::car::DrawVehicle_Part::AttributesEntry);
NFS_DIAGNOSTIC_CODE(0x006936e0, nfs::car::DrawVehicle_Part::AttributesEntry);

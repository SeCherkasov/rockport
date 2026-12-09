#include "game/car/physics/vehicle_registries.h"
#include "game/car/original_data/objects.h"
#include "game/car/render/draw_vehicle_model_interface.h"
#include "game/memory/legacy/memory.h"
#include "game/car/parts/drawvehicle_part.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
void* GetCollection_66b670(unsigned);

namespace {
using EntryLookup = void* NFS_THISCALL(void*, void*, unsigned);
using FreePart = void(void*, unsigned);

struct __attribute__((may_alias)) PartSource {
    unsigned char unk_00[0x2c];
    void* volatile entries;
};
struct __attribute__((may_alias)) PartModelView {
    unsigned char unk_00[0x14];
    PartSource* volatile source;
};
static_assert(offsetof(PartSource, entries) == 0x2c);
static_assert(offsetof(PartModelView, source) == 0x14);

template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) :: "memory");
    return value;
}

struct PartCreation {
    DrawVehicle::ModelInterface* model;
    volatile unsigned* incoming;
    void* entry = nullptr;
    void* collection = nullptr;
    void* modelOwner = nullptr;
    unsigned first = 0;
    volatile int allocationCredit = -1;
    void* result = nullptr;
};
}

struct DrawVehiclePartCreationEntries {
    static bool HasCapacity() {
        const auto& parts = *reinterpret_cast<const volatile unsigned*>(
            ::nfs::car::kDrawVehiclePartCount.Address());
        if (parts > 0x78u) return false;
        const auto& population = *reinterpret_cast<const volatile unsigned*>(
            NFS_AT(worldModelRegistry, 0xcu));
        return population <= 0x8f8u;
    }

    // Publish the real outgoing collection-key word into original S8. The
    // receiver can observe or change that word while the lookup is running.
    __attribute__((naked))
    static void* LookupCollection(volatile unsigned*, unsigned) {
        asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                     ".cfi_offset 5, -8\n\t"
                     "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
                     "andl $-16, %%esp\n\t"
                     "subl $16, %%esp\n\t"
                     "movl 12(%%ebp), %%eax\n\t"
                     "movl %%eax, (%%esp)\n\t"
                     "movl 8(%%ebp), %%edx\n\t"
                     "movl %%esp, (%%edx)\n\t"
                     "call %c[lookup]\n\t"
                     "movl %%ebp, %%esp\n\t"
                     "popl %%ebp\n\t.cfi_restore 5\n\t"
                     ".cfi_def_cfa 4, 4\n\t"
                     "ret"
                     : : [lookup] "i"(&GetCollection_66b670) : "memory");
    }

    static bool ResolveDescription(PartCreation& creation) {
        auto* const view = reinterpret_cast<PartModelView*>(creation.model);
        PartSource* const source = Held(view->source);
        if (source == nullptr) return false;
        const unsigned key = Held(creation.incoming[1]);
        void* const entries = source->entries;
        creation.entry = Held(CodeAt<EntryLookup>(0x0066a6a0u)(
            entries, source, key));
        if (creation.entry == nullptr) return false;
        const unsigned collectionKey = Held(creation.incoming[2]);
        creation.collection = Held(LookupCollection(
            &creation.incoming[1], collectionKey));
        return creation.collection != nullptr;
    }

    static bool Allocate(PartCreation& creation) {
        void* const allocation = Held(::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem,
            sizeof(DrawVehicle_Part), nullptr));
        creation.incoming[1] = reinterpret_cast<unsigned>(allocation);
        // Native publishes original S8 before arming state0, including null.
        asm volatile("" ::: "memory");
        creation.allocationCredit = 0;
        asm volatile("" ::: "memory");
        return allocation != nullptr;
    }

    static void GatherConstruction(PartCreation& creation) {
        auto* const owner = reinterpret_cast<DrawVehicle*>(
            reinterpret_cast<unsigned>(creation.model) - 0x54u);
        creation.modelOwner = Held(owner->modelOwner);
        creation.first = Held(creation.incoming[0]);
    }

    // Keep the final constructor argument physically in its outgoing packet
    // across the world callback. Original S12 points to precisely that word.
    // The callback may also replace original S8, used as the constructor's ECX.
    __attribute__((naked))
    static void* Construct(PartCreation*) {
        asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                     ".cfi_offset 5, -8\n\t"
                     "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
                     "pushl %%esi\n\t.cfi_offset 6, -12\n\t"
                     "andl $-16, %%esp\n\t"
                     "subl $32, %%esp\n\t"
                     "movl 8(%%ebp), %%esi\n\t"
                     "movl %c[entry](%%esi), %%eax\n\t"
                     "movl %%eax, 8(%%esp)\n\t"
                     "movl %c[collection](%%esi), %%eax\n\t"
                     "movl %%eax, 12(%%esp)\n\t"
                     "movl %c[first](%%esi), %%eax\n\t"
                     "movl %%eax, 16(%%esp)\n\t"
                     "leal 16(%%esp), %%eax\n\t"
                     "movl %c[incoming](%%esi), %%edx\n\t"
                     "movl %%eax, 8(%%edx)\n\t"
                     "movl %c[owner](%%esi), %%ecx\n\t"
                     "movl (%%ecx), %%eax\n\t"
                     "call *0x70(%%eax)\n\t"
                     "movl %%eax, 4(%%esp)\n\t"
                     "movl %c[model](%%esi), %%edx\n\t"
                     "xorl %%ecx, %%ecx\n\t"
                     "cmpl $0x54, %%edx\n\t"
                     "cmovnel %%edx, %%ecx\n\t"
                     "movl %%ecx, (%%esp)\n\t"
                     "movl %c[incoming](%%esi), %%edx\n\t"
                     "movl 4(%%edx), %%ecx\n\t"
                     "call %c[construct]\n\t"
                     "addl $12, %%esp\n\t"
                     "leal -4(%%ebp), %%esp\n\t"
                     "popl %%esi\n\t.cfi_restore 6\n\t"
                     "popl %%ebp\n\t.cfi_restore 5\n\t"
                     ".cfi_def_cfa 4, 4\n\t"
                     "ret"
                     : : [model] "i"(offsetof(PartCreation, model)),
                       [incoming] "i"(offsetof(PartCreation, incoming)),
                       [entry] "i"(offsetof(PartCreation, entry)),
                       [collection] "i"(offsetof(PartCreation, collection)),
                       [owner] "i"(offsetof(PartCreation, modelOwner)),
                       [first] "i"(offsetof(PartCreation, first)),
                       [construct] "i"(&DrawVehicle_Part::ConstructEntry)
                     : "memory");
    }

    static void Run(void* payload) {
        auto& creation = *static_cast<PartCreation*>(payload);
        if (!HasCapacity() || !ResolveDescription(creation)) return;
        if (Allocate(creation)) {
            GatherConstruction(creation);
            void* const built = Held(Construct(&creation));
            if (built != nullptr) {
                creation.result = reinterpret_cast<void*>(
                    reinterpret_cast<unsigned>(built) + 0x34u);
            }
        }
        // RuntimeCleanup also calls us on normal return; native only frees
        // state0 during exceptional unwind, never on a normal null result.
        asm volatile("" ::: "memory");
        creation.allocationCredit = -1;
    }

    static void Unwind(void* payload) {
        auto& creation = *static_cast<PartCreation*>(payload);
        if (creation.allocationCredit != 0) return;
        creation.allocationCredit = -1;
        asm volatile("" ::: "memory");
        // FunctionInfo8E0560/row8E0558/action87D0C0 reads original S8 fresh.
        void* const allocation = reinterpret_cast<void*>(creation.incoming[1]);
        CodeAt<FreePart>(0x004028c0u)(allocation, sizeof(DrawVehicle_Part));
    }

    __attribute__((used, noipa, force_align_arg_pointer))
    static void* Enter(DrawVehicle::ModelInterface* model,
                       volatile unsigned* incoming) {
        PartCreation creation{Held(model), incoming};
        platform::RunWithRuntimeCleanup(&Run, &Unwind, &creation);
        return creation.result;
    }
};

// All three original words participate in the native protocol: S4 is read
// late, while S8 and S12 become published pointers. Do not copy these homes.
__attribute__((naked)) void* NFS_THISCALL DrawVehicle::ModelInterface::SpawnPart(
    ModelInterface*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[enter]\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $12"
                 : : [enter] "i"(&DrawVehiclePartCreationEntries::Enter) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b0500, nfs::car::DrawVehicle::ModelInterface::SpawnPart);
NFS_DIAGNOSTIC_CODE(0x006b0500, nfs::car::DrawVehicle::ModelInterface::SpawnPart);

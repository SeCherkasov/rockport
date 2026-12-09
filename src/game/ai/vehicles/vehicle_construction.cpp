#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/memory/pools/fast_memory.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/sim/tasks/simtask.h"
#include "game/ai/targets/target.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/ai/avoidance/avoidable.h"
#include "game/car/legacy/vehiclefactory.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void Credit(volatile int& stage, int value) {
    stage = value;
    asm volatile("" : : : "memory");
}
world::WRoadNav* NavigationAt(void* storage, unsigned offset) {
    return reinterpret_cast<world::WRoadNav*>(static_cast<unsigned char*>(storage) + offset);
}
void RegisterVehicleInterface(void* vehicle, void* list) {
    // The registration's two arguments exist before its table/list publication.
    asm volatile(
        "leal 0x4c(%%esi), %%eax\n\tpushl %%eax\n\t"
        "pushl $" NFS_ASM_CODE(4208384) "\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4" ", (%%eax)\n\tmovl %%edi, 4(%%eax)\n\t"
        "movl %%edi, %%ecx\n\tcall " NFS_ASM_CODE(6125872) "\n\t"
        "movl $" NFS_ASM_AT(rdata_0089098C, +0x0, 0x0089098c) "+4" ", 0x4c(%%esi)"
        : : "S"(vehicle), "D"(list) : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void InitializeVehicleClocks(void* vehicle, unsigned* zero) {
    // Three ST returns, three DWORD stores. On the third, X is published while
    // the subtraction is still wide; Y and Z follow the timer store.
    asm volatile(
        "call " NFS_ASM_CODE(7245280) "\n\tfsubs " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\tfstps 0x10c(%%esi)\n\t"
        "call " NFS_ASM_CODE(7245280) "\n\tfsubs " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\tfstps 0x110(%%esi)\n\t"
        "call " NFS_ASM_CODE(7245280) "\n\tfsubs " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\t"
        "movl $0, (%%edi)\n\tmovl (%%edi), %%edx\n\tmovl %%edx, 0x118(%%esi)\n\t"
        "fstps 0x114(%%esi)\n\tmovl $0, 4(%%edi)\n\tmovl 4(%%edi), %%eax\n\t"
        "movl %%eax, 0x11c(%%esi)\n\tmovl $0, 8(%%edi)\n\tmovl 8(%%edi), %%edx\n\t"
        "movl %%edx, 0x120(%%esi)"
        : : "S"(vehicle), "D"(zero) : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void* AllocateAttributeView(void* vehicle, void* info) {
    void* allocation;
    // Table and accounting arguments stay pending until the allocator and its
    // table have been read. The final three table stores straddle those pushes.
    asm volatile(
        "leal 0x710(%%esi), %%edx\n\txorl %%ecx, %%ecx\n\t"
        "movl %%ecx, (%%edx)\n\tmovl %%ecx, 4(%%edx)\n\tmovl %%ecx, 8(%%edx)\n\t"
        "movl %%ecx, 12(%%edx)\n\tmovl %%ecx, 16(%%edx)\n\t"
        "movl %%ecx, 20(%%edx)\n\tmovl %%ecx, 24(%%edx)\n\t"
        "pushl $10\n\tpushl %%edx\n\tmovl %%ecx, 28(%%edx)\n\tmovl %%ecx, 32(%%edx)\n\t"
        "leal 0x738(%%esi), %%eax\n\tpushl %%eax\n\tpushl %%edi\n\tmovl %%ecx, 36(%%edx)\n\t"
        "call " NFS_ASM_CODE(6764560) "\n\tpushl $1\n\tpushl $0x14\n\t"
        "call %P[account]\n\tmovl " NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) ", %%ecx\n\t"
        "movl (%%ecx), %%eax\n\taddl $24, %%esp\n\tpushl $0\n\tpushl $0x14\n\tcall *(%%eax)"
        : "=a"(allocation) : "S"(vehicle), "D"(info),
          [account] "i" (&::nfs::memory::AttributeAllocation::AdjustAccountedBytes)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return allocation;
}
void* AllocateFirstNavigation(void* vehicle, void* bound, volatile int* stage) {
    void* allocation = bound;
    asm volatile(
        "pushl $0\n\tpushl $0x2e8\n\tmovl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ", %%ecx\n\t"
        "movl $4, (%%edi)\n\tmovl %%eax, 0xe8(%%esi)\n\tcall " NFS_ASM_CODE(6105552)
        : "+a"(allocation) : "S"(vehicle), "D"(stage)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return allocation;
}
void* AllocateVehicleTarget(void* vehicle, volatile unsigned* arguments) {
    void* allocation;
    asm volatile(
        "movl 0x70(%%esi), %%eax\n\tmovb (%%edi), %%dl\n\tpushl $0\n\tpushl $0x40\n\t"
        "movl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ", %%ecx\n\tmovb %%dl, 0x54(%%eax)\n\t"
        "call " NFS_ASM_CODE(6105552)
        : "=a"(allocation) : "S"(vehicle), "D"(arguments)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return allocation;
}
void* AllocateSecondNavigation(void* vehicle, void* target) {
    void* allocation = target;
    asm volatile(
        "pushl $0\n\tpushl $0x2e8\n\tmovl $" NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) ", %%ecx\n\t"
        "movl %%eax, 0xa0(%%esi)\n\tcall " NFS_ASM_CODE(6105552)
        : "+a"(allocation) : "S"(vehicle)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return allocation;
}
}
struct AIVehicle::Construction {
    AIVehicle* object;
    volatile unsigned* arguments;
    volatile int stage;
    unsigned cookieWord; // Native initializes only the low byte before forwarding this DWORD.
    unsigned zero[3];
};
void AIVehicle::ReleaseConstructionPart(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    const int stage = operation.stage;
    Credit(operation.stage, stage >= 5 ? 4 : stage - 1);
    void* const self = operation.object;
    if (stage >= 5) {
        using Free = void(void*, unsigned);
        // Unwind actions868E2A/39/4B reread the actual incoming params cell.
        void* const block = reinterpret_cast<void*>(operation.arguments[0]);
        if (stage == 5) CodeAt<Free>(0x402b80)(block, 0x14);
        else ::nfs::memory::FastMem::ReleaseBlock(block, 0x2e8);
    } else if (stage == 4) NavigationAt(self, 0x428)->Destroy();
    else if (stage == 3) NavigationAt(self, 0x140)->Destroy();
    else if (stage == 2) reinterpret_cast<Avoidable*>(static_cast<unsigned char*>(self) + 0x54)->Destroy();
    else {
        using Destroy = void NFS_THISCALL(void*);
        if (stage == 1) CodeAt<Destroy>(0x403710)(driver::VehicleAI(self));
        else CodeAt<Destroy>(0x414cc0)(self);
    }
}
void AIVehicle::UnwindConstruction(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionPart, UnwindConstruction, payload);
}
void AIVehicle::RegisterVehicleInterfaces(Construction& operation) {
    using Base = void NFS_THISCALL(void*, void*, int);
    void* const params = reinterpret_cast<void*>(operation.arguments[0]);
    CodeAt<Base>(0x677480)(this, params, 0);
    void* const owner = driver::Cell<void* volatile>(params, 4);
    Credit(operation.stage, 0);
    void* const list = owner == nullptr ? nullptr : static_cast<unsigned char*>(owner) + 0x10;
    RegisterVehicleInterface(this, list);
    void* const avoidableOwner = driver::Cell<void* volatile>(this, 0x34);
    Credit(operation.stage, 1);
    reinterpret_cast<Avoidable*>(reinterpret_cast<unsigned char*>(this) + 0x54)->Initialize(avoidableOwner);
}
void AIVehicle::InitializeVehicleTuning(Construction& operation) {
    driver::Cell<volatile unsigned>(this, 0) = NFS_AT(rdata_00891990, 0xf0);
    driver::Cell<volatile unsigned>(this, 8) = NFS_AT(rdata_00891990, 0xe8);
    driver::Cell<volatile unsigned>(this, 0x4c) = NFS_AT(rdata_00891990, 0x10);
    driver::Cell<volatile unsigned>(this, 0x54) = NFS_AT(rdata_00891990, 8);
    driver::Cell<volatile unsigned>(this, 0x84) = 0;
    driver::Cell<volatile unsigned>(this, 0xac) = 0;
    driver::Cell<volatile unsigned>(this, 0xb8) = 0;
    driver::Cell<volatile unsigned>(this, 0xbc) = 0;
    driver::Cell<volatile unsigned>(this, 0xc0) = 0;
    driver::Cell<volatile unsigned>(this, 0xc4) = Global<volatile unsigned>(NFS_AT(sharedNullGameKey));
    driver::Cell<volatile unsigned>(this, 0xc8) = 0x41a00000;
    driver::Cell<volatile unsigned>(this, 0xcc) = 0;
    driver::Cell<volatile unsigned>(this, 0xec) = 0;
    driver::Cell<volatile unsigned>(this, 0xf0) = 0;
    driver::Cell<volatile unsigned>(this, 0xf4) = 0x40b33333;
    driver::Cell<volatile unsigned>(this, 0xf8) = 0x40400000;
    Credit(operation.stage, 2);
    driver::Cell<volatile unsigned>(this, 0xfc) = 0;
    driver::Cell<volatile unsigned>(this, 0x100) = 0;
    driver::Cell<volatile unsigned>(this, 0x104) = 0x40b33333;
    driver::Cell<volatile unsigned>(this, 0x108) = 0x40400000;
    InitializeVehicleClocks(this, operation.zero);
    driver::Cell<volatile unsigned short>(this, 0x13c) = 0xffff;
    NavigationAt(this, 0x140)->Initialize();
    Credit(operation.stage, 3);
    NavigationAt(this, 0x428)->Initialize();
}
void AIVehicle::InitializeVehicleResources(Construction& operation) {
    using Find = void* NFS_THISCALL(void*, unsigned);
    void* const owner = driver::Cell<void* volatile>(this, 0x34);
    driver::Cell<volatile unsigned>(this, 0x738) = 0;
    driver::Cell<volatile unsigned>(this, 0x44) = 0;
    void* const registry = driver::Cell<void* volatile>(owner, 4);
    Credit(operation.stage, 4);
    field_d0 = Named<Find>(&stl::SortedFindValue8)(registry, CodeAddress(0x4039c0));
    void* const vehicle = driver::Cell<void* volatile>(this, 0x48);
    void* const info = driver::TableOf<driver::ConstructionVehicleTable>(vehicle).attributes(vehicle);
    void* const view = AllocateAttributeView(this, info);
    operation.arguments[0] = reinterpret_cast<unsigned>(view);
    Credit(operation.stage, 5);
    void* bound = nullptr;
    if (view != nullptr) {
        using Default = void*(unsigned);
        using Bind = void* NFS_THISCALL(void*, void*, int, int);
        void* data = ::nfs::attrib::GetValuePtr(info, 0x22515733, 0);
        if (data == nullptr) data = Named<Default>(&attrib::DefaultValuePtr)(0xc);
        bound = CodeAt<Bind>(0x402bb0)(view, data, 0, 0);
    }
    void* const allocation = AllocateFirstNavigation(this, bound, &operation.stage);
    operation.arguments[0] = reinterpret_cast<unsigned>(allocation);
    Credit(operation.stage, 6);
    world::WRoadNav* nav = nullptr;
    if (allocation != nullptr) nav = NavigationAt(allocation, 0)->Initialize();
    // Native holds owner before publishing nav and arming the next callback.
    void* const heldOwner = driver::Cell<void* volatile>(this, 0x34);
    driver::Cell<void* volatile>(this, 0x70) = nav;
    driver::Cell<volatile unsigned char>(this, 0x80) = 0;
    const volatile auto& callbacks = driver::TableOf<driver::RouteOwnerTable>(heldOwner);
    asm volatile("" : : "r"(&callbacks) : "memory");
    Credit(operation.stage, 4);
    void* const body = callbacks.body(heldOwner);
    const unsigned* const position = reinterpret_cast<const unsigned*>(
        driver::TableOf<driver::RouteBodyTable>(body).position(body));
    for (unsigned axis = 0; axis < 3; ++axis) {
        const unsigned word = static_cast<const volatile unsigned*>(position)[axis];
        driver::Cell<volatile unsigned>(this, 0x88 + axis * 4) = word;
    }
}
void AIVehicle::ConfigureVehicleNavigation(Construction& operation) {
    void* const vehicle = driver::Cell<void* volatile>(this, 0x48);
    const volatile auto& kindCallbacks = driver::TableOf<driver::ConstructionVehicleTable>(vehicle);
    asm volatile("" : : "r"(&kindCallbacks) : "memory");
    *reinterpret_cast<volatile unsigned char*>(&operation.cookieWord) = 0;
    *reinterpret_cast<volatile unsigned char*>(operation.arguments) = 0;
    unsigned path = 1;
    const unsigned* const kind = kindCallbacks.kind(vehicle);
    if (*static_cast<const volatile unsigned*>(kind) == static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind())) path = 5;
    else {
        void* const current = driver::Cell<void* volatile>(this, 0x48);
        const unsigned mode = driver::TableOf<driver::ConstructionVehicleTable>(current).mode(current);
        switch (mode) {
        case 0: case 6:
            path = 4;
            *reinterpret_cast<volatile unsigned char*>(operation.arguments) = 1;
            *reinterpret_cast<volatile unsigned char*>(&operation.cookieWord) = 1;
            break;
        case 1:
            *reinterpret_cast<volatile unsigned char*>(&operation.cookieWord) = 1;
            break;
        case 2:
            path = 0;
            *reinterpret_cast<volatile unsigned char*>(operation.arguments) = 0;
            *reinterpret_cast<volatile unsigned char*>(&operation.cookieWord) = 1;
            break;
        case 3:
            path = 2;
            *reinterpret_cast<volatile unsigned char*>(operation.arguments) = 1;
            *reinterpret_cast<volatile unsigned char*>(&operation.cookieWord) = 1;
            break;
        default: break;
        }
    }
    using Vehicle = void NFS_THISCALL(void*, void*);
    CodeAt<Vehicle>(0x76f480)(driver::Cell<void* volatile>(this, 0x70), this);
    world::WRoadNav::SetPathPolicy(
        static_cast<world::WRoadNav*>(driver::Cell<void* volatile>(this, 0x70)), path);
    // MOV/PUSH transports the partially initialized DWORD, never a bool value.
    asm volatile("movl (%%edi), %%eax\n\tpushl %%eax\n\tmovl 0x70(%%esi), %%ecx\n\t"
                 "call " NFS_ASM_CODE(7791312)
                 : : "S"(this), "D"(&operation.cookieWord)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    void* const targetStorage = AllocateVehicleTarget(this, operation.arguments);
    void* target = nullptr;
    if (targetStorage != nullptr) {
        target = AITarget::Initialize(
            static_cast<AITarget*>(targetStorage), driver::Cell<void* volatile>(this, 0x34));
    }
    void* const allocation = AllocateSecondNavigation(this, target);
    operation.arguments[0] = reinterpret_cast<unsigned>(allocation);
    Credit(operation.stage, 7);
    world::WRoadNav* nav = nullptr;
    if (allocation != nullptr) nav = NavigationAt(allocation, 0)->Initialize();
    Credit(operation.stage, 4);
    driver::Cell<void* volatile>(this, 0xe4) = nav;
    ResetRuntimeState();
}
void AIVehicle::RegisterVehicleTask(volatile unsigned* arguments) {
    // Hash's argument is still pending while first/amount are read. Its result
    // replaces actual params; AddTask borrows that same cell as its key.
    asm volatile(
        "pushl $" NFS_ASM_AT(rdata_00892BB8, +0x0, 0x00892bb8) "\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
        "movl 8(%%edi), %%ecx\n\tmovl 4(%%edi), %%edx\n\taddl $4, %%esp\n\t"
        "movl %%eax, (%%edi)\n\tmovl 12(%%edi), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "pushl %%edx\n\tpushl %%edi\n\tmovl %%esi, %%ecx\n\tcall " NFS_ASM_CODE(7268784) "\n\t"
        "pushl $" NFS_ASM_AT(rdata_00892BAC, +0x0, 0x00892bac) "\n\tpushl %%eax\n\tmovl %%eax, 0xac(%%esi)\n\t"
        "call %P[label]\n\tmovl 0x48(%%esi), %%ecx\n\tmovl (%%ecx), %%edx\n\t"
        "addl $8, %%esp\n\tcall *0x58(%%edx)"
        : : "S"(this), "D"(arguments), [label] "i"(&sim::SimTask::IgnoreDebugLabel)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
void AIVehicle::BuildVehicle(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    AIVehicle& vehicle = *operation.object;
    vehicle.RegisterVehicleInterfaces(operation);
    vehicle.InitializeVehicleTuning(operation);
    vehicle.InitializeVehicleResources(operation);
    vehicle.ConfigureVehicleNavigation(operation);
    vehicle.RegisterVehicleTask(operation.arguments);
    Credit(operation.stage, -1);
}
void* AIVehicle::Initialize(volatile unsigned* arguments) {
    Construction operation;
    operation.object = this;
    operation.arguments = arguments;
    operation.stage = -1;
    platform::RunWithRuntimeCleanup(BuildVehicle, UnwindConstruction, &operation);
    return this;
}
// The copied factory unwind map still relocates this dormant frame action.
// Live factory construction uses the RuntimeCleanup credit below.
__attribute__((naked)) void ReleaseFactoryAllocation_869210() {
    asm volatile("pushl $0x73c\n\tmovl -0x10(%%ebp), %%eax\n\tpushl %%eax\n\t"
                 "call " NFS_ASM_CODE(4215504) "\n\taddl $8, %%esp\n\tret"
                 : : : "eax", "ecx", "edx", "cc", "memory");
}
struct VehicleConstructionEntry {
    struct Factory {
        const volatile unsigned* owner;
        void* volatile allocation;
        void* volatile result;
        volatile bool armed;
    };
    __attribute__((noipa)) static void* Construct(AIVehicle* vehicle, volatile unsigned* arguments) {
        return vehicle->Initialize(arguments);
    }
    static void ReleaseFactory(void* payload) {
        auto& factory = *static_cast<Factory*>(payload);
        if (!factory.armed) return;
        factory.armed = false;
        using Free = void(void*, unsigned);
        ::nfs::memory::FastMem::ReleaseBlock(factory.allocation, 0x73c);
    }
    static void BuildFactory(void* payload) {
        auto& factory = *static_cast<Factory*>(payload);
        void* const allocation = memory::FastMem::Global().Allocate(0x73c, nullptr);
        factory.allocation = allocation;
        factory.armed = true;
        asm volatile("" : : : "memory");
        void* result = nullptr;
        if (allocation != nullptr) {
            const unsigned owner = *factory.owner;
            // Calling the physical front gives construction its own writable
            // params cell, independently of the factory's live owner argument.
            result = Construct_43a9a0(allocation, reinterpret_cast<void*>(owner), 0x3f800000, 0, 1);
        }
        factory.result = result;
        factory.armed = false;
    }
    __attribute__((noipa)) static void* Create(const volatile unsigned* owner) {
        Factory factory{owner, nullptr, nullptr, false};
        platform::RunWithRuntimeCleanup(BuildFactory, ReleaseFactory, &factory);
        return factory.result;
    }
};
__attribute__((naked)) void* NFS_THISCALL Construct_43a9a0(void*, void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $16" : : "i"(&VehicleConstructionEntry::Construct));
}
__attribute__((naked)) void* Construct_43cf40(unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %P0\n\t"
                 "leal 4(%%esp), %%esp\n\tret" : : "i"(&VehicleConstructionEntry::Create));
}
}
static_assert(__is_same(decltype(nfs::ai::Construct_43cf40), nfs::car::VehicleFactoryFn));
NFS_BIND_CODE(0x43a9a0, nfs::ai::Construct_43a9a0);
NFS_DIAGNOSTIC_CODE(0x43a9a0, nfs::ai::Construct_43a9a0);
NFS_BIND_CODE(0x43cf40, nfs::ai::Construct_43cf40);
NFS_DIAGNOSTIC_CODE(0x43cf40, nfs::ai::Construct_43cf40);

NFS_BIND_CODE(0x869210, nfs::ai::ReleaseFactoryAllocation_869210);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIVehicleFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIVehicle::Delete(static_cast<AIVehicle*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00431ec0, nfs::ai::DeleteAIVehicleFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00431ec0, nfs::ai::DeleteAIVehicleFromInterface<0x08u>);
NFS_BIND_CODE(0x00431ed0, nfs::ai::DeleteAIVehicleFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00431ed0, nfs::ai::DeleteAIVehicleFromInterface<0x4cu>);
NFS_BIND_CODE(0x00431ee0, nfs::ai::DeleteAIVehicleFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00431ee0, nfs::ai::DeleteAIVehicleFromInterface<0x54u>);

#include "game/sim/interface_index_storage.h"
#include "game/ai/actions/activity_names.h"
#include "game/ai/pursuit/cop_manager_enforcement.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai { void NFS_THISCALL Aquire_423860(void*, void*); }
namespace nfs::ai::cop {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Table> const volatile Table& HeatTable(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
struct __attribute__((may_alias)) PursuitLink {
    PursuitLink* volatile next;
    PursuitLink* volatile previous;
    void* volatile pursuit;
};
static_assert(offsetof(PursuitLink, pursuit) == 8);
using CommandFlag = unsigned char NFS_THISCALL(void*);
struct HeatCommandTable { void* unk_0[8]; CommandFlag* blocked; };
static_assert(offsetof(HeatCommandTable, blocked) == 0x20);

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool RaiseHeat(void* perpetrator, HeatLevelArguments& arguments) {
    struct Scratch { volatile float kept; volatile unsigned anchor; } frame;
    frame.anchor = 0;
    unsigned changed;
    // 42EC77..42ECBE: overwrite the actual incoming integer with F32 before
    // the first callback. Each FCOMP reads that cell after the callback.
    // The second result is FST (not FSTP), so comparison retains ST0 width.
    asm volatile("lea %[anchor],%%eax\n\tfildl (%%ebx)\n\tmovl (%%esi),%%eax\n\t"
        "movl %%esi,%%ecx\n\tfstps (%%ebx)\n\tcall *4(%%eax)\n\t"
        "fcomps (%%ebx)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 3f\n\t"
        "movl (%%ebx),%%ecx\n\tmovl (%%esi),%%edx\n\tmovl %%ecx,(%%ebx)\n\t"
        "movl %%esi,%%ecx\n\tcall *4(%%edx)\n\tfsts (%%edi)\n\tfcomps (%%ebx)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tleal (%%ebx),%%eax\n\tjnp 1f\n\t"
        "leal (%%edi),%%eax\n\t1: movl (%%eax),%%eax\n\tmovl (%%esi),%%edx\n\t"
        "pushl %%eax\n\tmovl %%esi,%%ecx\n\tcall *8(%%edx)\n\tmovl $1,%%eax\n\t"
        "jmp 4f\n\t3: xorl %%eax,%%eax\n\t4:"
        : "=&a"(changed)
        : "b"(&arguments), "S"(perpetrator), "D"(&frame), [anchor] "m"(frame.anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return changed != 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned HashAndReadFactories(Factory*& factories) {
    const volatile unsigned anchor = 0;
    unsigned key;
    void* first;
    // HashString's existing entry has no public C++ namespace symbol.
    // Read the list while the name argument is still physically pending.
    asm volatile("lea %[anchor],%%eax\n\tpushl %[name]\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\tmovl %[factories],%%edi\n\taddl $4,%%esp"
        : "=&a"(key), "=&D"(first)
        : [anchor] "m"(anchor), [name] "i"(NFS_AT(aiPursuitActivityName)),
          [factories] "m"(NFS_OBJ(bss_0092C668))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    factories = static_cast<Factory*>(first);
    return key;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* CreatePursuit(Factory& factory) {
    const volatile unsigned anchor = 0;
    void* created;
    // Reserve four words; native initializes only three. The create target
    // is read from the held factory after those three publications.
    asm volatile("lea %[anchor],%%eax\n\tsubl $16,%%esp\n\tmovl %%esp,%%eax\n\t"
        "movl $0,(%%eax)\n\tmovl $0,4(%%eax)\n\tmovl $0,8(%%eax)\n\t"
        "call *4(%%esi)\n\taddl $16,%%esp"
        : "=&a"(created)
        : "S"(&factory), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return created;
}
template<unsigned Slot>
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AdoptPursuit(void* receiver, void* pursuit) {
    const volatile unsigned anchor = 0;
    // The table is held before PUSH, but the target slot is read after it.
    asm volatile("lea %[anchor],%%eax\n\tmovl (%%esi),%%edx\n\tpushl %%edi\n\t"
        "movl %%esi,%%ecx\n\tcall *%c[slot](%%edx)"
        : : "S"(receiver), "D"(pursuit), [anchor] "m"(anchor), [slot] "i"(Slot)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AcquirePlayer(void* pursuit, void* playerVehicle) {
    const volatile unsigned anchor = 0;
    // 42ED69..42ED78: the captured vehicle word is already pending while
    // target() runs; Aquire_423860 consumes that same word with RET4.
    asm volatile("lea %[anchor],%%eax\n\tmovl (%%esi),%%edx\n\tpushl %%edi\n\t"
        "movl %%esi,%%ecx\n\tcall *8(%%edx)\n\tmovl %%eax,%%ecx\n\tcall %P[acquire]"
        : : "S"(pursuit), "D"(playerVehicle), [anchor] "m"(anchor),
          [acquire] "i"(&Aquire_423860)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

void HeatLevelCommand::FindExistingPursuit() {
    const volatile AICopManager& view = manager;
    auto* const initialHead = static_cast<PursuitLink*>(view.field_128);
    PursuitLink* node = initialHead->next;
    if (node == initialHead) return;
    do {
        void* const pursuit = node->pursuit;
        void* const target = HeatTable<PursuitTable>(pursuit).target(pursuit);
        void* const tracked = static_cast<const volatile SubjectView*>(target)->vehicle;
        if (HeatTable<ObjectTable>(player).object(player) == tracked) {
            matchedPursuit = pursuit;
            foundPursuit = true;
            return;
        }
        node = node->next;
    } while (node != view.field_128);
}
void HeatLevelCommand::RaisePlayerHeat() {
    void* const object = HeatTable<ObjectTable>(player).object(player);
    void* const perpetrator = stl::SortedFindValue8(Registry(object), CodeAddress(0x004037e0u));
    if (perpetrator != nullptr && RaiseHeat(perpetrator, arguments) && matchedPursuit != nullptr)
        HeatTable<PursuitTable>(matchedPursuit).heatChanged(matchedPursuit);
}
void* HeatLevelCommand::CreateAndAttachPursuit() {
    Factory* factory;
    const unsigned wanted = HashAndReadFactories(factory);
    void* made = nullptr;
    while (factory != nullptr) {
        const volatile Factory& view = *factory;
        if (view.key == wanted) { made = CreatePursuit(*factory); break; }
        factory = view.next;
    }
    // Native reads through a missing factory; do not add a failure policy.
    made = Opaque(made);
    void* const pursuit = stl::SortedFindValue8(Registry(made), CodeAddress(0x004038c0u));
    AdoptPursuit<8>(&manager.field_2c, pursuit);
    void* const vehicle = HeatTable<ObjectTable>(player).object(player);
    void* const sink = stl::SortedFindValue8(Registry(vehicle), CodeAddress(0x00402820u));
    if (sink != nullptr) AdoptPursuit<4>(sink, pursuit);
    // Both the newly made registry and its pursuit are looked up again.
    return stl::SortedFindValue8(Registry(made), CodeAddress(0x004038c0u));
}
void HeatLevelCommand::BindPlayerAndSpawn(void* pursuit) {
    if (pursuit == nullptr) return;
    void* const vehicle = HeatTable<ObjectTable>(player).object(player);
    AcquirePlayer(pursuit, vehicle);
    manager.SpawnPursuitVehicle(pursuit);
}
void HeatLevelCommand::Run() {
    // The first player's list is dereferenced without consulting its count.
    void** const players = Global<void** volatile>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    player = *static_cast<void* const volatile*>(players);
    if (player == nullptr) return;
    FindExistingPursuit();
    RaisePlayerHeat();
    if (foundPursuit) {
        void* const command = &manager.field_54;
        if (HeatTable<HeatCommandTable>(command).blocked(command) == 0)
            manager.SpawnPursuitVehicle(matchedPursuit);
        return;
    }
    BindPlayerAndSpawn(CreateAndAttachPursuit());
}
}  // namespace nfs::ai::cop

namespace nfs::ai {
void AICopManager::PursueAtHeatLevel(int level) {
    cop::HeatLevelArguments arguments{static_cast<unsigned>(level)};
    PursueAtHeatLevelArgument(arguments);
}
void AICopManager::PursueAtHeatLevelArgument(cop::HeatLevelArguments& arguments) {
    cop::HeatLevelCommand(*this, arguments).Run();
}
struct CopHeatEntry {
    __attribute__((noipa)) static void Run(AICopManager* manager, cop::HeatLevelArguments* arguments) {
        manager->PursueAtHeatLevelArgument(*arguments);
    }
};
__attribute__((naked, noipa)) void NFS_THISCALL PursueAtHeatLevel_42ebf0(void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $0x54,%%ecx\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&CopHeatEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042ebf0, nfs::ai::PursueAtHeatLevel_42ebf0);
NFS_DIAGNOSTIC_CODE(0x0042ebf0, nfs::ai::PursueAtHeatLevel_42ebf0);

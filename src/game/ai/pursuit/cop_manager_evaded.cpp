#include "game/message/names/shared_message_keys.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "game/ai/pursuit/cop_manager_evaded.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio { bool NFS_THISCALL IsMusicActive_701070(void*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::message {
unsigned* MPerpEscaped__GetKind(unsigned*);
void* NFS_THISCALL Construct_641fe0(void*, unsigned);
void* NFS_THISCALL MControlPathfinder_MControlPathfinder(
    void*, unsigned char, unsigned, unsigned, unsigned);
}
namespace nfs::sweep06 { void* NFS_THISCALL UCrc32_UCrc32(void*, const char*); }
namespace nfs::sweep08 { void AdjustStableImpound_EvadePursuit(int); }
namespace nfs::ai {
namespace cop {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Table> const volatile Table& EvadedTableOf(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
// These predicates expose the native complete EAX; the owner tests AL only.
using Reply = unsigned NFS_THISCALL(void*);
struct EvadedPursuitTable {
    void* unk_0[2]; Object* owner;
    void* unk_c[32]; Reply* evaded;
    void* unk_90[41]; Reply* milestoneFlag;
};
struct EscapeSubjectTable {
    void* unk_0[8]; Object* holder;
    void* unk_24[4]; Object* sender;
};
struct EscapeHolderTable { void* unk_0[7]; Reply* state; };
struct EscapeOwner { unsigned char unk_0[0x1c]; void* subject; };
struct EvasionWorld { unsigned char unk_0[0x1960]; void* race; };
static_assert(offsetof(EvadedPursuitTable, owner) == 8);
static_assert(offsetof(EvadedPursuitTable, evaded) == 0x8c);
static_assert(offsetof(EvadedPursuitTable, milestoneFlag) == 0x134);
static_assert(offsetof(EscapeSubjectTable, holder) == 0x20);
static_assert(offsetof(EscapeSubjectTable, sender) == 0x34);
static_assert(offsetof(EscapeHolderTable, state) == 0x1c);
static_assert(offsetof(EscapeOwner, subject) == 0x1c);
static_assert(offsetof(EvasionWorld, race) == 0x1960);

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void TrackEvasionValues(EvadedArguments& arguments, void* pursuit) {
    const volatile unsigned frameAnchor = 0;
    [[maybe_unused]] void* heldManager;
    // 4110AB..4110E4: FILD uses the published original cell. The value word
    // is pending before the fresh manager load; elapsed keeps its x87 width
    // until the second outgoing word. The elapsed callback cannot replace
    // the manager captured immediately before it.
    asm volatile("lea %[frame],%%eax\n\tfildl (%%ebx)\n\tpushl %%ecx\n\t"
        "movl %[manager],%%ecx\n\tfstps (%%esp)\n\tpushl %[countName]\n\t"
        "call " NFS_ASM_CODE(6216224) "\n\t"
        "movl (%%esi),%%edx\n\tmovl %[manager],%%edi\n\t"
        "movl %%esi,%%ecx\n\tcall *24(%%edx)\n\tpushl %%ecx\n\t"
        "fstps (%%esp)\n\tpushl %[timeName]\n\tmovl %%edi,%%ecx\n\t"
        "call " NFS_ASM_CODE(6216224)
        : "=&D"(heldManager)
        : "b"(&arguments), "S"(pursuit), [frame] "m"(frameAnchor),
          [manager] "m"(::nfs::attrib::detail::currentGameplayManager),
          [countName] "i"(NFS_AT(rdata_00890FEC)),
          [timeName] "i"(NFS_AT(rdata_00890FD4))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
EvasionWorld* DropImpoundAndReadWorld() {
    const volatile unsigned frameAnchor = 0;
    EvasionWorld* world;
    // 4110F1..4110FD: the world load precedes removal of the impound word.
    asm volatile("lea %[frame],%%eax\n\tpushl $0\n\tcall %P[impound]\n\t"
        "movl %[world],%%eax\n\taddl $4,%%esp"
        : "=&a"(world)
        : [frame] "m"(frameAnchor), [world] "m"(Global<void*>(::nfs::race::PublishedRaceStatus::Address())),
          [impound] "i"(&sweep08::AdjustStableImpound_EvadePursuit)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return world;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DispatchEscaped(EvadedArguments& arguments, EscapedMessage& packet,
                     void* subject) {
    const volatile unsigned frameAnchor = 0;
    // 4111A5..4111F5: name remains physically pending through sender(), the
    // original-cell kind write and all five message publications. Dispatch
    // consumes that same name with RET4. EDI retains sender across GetKind.
    asm volatile("lea %[frame],%%eax\n\tpushl %%ecx\n\tmovl %%esp,%%eax\n\t"
        "movl $0x20d60dbf,(%%eax)\n\tmovl (%%edi),%%eax\n\t"
        "movl %%edi,%%ecx\n\tmovl %%esp,(%%ebx)\n\tcall *52(%%eax)\n\t"
        "pushl %%ebx\n\tmovl %%eax,%%edi\n\tcall %P[kind]\n\t"
        "movl (%%ebx),%%edx\n\taddl $4,%%esp\n\t"
        "movl %%edx,(%%esi)\n\tmovl $0,4(%%esi)\n\tmovl $20,8(%%esi)\n\t"
        "movl $0,12(%%esi)\n\tmovl %%edi,16(%%esi)\n\tmovl %%esi,%%ecx\n\t"
        "call " NFS_ASM_CODE(6638320)
        : "+D"(subject)
        : "b"(&arguments), "S"(&packet), [frame] "m"(frameAnchor),
          [kind] "i"(&message::MPerpEscaped__GetKind)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AdjustHeatAndFind(void* subject, unsigned state) {
    const volatile unsigned frameAnchor = 0;
    unsigned reply;
    // 411210..411226: hold state on the stack until the fresh registry load.
    asm volatile("lea %[frame],%%eax\n\tpushl %%edi\n\t"
        "call " NFS_ASM_CODE(5833056) "\n\t"
        "movl 4(%%esi),%%ecx\n\taddl $4,%%esp\n\tpushl $" NFS_ASM_CODE(4208608) "\n\t"
        "call " NFS_ASM_CODE(6117872)
        : "=&a"(reply)
        : "S"(subject), "D"(state), [frame] "m"(frameAnchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace

EvadedOutcome::EvadedOutcome(AICopManager& manager, EvadedArguments& arguments)
    : manager(manager), arguments(arguments),
      pursuit(reinterpret_cast<void*>(arguments.word)), milestone(nullptr),
      milestoneCredit(false) {}

void EvadedOutcome::RecordEvasion() {
    const unsigned count = manager.evadedPursuitCount + 1u;
    manager.evadedPursuitCount = count;
    arguments.word = count;
    TrackEvasionValues(arguments, pursuit);
    ::nfs::attrib::GameplayManager::Current()->NotifyPursuitEnded(1);
}

void EvadedOutcome::PublishPathfinderControl() {
    void* const sound = Global<void* volatile>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (sound == nullptr || !audio::IsMusicActive_701070(sound)) return;
    // The CRC provider receives the physical incoming word. Constructor and
    // delivery retain the original 32-byte frame buffer and late CRC read.
    using Crc = void* NFS_THISCALL(void*, const char*);
    Named<Crc>(&sweep06::UCrc32_UCrc32)(
        const_cast<unsigned*>(&arguments.word), reinterpret_cast<const char*>(
            NFS_AT(eventMessageKey)));
    void* const built = message::MControlPathfinder_MControlPathfinder(
        messages.control, 0, 0xe, 0, 0);
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(built) + 4) =
        arguments.word;
    frontend::Hermes_Message_Deliver(built);
}

void EvadedOutcome::ConstructMilestoneOperation(void* opaque) {
    auto& outcome = *static_cast<EvadedOutcome*>(opaque);
    outcome.milestone = memory::BumpAllocate(12);
    outcome.arguments.word = reinterpret_cast<unsigned>(outcome.milestone);
    // Native credit begins after allocation and physical-cell publication.
    outcome.milestoneCredit = true;
    if (outcome.milestone != nullptr) {
        const unsigned flag = EvadedTableOf<EvadedPursuitTable>(outcome.pursuit).
            milestoneFlag(outcome.pursuit);
        message::Construct_641fe0(outcome.milestone, static_cast<unsigned char>(flag));
    }
    outcome.milestoneCredit = false;
}
void EvadedOutcome::ReleaseMilestoneCredit(void* opaque) {
    auto& outcome = *static_cast<EvadedOutcome*>(opaque);
    if (!outcome.milestoneCredit) return;
    outcome.milestoneCredit = false;
    using ReleaseAllocation = void(void*, unsigned);
    // 867B00 reads the original argument word afresh, not held EDI.
    CodeAt<ReleaseAllocation>(0x00627420u)(
        reinterpret_cast<void*>(outcome.arguments.word), 12);
}
void EvadedOutcome::ConstructMilestone() {
    platform::RunWithRuntimeCleanup(&ConstructMilestoneOperation,
                                    &ReleaseMilestoneCredit, this);
}

unsigned EvadedOutcome::PublishSubjectEscape() {
    void* const owner = EvadedTableOf<EvadedPursuitTable>(pursuit).owner(pursuit);
    if (owner == nullptr) return 0;
    void* const subject = static_cast<const volatile EscapeOwner*>(owner)->subject;
    if (subject == nullptr) return reinterpret_cast<unsigned>(owner);
    DispatchEscaped(arguments, messages.escaped, subject);
    void* const holder = EvadedTableOf<EscapeSubjectTable>(subject).holder(subject);
    if (holder == nullptr) return 0;
    const unsigned state = EvadedTableOf<EscapeHolderTable>(holder).state(holder);
    if (state != 0 && state != 1) return state;
    return AdjustHeatAndFind(subject, state);
}
unsigned EvadedOutcome::Run() {
    const unsigned reply = EvadedTableOf<EvadedPursuitTable>(pursuit).evaded(pursuit);
    if (static_cast<unsigned char>(reply) != 0) {
        RecordEvasion();
        auto* const world = DropImpoundAndReadWorld();
        if (world != nullptr && static_cast<const volatile EvasionWorld*>(world)->race == nullptr) {
            PublishPathfinderControl();
            ConstructMilestone();
        }
    }
    return PublishSubjectEscape();
}
}  // namespace cop

unsigned AICopManager::ReportPursuitEvadedArgument(cop::EvadedArguments& arguments) {
    cop::EvadedOutcome outcome(*this, arguments);
    return outcome.Run();
}
struct CopEvadedEntry {
    __attribute__((noipa)) static unsigned Run(
        AICopManager* manager, cop::EvadedArguments* arguments) {
        return manager->ReportPursuitEvadedArgument(*arguments);
    }
};
__attribute__((naked, noipa))
void NFS_THISCALL PursuitIsEvaded_411070(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $0x54,%%ecx\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&CopEvadedEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00411070, nfs::ai::PursuitIsEvaded_411070);
NFS_DIAGNOSTIC_CODE(0x00411070, nfs::ai::PursuitIsEvaded_411070);

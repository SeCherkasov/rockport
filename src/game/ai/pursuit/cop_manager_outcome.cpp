#include "game/race/status/race_publication.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/sim/registered_interface.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { unsigned char NFS_THISCALL ReadFlag_5fc180(const void*); }
namespace nfs::frontend {
void* NFS_THISCALL cFrontendDatabase_GetPlayerCarStable(void*, int);
void NFS_THISCALL FECareerRecord_CommitPursuitCarData(void*, unsigned, unsigned, int);
}
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct OutcomeWorld { unsigned char unk_0[0x1968]; void* race; };
struct OutcomeSettings { unsigned char unk_0[0x10]; void* entries[2]; };
struct OutcomeRecord {
    unsigned unk_0; void* key; unsigned char unk_8[9]; unsigned char kind;
};
struct OutcomeSource { void* table; unsigned unk_4; unsigned messageValue; };
struct OutcomeSink { unsigned char unk_0[0x10]; unsigned messageValue; };
struct OutcomeOwnerTable {
    void* unk_0[7]; cop::Integer* mode; cop::Object* subject;
};
struct OutcomeSourceTable { void* unk_0[8]; cop::Object* owner; };
struct OutcomeAmountsTable {
    void* unk_0[16]; cop::Handle* second; cop::Handle* first; cop::Notify* finish;
};
struct OutcomeSubjectTable {
    void* unk_0[2]; cop::Object* subject; void* unk_c[26]; cop::Handle* runningWord;
};
struct OutcomeSelectedTable { void* unk_0; cop::Attach* apply; };
static_assert(offsetof(OutcomeOwnerTable, mode) == 0x1c);
static_assert(offsetof(OutcomeOwnerTable, subject) == 0x20);
static_assert(offsetof(OutcomeSourceTable, owner) == 0x20);
static_assert(offsetof(OutcomeAmountsTable, second) == 0x40);
static_assert(offsetof(OutcomeAmountsTable, first) == 0x44);
static_assert(offsetof(OutcomeAmountsTable, finish) == 0x48);
static_assert(offsetof(OutcomeSubjectTable, runningWord) == 0x74);
static_assert(offsetof(OutcomeSelectedTable, apply) == 4);
static_assert(offsetof(OutcomeRecord, kind) == 0x11);
static_assert(offsetof(OutcomeSource, messageValue) == 8);
static_assert(offsetof(OutcomeSink, messageValue) == 0x10);
}
struct AICopManager::PursuitOutcome {
    void* volatile* argument;
    void* source;
    void* owner;
    void* entry;
    void* keys;
    OutcomeRecord* record;
    void* sink;
    void* current;
    void* subject;
};

bool AICopManager::ResolvePursuitOutcome(PursuitOutcome& outcome) {
    auto* const world = static_cast<OutcomeWorld*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    if (world != nullptr && world->race != nullptr &&
        attrib::ReadFlag_5fc180(world->race) != 0) return false;
    // 411267: read the physical word after the optional busy callback.
    void* const subject = *outcome.argument;
    auto* const holder = static_cast<cop::SubjectView*>(
        cop::TableOf<OutcomeSubjectTable>(subject).subject(subject));
    if (holder == nullptr || holder->vehicle == nullptr) return false;
    outcome.source = holder->vehicle;
    outcome.owner = cop::TableOf<OutcomeSourceTable>(outcome.source).owner(outcome.source);
    if (outcome.owner == nullptr) return false;
    const int mode = cop::TableOf<OutcomeOwnerTable>(outcome.owner).mode(outcome.owner);
    if (mode != 0 && mode != 1) return false;
    auto* const settings = static_cast<OutcomeSettings*>(NFS_OBJ(bss_0091CF90, .field_00));
    outcome.entry = settings->entries[mode];
    unsigned entryMember;
    // Native tests the wrapping LEA result, not the entry pointer.
    asm volatile("leal 168(%1), %0" : "=r"(entryMember)
                 : "r"(outcome.entry) : "memory");
    if (entryMember == 0) return false;
    outcome.keys = frontend::cFrontendDatabase_GetPlayerCarStable(settings, mode);
    if (outcome.keys == nullptr) return false;
    using FindRecord = void* NFS_THISCALL(void*, void*);
    outcome.record = static_cast<OutcomeRecord*>(CodeAt<FindRecord>(0x0056ecf0u)(
        outcome.keys, *reinterpret_cast<void**>(entryMember)));
    if (outcome.record == nullptr) return false;
    using FindSink = void* NFS_THISCALL(void*, unsigned);
    outcome.sink = CodeAt<FindSink>(0x0056f120u)(outcome.keys, outcome.record->kind);
    if (outcome.sink == nullptr) return false;
    asm volatile("" : "=m"(outcome.current));
    return reinterpret_cast<sim::RegisteredInterface*>(outcome.source)->FindAndPublish(
            sim::RegisteredInterface::Kind::Perpetrator, &outcome.current) != 0;
}

void AICopManager::RecordPursuitOutcome(PursuitOutcome& outcome) {
    void* const current = outcome.current;
    unsigned amount = cop::TableOf<OutcomeAmountsTable>(current).first(current);
    amount += cop::TableOf<OutcomeAmountsTable>(current).second(current);
    cop::TableOf<OutcomeAmountsTable>(current).finish(current);
    const int elapsed = race::InfractionTracker::Current()->CountKinds();
    // 411345: reload the physical cell, then retain this subject thereafter.
    outcome.subject = *outcome.argument;
    using Record = void NFS_THISCALL(void*, void*, void*, unsigned, int);
    CodeAt<Record>(0x0058fd00u)(outcome.entry, outcome.subject,
                              outcome.record->key, amount, elapsed);
    const unsigned kinds = race::InfractionTracker::Current()->OccurredKinds();
    unsigned running = cop::TableOf<OutcomeSubjectTable>(outcome.subject).runningWord(
        outcome.subject);
    // 411368..411370 changes AL only and pushes the entire original EAX.
    asm volatile("negb %%al\n\tsbbb %%al,%%al\n\tincb %%al"
                 : "+a"(running) : : "cc");
    frontend::FECareerRecord_CommitPursuitCarData(
        outcome.sink, kinds, amount, static_cast<int>(running));
}

void AICopManager::NotifyPursuitOutcome(PursuitOutcome& outcome) {
    void* volatile& subjectWord = *outcome.argument;
    unsigned char selected;
    // The out pointer is pushed before owner.subject(); Fetch consumes it.
    asm volatile("movl (%[owner]), %%edx\n\t"
                 "leal %[subjectWord], %%eax\n\tpushl %%eax\n\t"
                 "movl %[owner], %%ecx\n\tcall *32(%%edx)\n\t"
                 "movl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(4252288)
                 : "=&a"(selected), [subjectWord] "+m"(subjectWord)
                 : [owner] "r"(outcome.owner)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    if (selected != 0) {
        void* const recipient = subjectWord;
        const auto& table = cop::TableOf<OutcomeSelectedTable>(recipient);
        asm volatile("" : : "r"(&table) : "memory");
        void* const argument = reinterpret_cast<void*>(static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(outcome.keys))));
        // Native saves the table before total bounty but reads slot4 after it.
        cop::Attach* const volatile& apply = table.apply;
        apply(recipient, argument);
    }
    if (static_cast<unsigned char>(cop::TableOf<OutcomeSubjectTable>(
            outcome.subject).runningWord(outcome.subject)) != 0) return;
    unsigned char message[0x18];
    asm volatile("pushl $0x20d60dbf\n\t"
                 "movl 16(%%edi), %%edx\n\tmovl 8(%%esi), %%eax\n\t"
                 "movl %%esp, (%%ebx)\n\tpushl %%edx\n\tpushl %%eax\n\t"
#ifdef _WIN32
                 "movl %[message], %%ecx\n\t"
#else
                 "leal %[message], %%ecx\n\t"
#endif
                 "call " NFS_ASM_CODE(4217184) "\n\t"
                 "movl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(6638320)
                 : "=m"(message)
                 : "b"(&subjectWord), "S"(outcome.source), "D"(outcome.sink),
#ifdef _WIN32
                   [message] "r"(message)
#else
                   [message] "m"(message)
#endif
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void AICopManager::PublishPursuitOutcomeArgument(void* volatile& subject) {
    PursuitOutcome outcome;
    outcome.argument = &subject;
    if (!ResolvePursuitOutcome(outcome)) return;
    RecordPursuitOutcome(outcome);
    NotifyPursuitOutcome(outcome);
}
void AICopManager::PublishPursuitOutcome(void* subject) {
    PublishPursuitOutcomeArgument(subject);
}
}  // namespace nfs::ai

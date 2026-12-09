#include "game/ai/pursuit/cop_manager_request_submission.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/sim/clock.h"
#include "core/hook.h"

// Existing physical NodeList entries preserve their three incoming cells
// across allocation. Their bodies and allocation cleanup remain providers.
namespace nfs::stl {
template<unsigned Words> void* NFS_STDCALL NewValueNode(void*, void*, const void*);
void NFS_THISCALL ListIncsize(void*, unsigned);
}
namespace nfs::ai::cop {
namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const void* value, unsigned index) {
    return static_cast<const volatile RawWord*>(value)[index];
}
}  // namespace
void SpawnSubmission::CaptureVectorsAndFlags() {
    static_assert(offsetof(Scratch, name) == 0x3c);
    static_assert(offsetof(Scratch, secondFlag) == 0x40);
    volatile SpawnSubmissionValue& value = scratch.value;
    const void* const at = arguments.at;
    const unsigned x = ReadWord(at, 0);
    const unsigned y = ReadWord(at, 1);
    const unsigned z = ReadWord(at, 2);
    value.at[0] = x;
    const void* const toward = arguments.toward;
    value.at[1] = y;
    const unsigned dx = ReadWord(toward, 0);
    value.at[2] = z;
    const unsigned dy = ReadWord(toward, 1);
    const unsigned dz = ReadWord(toward, 2);
    value.toward[0] = dx;
    const unsigned char first = arguments.pursue;
    value.toward[2] = dz;
    scratch.name = arguments.name;
    value.pursue = first;
    value.toward[1] = dy;
    scratch.secondFlag = arguments.roadblock;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SpawnSubmission::CopyNameAndCreateNode() {
    auto* const queue = reinterpret_cast<SubmissionQueue*>(&owner.spawnRequests);
    const volatile unsigned anchor = 0;
    SubmissionLinks* head;
    SubmissionLinks* node;
    // 439E18..3C: the second flag is published with both copy arguments
    // pending. Capture head/previous before that packet's common ADD8.
    asm volatile("lea %[anchor],%%eax\n\tmov 60(%%edi),%%ecx\n\tmov 64(%%edi),%%eax\n\t"
        "push %%ecx\n\tlea 24(%%edi),%%edx\n\tpush %%edx\n\tmov %%al,57(%%edi)\n\t"
        "call " NFS_ASM_CODE(4590704) "\n\tmov 4(%%esi),%%ebx\n\tmov 4(%%ebx),%%ecx\n\t"
        "add $8,%%esp\n\tpush %%edi\n\tpush %%ecx\n\tpush %%ebx\n\tmov %%esi,%%ecx\n\t"
        "call %P[create]"
        : "=&a"(node), "=&b"(head)
        : "S"(queue), "D"(&scratch), [anchor] "m"(anchor),
          [create] "i"(&stl::NewValueNode<15u>)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    pending = {queue, head, node};
}
unsigned SpawnSubmission::Run() {
    CaptureVectorsAndFlags();
    CopyNameAndCreateNode();
    return pending.Publish();
}
void BreakerSubmission::CaptureMessage() {
    static_assert(offsetof(Scratch, delayWord) == 0x14);
    static_assert(offsetof(Scratch, radiusWord) == 0x18);
    scratch.radiusWord = message.radiusWord;
    scratch.delayWord = message.delayWord;
    const unsigned x = message.centre[0];
    const unsigned y = message.centre[1];
    const unsigned z = message.centre[2];
    volatile BreakerSubmissionValue& value = scratch.value;
    value.centre[0] = x;
    value.centre[1] = y;
    value.centre[2] = z;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void BreakerSubmission::SetDeadlineAndCreateNode() {
    auto* const queue = reinterpret_cast<SubmissionQueue*>(&owner.breakerZones);
    const volatile unsigned anchor = 0;
    SubmissionLinks* head;
    SubmissionLinks* node;
    // Clock's native ST0 stays wide through FADD. Capture head/previous
    // and radius before FSTPS, then publish radius with two words pending.
    asm volatile("lea %[anchor],%%eax\n\tcall %P[clock]\n\tfadds 20(%%edi)\n\t"
        "mov 4(%%esi),%%ebx\n\tmov 4(%%ebx),%%eax\n\tmov 24(%%edi),%%ecx\n\t"
        "fstps 12(%%edi)\n\tpush %%edi\n\tpush %%eax\n\tmov %%ecx,16(%%edi)\n\t"
        "push %%ebx\n\tmov %%esi,%%ecx\n\tcall %P[create]"
        : "=&a"(node), "=&b"(head)
        : "S"(queue), "D"(&scratch), [anchor] "m"(anchor),
          [clock] "i"(&sim::SimulationClock::ElapsedSeconds),
          [create] "i"(&stl::NewValueNode<5u>)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    pending = {queue, head, node};
}
unsigned BreakerSubmission::Run() {
    CaptureMessage();
    SetDeadlineAndCreateNode();
    return pending.Publish();
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PendingSubmission::Publish() {
    const volatile unsigned anchor = 0;
    unsigned reply;
    // Native's size-provider call can fail before either link publication.
    // No new cleanup credit is introduced for the newly allocated node.
    // The existing provider's entire EAX remains the public raw reply.
    asm volatile("lea %[anchor],%%eax\n\tpush $1\n\tmov %%esi,%%ecx\n\tcall %P[size]\n\t"
        "mov %%edi,4(%%ebx)\n\tmov 4(%%edi),%%edx\n\tmov %%edi,(%%edx)"
        : "=&a"(reply)
        : "S"(queue), "D"(node), "b"(head), [anchor] "m"(anchor),
          [size] "i"(&stl::ListIncsize)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace nfs::ai::cop

namespace nfs::ai {
void AICopManager::EnqueueSpawn(const void* at, const void* toward, const char* name, int first, int second) {
    cop::SpawnSubmissionArguments arguments{at, toward, name,
        static_cast<unsigned char>(first), {}, static_cast<unsigned char>(second), {}};
    cop::SpawnSubmission(*this, arguments).Run();
}
void AICopManager::EnqueueBreaker(void* message) {
    cop::BreakerSubmission(*this, *static_cast<cop::BreakerMessage*>(message)).Run();
}
struct CopRequestSubmissionEntry {
    __attribute__((noipa)) static unsigned Spawn(AICopManager* owner, cop::SpawnSubmissionArguments* arguments) {
        return cop::SpawnSubmission(*owner, *arguments).Run();
    }
    __attribute__((noipa)) static unsigned Stop(AICopManager* owner, void* const volatile& message) {
        return cop::BreakerSubmission(*owner, *static_cast<cop::BreakerMessage*>(message)).Run();
    }
};
__attribute__((naked, noipa))
void NFS_THISCALL SpawnCop_439dd0(void*, const void*, const void*, const char*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $0x54,%%ecx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $20"
        : : [entry] "i"(&CopRequestSubmissionEntry::Spawn));
}
__attribute__((naked, noipa))
void NFS_THISCALL StopCops_439e60(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"
        : : [entry] "i"(&CopRequestSubmissionEntry::Stop));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00439dd0, nfs::ai::SpawnCop_439dd0);
NFS_DIAGNOSTIC_CODE(0x00439dd0, nfs::ai::SpawnCop_439dd0);
NFS_BIND_CODE(0x00439e60, nfs::ai::StopCops_439e60);
NFS_DIAGNOSTIC_CODE(0x00439e60, nfs::ai::StopCops_439e60);

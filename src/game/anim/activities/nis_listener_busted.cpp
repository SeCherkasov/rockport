#include "game/sim/cinematic_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/anim/legacy/class_008933cc.h"
#include "game/message/events/arena.h"
#include "game/sim/creation_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/hash.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { bool ChooseArrestLocation(float*, float*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::anim {
void* CopyArrestLine_44d770(int*, char*, int);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
struct BustedFrame {
    unsigned unknown00[3];
    int level;
    float heading;
    void* volatile allocation;
    float place[3];
    char line[0x20];
};
static_assert(offsetof(BustedFrame, level) == 0xc);
static_assert(offsetof(BustedFrame, heading) == 0x10);
static_assert(offsetof(BustedFrame, allocation) == 0x14);
static_assert(offsetof(BustedFrame, place) == 0x18);
static_assert(offsetof(BustedFrame, line) == 0x24);
static_assert(sizeof(BustedFrame) == 0x44);
struct BustedOperation {
    BustedFrame frame;
    unsigned reply;
    volatile unsigned charge;
    volatile bool armed;
};

// Hash sees the reserved native packet before its key is published. The last
// word of the sixteen-byte block is deliberately untouched, not a fourth zero.
__attribute__((noipa, force_align_arg_pointer))
void* CreateArrestActivity(BustedFrame* frame) {
    void* reply;
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_00893AD0));
    asm volatile("sub $16,%%esp; movl $0,(%%esp); movl $0,4(%%esp); "
                 "movl $0,8(%%esp); push %%ecx; mov %%esp,0x14(%%edi); "
                 "push %%esi; call %P[hash]; lea 4(%%esp),%%esp; "
                 "mov %%eax,(%%esp); call %P[create]; lea 20(%%esp),%%esp"
                 : "=a"(reply)
                 : "D"(frame), "S"(name), [hash] "i"(&::nfs::HashString_5cc240),
                   [create] "i"(&sim::CreationRegistry::CreateActivity)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
void StartArrest(void* face, unsigned owner, BustedFrame* frame) {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_00893AC8));
    asm volatile("push %[owner]; push %%ecx; mov %%esp,0x14(%%edi); "
                 "push %%ebx; call %P[hash]; lea 4(%%esp),%%esp; "
                 "mov %%eax,(%%esp); mov (%%esi),%%eax; mov %%esi,%%ecx; "
                 "call *4(%%eax)"
                 : : "S"(face), "D"(frame), "b"(name), [owner] "m"(owner),
                     [hash] "i"(&::nfs::HashString_5cc240)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, force_align_arg_pointer))
void PlaceArrest(void* face, BustedFrame* frame) {
    // Heading remains a raw DWORD and is reloaded after Start's callback.
    asm volatile("mov 0x10(%%edi),%%eax; mov (%%esi),%%edx; push %%eax; "
                 "lea 0x18(%%edi),%%ecx; push %%ecx; mov %%esi,%%ecx; call *12(%%edx)"
                 : : "S"(face), "D"(frame)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, force_align_arg_pointer))
unsigned SayArrest(void* face, BustedFrame* frame) {
    unsigned reply;
    // The existing virtual call has no typed unsigned return promise. Capture
    // only its full physical EAX, with the native raw level seed and packet.
    asm volatile("mov 0xc(%%edi),%%eax; mov (%%esi),%%edx; push $1; push %%eax; "
                 "lea 0x24(%%edi),%%ecx; push %%ecx; push $1; "
                 "mov %%esi,%%ecx; call *40(%%edx)"
                 : "=a"(reply) : "S"(face), "D"(frame)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

__attribute__((noipa, force_align_arg_pointer))
void FailedMessage(void* payload) {
    auto& operation = *static_cast<BustedOperation*>(payload);
    if (!operation.armed) return;
    operation.armed = false;
    // Native states0/1 both account the held block; the extra size word is
    // passed physically and cleaned here, though Account consumes only event.
    void* block = operation.frame.allocation;
    unsigned charge = operation.charge;
    asm volatile("push %%edx; push %%ecx; call %P[account]; lea 8(%%esp),%%esp"
                 : "+c"(block), "+d"(charge)
                 : [account] "i"(&message::EventArena::Account)
                 : "eax", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, force_align_arg_pointer))
void RunBusted(void* payload) {
    auto& operation = *static_cast<BustedOperation*>(payload);
    BustedFrame& frame = operation.frame;
    operation.reply = Read(::nfs::sim::CinematicDirectorAddress());
    if (operation.reply != 0) return;
    if (Read(Read(::nfs::race::PublishedRaceStatus::Address()) + 0x1968u) == 0)
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009B9E6C)) = 1;
    frame.level = 0;
    CopyArrestLine_44d770(&frame.level, frame.line, 0x20);
    unsigned owner = 0;
    if (Read(::nfs::sim::ObjectIndexStorage::Address() + 0x6cu) != 0)
        owner = Read(Read(::nfs::sim::ObjectIndexStorage::Address() + 0x64u));
    if (math::ChooseArrestLocation(frame.place, &frame.heading)) {
        void* const activity = CreateArrestActivity(&frame);
        operation.reply = reinterpret_cast<unsigned>(activity);
        if (activity == nullptr) return;
        void* const face = stl::SortedFindValue8(
            reinterpret_cast<void*>(Read(reinterpret_cast<unsigned>(activity) + 4u)),
            CodeAddress(0x00445660u));
        operation.reply = reinterpret_cast<unsigned>(face);
        if (face == nullptr) return;
        StartArrest(face, owner, &frame);
        PlaceArrest(face, &frame);
        operation.reply = SayArrest(face, &frame);
        return;
    }
    const bool pause = Read(Read(::nfs::race::PublishedRaceStatus::Address()) + 0x1968u) != 0;
    operation.charge = pause ? 0x14u : 0x10u;
    void* const block = message::EventArena::Allocate(operation.charge);
    frame.allocation = block;
    operation.reply = reinterpret_cast<unsigned>(block);
    operation.armed = true;
    if (block != nullptr) {
        if (!pause) operation.reply = reinterpret_cast<unsigned>(::nfs::frontend::QuitToFrontendEvent::ConstructEntry(
            block, 2u, reinterpret_cast<const char*>(NFS_AT(rdata_00893AB8))));
        else {
            using Pause = void* NFS_THISCALL(void*, unsigned, unsigned, unsigned);
            operation.reply = reinterpret_cast<unsigned>(
                CodeAt<Pause>(0x00623a90u)(block, 0u, 1u, 0u));
        }
    }
    operation.armed = false;
}
}  // namespace

unsigned Class_008933CC::ProcessBusted() {
    BustedOperation operation;
    operation.armed = false;
    platform::RunWithRuntimeCleanup(RunBusted, FailedMessage, &operation);
    return operation.reply;
}
unsigned NFS_THISCALL Class_008933CC::BustedMessageEntry(Class_008933CC*, const void*) {
    return ProcessBusted();
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044dc70, nfs::anim::Class_008933CC::BustedMessageEntry);
NFS_DIAGNOSTIC_CODE(0x0044dc70, nfs::anim::Class_008933CC::BustedMessageEntry);

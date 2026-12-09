#include "game/ai/spawn/spawn_candidates.h"
#include "game/ai/spawn/spawn_manager.h"
#include "game/world/roads/wroadnav.h"
#include "game/sim/random.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void*);
void NFS_THISCALL Destructor_76e220(void*);
}
namespace nfs::ai::spawn {
struct CandidateSelection::Probe {
    AISpawnManager* manager;
    short* segment;
    signed char* direction;
    unsigned* position;
    world::WRoadNav navigator;
    unsigned point[3];
    volatile unsigned credit;
    unsigned reply;
};

unsigned CandidateSelection::DrawSegment(LocationArguments& arguments, int count,
                                          short*& heldSegment) {
    auto& random = sim::SimulationRandom::Shared();
    const unsigned product = random.Next() * static_cast<unsigned>(count);
    const int index = static_cast<int>(product) >> 16;
    // Native captures the segment output after Random.Next and publishes only
    // the low half word; the remaining EAX bits still belong to the index.
    heldSegment = arguments.segment;
    const unsigned shifted = static_cast<unsigned>(index);
    using SlotLowWord = short __attribute__((may_alias));
    const auto* const slot = &CandidateCache::Slots()[index];
    const short picked = *reinterpret_cast<const volatile SlotLowWord*>(slot);
    *reinterpret_cast<volatile short*>(heldSegment) = picked;
    return (shifted & 0xffff0000u) | static_cast<unsigned short>(picked);
}

// 42FADF..42FB10: the position value is read before mode publication, and
// credit0 starts with its first outgoing word already physically pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CandidateSelection::PlaceNavigator(Probe& probe) {
    unsigned anchor{};
    auto* frame = &probe;
    auto* nav = &probe.navigator;
    asm volatile(
        "lea %[anchor],%%eax\n\tmovl %c[position](%%edi),%%edx\n\tmovl (%%edx),%%edx\n\t"
        "movl $1,0x78(%%esi)\n\tmovl $1,0x80(%%esi)\n\txorl %%eax,%%eax\n\t"
        "movl %c[direction](%%edi),%%ecx\n\tmovb (%%ecx),%%al\n\t"
        "movl %c[segment](%%edi),%%ecx\n\tmovzwl (%%ecx),%%ecx\n\tpush %%edx\n\t"
        "movl $1,%c[credit](%%edi)\n\tpush %%eax\n\tpush %%ecx\n\tmovl %%esi,%%ecx\n\t"
        "call %P[place]"
        : "+S"(nav), "+D"(frame)
        : [anchor] "m"(anchor), [position] "i"(offsetof(Probe, position)),
          [direction] "i"(offsetof(Probe, direction)), [segment] "i"(offsetof(Probe, segment)),
          [credit] "i"(offsetof(Probe, credit)), [place] "i"(&world::WRoadNav::InitializeAtSegment)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

bool CandidateSelection::CapturePosition(Probe& probe) {
    unsigned raw;
    // Y/X/Z are loaded before the first point publication. The ready byte is
    // read after pointY, but before pointX/pointZ; it replaces AL alone.
    asm volatile(
        "movl 0x9c(%%esi),%%eax\n\tmovl 0x98(%%esi),%%edx\n\tmovl 0xa0(%%esi),%%ecx\n\t"
        "movl %%eax,4(%%edi)\n\tmovb 0x50(%%esi),%%al\n\t"
        "movl %%edx,(%%edi)\n\tmovl %%ecx,8(%%edi)"
        : "=a"(raw)
        : "S"(&probe.navigator), "D"(probe.point)
        : "ecx", "edx", "memory");
    probe.reply = raw;
    return (raw & 0xffu) != 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CandidateSelection::AdmitPosition(Probe& probe) {
    unsigned anchor{}, reply;
    auto* frame = &probe;
    asm volatile(
        "lea %[anchor],%%eax\n\tmovsbl %c[end](%%esi),%%edx\n\t"
        "movl %c[direction](%%esi),%%eax\n\tmovsbl (%%eax),%%eax\n\t"
        "push $1\n\tpush %%edx\n\tpush %%eax\n\tpush $1\n\tlea %c[point](%%esi),%%ecx\n\t"
        "push %%ecx\n\tmovl (%%esi),%%ecx\n\tcall %P[admit]"
        : "=a"(reply), "+S"(frame)
        : [anchor] "m"(anchor), [direction] "i"(offsetof(Probe, direction)),
          [end] "i"(offsetof(Probe, navigator) + offsetof(world::WRoadNav, segmentEnd)),
          [point] "i"(offsetof(Probe, point)), [admit] "i"(&AISpawnManager_CheckSpawnPosition)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CandidateSelection::DestroyNavigator(Probe& probe) {
    unsigned anchor{}, reply;
    auto* frame = &probe;
    // Credit is consumed before invoking the destructor, including a destructor
    // that throws. The low-byte result is formed only after its full EAX reply.
    asm volatile(
        "lea %[anchor],%%eax\n\tmovl $0,%c[credit](%%esi)\n\t"
        "lea %c[nav](%%esi),%%ecx\n\tcall %P[destroy]"
        : "=a"(reply), "+S"(frame)
        : [anchor] "m"(anchor), [credit] "i"(offsetof(Probe, credit)),
          [nav] "i"(offsetof(Probe, navigator)), [destroy] "i"(&sweep13::Destructor_76e220)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
void CandidateSelection::UnwindProbe(void* payload) {
    auto& probe = *static_cast<Probe*>(payload);
    if (probe.credit != 0) DestroyNavigator(probe);
}
void CandidateSelection::RunProbe(void* payload) {
    auto& probe = *static_cast<Probe*>(payload);
    PlaceNavigator(probe);
    const bool valid = CapturePosition(probe) && (AdmitPosition(probe) & 0xffu) != 0;
    probe.reply = (DestroyNavigator(probe) & 0xffffff00u) | static_cast<unsigned>(valid);
}
unsigned CandidateSelection::Find(AISpawnManager* manager, LocationArguments& arguments,
                                  unsigned incomingReply) {
    unsigned reply = CandidateCache::Refresh(incomingReply);
    const int count = CandidateCache::HighWater();
    if (count <= 0) return reply & 0xffffff00u;
    short* segment;
    reply = DrawSegment(arguments, count, segment);
    const short picked = static_cast<short>(reply);
    if (picked < 0) return reply & 0xffffff00u;
    if (!CandidateCache::HasConnection(picked)) return 0xffffff00u;
    // Position and direction pointers are held before PickSegmentPoint. Later
    // callbacks may overwrite the three original incoming pointer words.
    unsigned* position = arguments.position;
    signed char* direction = arguments.direction;
    asm volatile("" : "+r"(position), "+r"(direction), "+r"(segment) : : "memory");
    reply = SpawnPointOnSegment_419f40(manager, segment,
        reinterpret_cast<unsigned char*>(direction), reinterpret_cast<float*>(position));
    if ((reply & 0xffu) == 0) return reply & 0xffffff00u;
    Probe probe;
    probe.manager = manager;
    probe.segment = segment;
    probe.direction = direction;
    probe.position = position;
    probe.credit = 0;
    // Construct has no own credit. Native starts credit0 after construction,
    // immediately before InitAtSegment with its first word already pending.
    sweep13::Constructor_77b9e0(&probe.navigator);
    platform::RunWithRuntimeCleanup(RunProbe, UnwindProbe, &probe);
    return probe.reply;
}
}

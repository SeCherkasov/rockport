#include "game/audio/legacy/soundai.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Cell(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Address(void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Begin(void* speech) { return Cell<unsigned>(Address(speech) + 0x5c); }
unsigned End(void* speech) { return Cell<unsigned>(Address(speech) + 0x60); }
unsigned Count(unsigned first, unsigned last) {
    return static_cast<unsigned>(static_cast<int>(last - first) >> 3);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    const unsigned table = Cell<unsigned>(Address(object));
    return reinterpret_cast<Fn*>(Cell<unsigned>(table + offset));
}
using Predicate = unsigned char NFS_THISCALL(void*);
using Score = long double NFS_THISCALL(void*);
using Identifier = unsigned NFS_THISCALL(void*);
struct __attribute__((may_alias)) ClosestArguments {
    unsigned require_class;
    unsigned accept_flagged;
};
static_assert(sizeof(ClosestArguments) == 8);
}  // namespace

void* SoundAI::FindClosestCopArguments(void* speech, volatile void* incoming,
                                      volatile float* scratch) {
    auto* const arguments = static_cast<volatile ClosestArguments*>(incoming);
    const unsigned first = Begin(speech);
    if (first == 0 || Count(first, End(speech)) == 0) return nullptr;
    // 7083AE/7083B2 reread end before begin; only later ends follow callbacks.
    unsigned end = End(speech);
    unsigned cursor = Begin(speech);
    void* best = nullptr;
    while (cursor != end) {
        void* const cop = Cell<void*>(cursor + 4u);
        if (cop != nullptr) {
            // Native S4 and S8 are fresh byte reads on each eligible row.
            const unsigned char require_class =
                *reinterpret_cast<const volatile unsigned char*>(&arguments->require_class);
            if (require_class == 0 || Slot<Predicate>(cop, 0x70)(cop) != 0) {
                const unsigned char accept_flagged =
                    *reinterpret_cast<const volatile unsigned char*>(&arguments->accept_flagged);
                if (accept_flagged != 0 || Slot<Predicate>(cop, 0x1a0)(cop) == 0) {
                    // The first accepted cop is installed before both score calls.
                    if (best == nullptr) best = cop;
                    *scratch = static_cast<float>(Slot<Score>(cop, 0x58)(cop));
                    const long double held = Slot<Score>(best, 0x58)(best);
                    // Preserve native FCOMP's status and invalid-exception behavior.
                    // Consume the wide second reply and read F32 scratch after its callback.
                    unsigned short status;
                    asm volatile("fcomps %2\n\tfnstsw %%ax"
                                 : "=a"(status) : "t"(held), "m"(*scratch) : "st");
                    if ((status & 0x4100u) == 0) best = cop;
                }
            }
        }
        end = End(speech);
        cursor += 8u;
    }
    return best;
}

void* SoundAI::FindCopByIdArguments(void* speech, const volatile unsigned* incoming) {
    unsigned cursor = Begin(speech);
    unsigned end = End(speech);
    if (cursor == end) return nullptr;
    // 70843D holds the whole key only after the initial nonempty check.
    const unsigned id = *incoming;
    do {
        void* const cop = Cell<void*>(cursor + 4u);
        if (cop != nullptr && Slot<Identifier>(cop, 0x30)(cop) == id) {
            // The callback can replace this row's cop before a successful return.
            return Cell<void*>(cursor + 4u);
        }
        end = End(speech);
        cursor += 8u;
    } while (cursor != end);
    return nullptr;
}

void* SoundAI::FindClosestCop(void* speech, unsigned char require_class,
                              unsigned char accept_flagged) {
    ClosestArguments arguments{require_class, accept_flagged};
    volatile float scratch;
    return FindClosestCopArguments(speech, &arguments, &scratch);
}
void* SoundAI::FindCopById(void* speech, unsigned id) {
    return FindCopByIdArguments(speech, &id);
}

void* NFS_THISCALL SoundAI::FindClosestCopNative(void*, unsigned char, unsigned char) {
    // Keep original S4/S8 and the native F32 scratch at entry ESP-4.
    asm volatile("leal 4(%%esp),%%eax\n\tleal -4(%%esp),%%edx\n\t"
                 "subl $12,%%esp\n\tmovl %%ecx,(%%edx)\n\tpushl %%edx\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\taddl $24,%%esp\n\tret $8"
                 : : "i"(&FindClosestCopArguments) : "memory");
}
void* NFS_THISCALL SoundAI::FindCopByIdNative(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $12,%%esp\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "addl $20,%%esp\n\tret $4"
                 : : "i"(&FindCopByIdArguments) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00708390, nfs::audio::SoundAI::FindClosestCopNative);
NFS_DIAGNOSTIC_CODE(0x00708390, nfs::audio::SoundAI::FindClosestCopNative);
NFS_BIND_CODE(0x00708430, nfs::audio::SoundAI::FindCopByIdNative);
NFS_DIAGNOSTIC_CODE(0x00708430, nfs::audio::SoundAI::FindCopByIdNative);

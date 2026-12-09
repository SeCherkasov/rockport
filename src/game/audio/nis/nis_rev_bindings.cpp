#include "game/sim/cinematic_storage.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/nis/nis_rev_detail.h"
#include "game/nis/sequence_names.h"

namespace nfs::audio {
using namespace nis_rev_detail;
namespace {
using Ready = unsigned char NFS_THISCALL(void*);
using Inner = void* NFS_THISCALL(void*);
using ActorKey = int NFS_THISCALL(void*);

NFS_NIS_PACKET void* FindActor(char* name, const char* format, int number) {
    void* actor;
    // Capture the scene while Format's three words are still pending. Reserve
    // the lookup word before Hash; its result replaces that same word, then
    // the captured scene's freshly loaded slot consumes it with RET4.
    asm volatile(
        "push %[number]\n\tpush %[format]\n\tpush %[name]\n\t"
        "call %P[formatCall]\n\tmov %[scene],%%esi\n\tadd $12,%%esp\n\t"
        "sub $4,%%esp\n\tmov %%esp,%%edi\n\tpush %[name]\n\t"
        "call %P[hash]\n\tmov %%eax,(%%edi)\n\tmov (%%esi),%%edx\n\t"
        "add $4,%%esp\n\tmov %%esi,%%ecx\n\tcall *8(%%edx)"
        : "=a"(actor)
        : [number] "m"(number), [format] "m"(format), [name] "m"(name),
          [scene] "m"(Global<void*>(::nfs::sim::CinematicDirectorAddress())),
          [formatCall] "i"(&str::Format), [hash] "i"(&::nfs::HashString)
        : "esi", "edi", NFS_NIS_CLOBBERS);
    return actor;
}
unsigned ActorArray() {
    return reinterpret_cast<unsigned>(
        static_cast<unsigned* volatile&>(PlayerCarSoundRegistry().data));
}
int ActorCount() {
    return static_cast<volatile int&>(PlayerCarSoundRegistry().count);
}
}

void NISRevManager::ResetActorIndices() {
    int count = ActorCount();
    for (unsigned i = 0; static_cast<int>(i) < count; ++i) {
        const unsigned array = ActorArray();
        void* const record = Global<void* volatile>(array + i * 4u);
        Store<int>(record, 0x250, -1);
        count = ActorCount();
    }
}
void NISRevManager::BindActor(unsigned index) {
    char name[32];
    void* const actor = FindActor(name,
        index < 8
            ? nis::kNumberedActorNames->carFormat : nis::kNumberedActorNames->copFormat,
        static_cast<int>(index < 8 ? index + 1u : index - 7u));
    if (actor == nullptr) return;
    void* const inner = Slot<Inner>(actor, 4)(actor);
    if (inner == nullptr) return;
    const int key = Slot<ActorKey>(inner, 0x70)(inner);
    // The native captures base before count after the key callback, then holds
    // both bounds for the search. Integer cursor arithmetic preserves LEA wrap.
    unsigned cursor = ActorArray();
    const int count = ActorCount();
    const unsigned end = cursor + static_cast<unsigned>(count) * 4u;
    for (; cursor != end; cursor += 4u) {
        void* const record = Global<void* volatile>(cursor);
        if (Read<int>(record, 0x230) == key) {
            Store<unsigned>(record, 0x250, index);
            break;
        }
    }
}
void NISRevManager::Update(unsigned) {
    // Native ignores both the receiver and incoming step word.
    void* const scene = Global<void* volatile>(::nfs::sim::CinematicDirectorAddress());
    if (scene == nullptr || Slot<Ready>(scene, 0x3c)(scene) == 0) return;
    ResetActorIndices();
    for (unsigned index = 0; index != 16; ++index) BindActor(index);
}
}  // namespace nfs::audio

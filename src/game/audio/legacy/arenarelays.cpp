#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ArenaPercentUsed_8225f7();
}  // namespace nfs::audio



// The sound library's arena (unassigned_19/20.obj): three five-byte relays
// that stand in front of the arena bodies. Each is a bare `jmp`, so the
// words on the stack and the answer in eax pass straight through, and the
// arity is the target's.

namespace nfs::audio {
namespace {

using ArenaPercentFn = int();

}  // namespace

// 0x0081E9E2, 5 bytes: `jmp 0x008225F7`. The target takes no words and
// answers -10 while the byte 0x009C2188 is clear, otherwise the share of
// the arena in use in percent, out of the record at 0x009C21FC. One
// caller, 0x0081E76D.
int ArenaPercent_81e9e2() {
    return ::nfs::Named<ArenaPercentFn>(&::nfs::audio::ArenaPercentUsed_8225f7)();
}

// 0x00822B36, 5 bytes: `jmp 0x0081E9E7`, the arena allocator, one cdecl
// word (the size).
__attribute__((naked, noipa))
void* ArenaAlloc_822b36(int) {
    // This relay shares Allocate's overwritten original request cell.
    __asm__ volatile("jmp %P[target]"
        : : [target] "i"(&AudioRecordArena::Allocate) : "memory");
}

// 0x00822B3B, 5 bytes: `jmp 0x0081EAE9`, the record removal, one cdecl
// word (the key, read at [esp+0x4]).
__attribute__((naked, noipa))
void* ArenaRemove_822b3b(unsigned) {
    __asm__ volatile("jmp %P[target]"
        : : [target] "i"(&AudioRecordArena::Release) : "memory");
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081e9e2, nfs::audio::ArenaPercent_81e9e2);
NFS_DIAGNOSTIC_CODE(0x0081e9e2, nfs::audio::ArenaPercent_81e9e2);
NFS_BIND_CODE(0x00822b36, nfs::audio::ArenaAlloc_822b36);
NFS_DIAGNOSTIC_CODE(0x00822b36, nfs::audio::ArenaAlloc_822b36);
NFS_BIND_CODE(0x00822b3b, nfs::audio::ArenaRemove_822b3b);
NFS_DIAGNOSTIC_CODE(0x00822b3b, nfs::audio::ArenaRemove_822b3b);

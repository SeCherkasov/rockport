#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/voices/sound_voice_slot.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
unsigned TableWord_81c131(int);
void ZeroFill_822050(void*, int);
}
namespace nfs::sweep11 {
void* ListPopFront_821bed(void*);
void* ListPushFront_821ba4(void*, void*);
}
namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* p, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(p) + offset);
}
void* Offset(void* p, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(p) + offset);
}

// Arena's pending address stays on the stack until the fresh channel count
// has been read. The cursor and loop counter are held across its callback.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned ReleaseAttached(void* slot, unsigned offset) {
    unsigned count;
    asm volatile("mov %[slot],%%esi\n\tmov %[offset],%%edi\n\t"
                 "pushl (%%esi,%%edi)\n\tcall %P[release]\n\t"
                 "movzbl 0x1a(%%esi),%%eax\n\tadd $4,%%esp"
                 : "=a"(count)
                 : [slot] "m"(slot), [offset] "m"(offset),
                   [release] "i"(&AudioRecordArena::Release)
                 : "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return count;
}
// All four pairs remain pending together. The first pair precedes the state
// publication, so a slot that aliases that packet observes the native order.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ClearSlot(void* slot) {
    asm volatile("mov %[slot],%%esi\n\tlea 0x14(%%esi),%%eax\n\tpush $4\n\tpush %%eax\n\t"
                 "movl $0,0x138(%%esi)\n\tmovb $0,0x10(%%esi)\n\tcall %P[clear]\n\t"
                 "lea 0x18(%%esi),%%eax\n\tpush $4\n\tpush %%eax\n\tcall %P[clear]\n\t"
                 "lea 0x1c(%%esi),%%eax\n\tpush $0x68\n\tpush %%eax\n\tcall %P[clear]\n\t"
                 "push $0x68\n\tadd $0x84,%%esi\n\tpush %%esi\n\tcall %P[clear]\n\tadd $32,%%esp"
                 : : [slot] "m"(slot), [clear] "i"(&ZeroFill_822050)
                 : "eax", "ecx", "edx", "esi", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
class ReleaseOperation final {
public:
    explicit ReleaseOperation(void* slot) : slot_(slot) {}
    void Run();
private:
    void StopPlayback();
    void ReleaseBuffers();
    void DrainQueue();
    void* slot_;
};
void ReleaseOperation::StopPlayback() {
    if (Field<int>(slot_, 4) >= 0) ::nfs::audio::StreamCallbackRegistry::Reset(Field<int>(slot_, 8));
    Field<int>(slot_, 4) = -1;
}
void ReleaseOperation::ReleaseBuffers() {
    if (Field<unsigned char>(slot_, 0x11) == 0)
        ::nfs::CodeAt<void(void*)>(0x00862b80u)(Field<void*>(slot_, 0));
    if (Field<unsigned>(slot_, 0x9c) == 0) return;
    if (Field<unsigned char>(slot_, 0x1a) == 0) return;
    unsigned index = 0;
    unsigned offset = 0x9c;
    for (;;) {
        const unsigned count = ReleaseAttached(slot_, offset);
        ++index;
        offset += 4;
        if (index >= count) break;
    }
}
void ReleaseOperation::DrainQueue() {
    void* const pending = Offset(slot_, 0x120);
    for (;;) {
        void* const node = sweep11::ListPopFront_821bed(pending);
        if (node == nullptr) break;
        sweep11::ListPushFront_821ba4(Offset(slot_, 0x12c), node);
    }
}
void ReleaseOperation::Run() {
    StopPlayback();
    ReleaseBuffers();
    DrainQueue();
    ClearSlot(slot_);
}
} // namespace
__attribute__((noipa)) int SoundVoiceSlot::ReleaseIncoming(const volatile unsigned* incoming) {
    if (*reinterpret_cast<const volatile unsigned char*>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0)
        return -10;
    ::nfs::audio::AudioLibraryMutex::Enter();
    // EnterLibraryLock may change the original caller's handle word.
    void* const slot = reinterpret_cast<void*>(TableWord_81c131(__builtin_bit_cast(int, incoming[0])));
    int answer = -8;
    if (slot != nullptr) {
        ReleaseOperation(slot).Run();
        answer = 0;
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}
__attribute__((naked)) int SoundVoiceSlot::Release(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[target]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [target] "i"(&SoundVoiceSlot::ReleaseIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0081c4d8, nfs::audio::SoundVoiceSlot::Release);
NFS_DIAGNOSTIC_CODE(0x0081c4d8, nfs::audio::SoundVoiceSlot::Release);

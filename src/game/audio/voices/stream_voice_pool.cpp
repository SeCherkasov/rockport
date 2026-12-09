#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/voices/stream_voice_pool.h"
#include "game/audio/voices/sound_voice_slot.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
unsigned TableWord_81c131(int stream);
void ZeroFill_822050(void*, int);
void Append_821bc8(void* list, void* cell);
void UnlinkAll_81be9f(void* stream);
int CountLiveHandles_81c3b6();
}  // namespace nfs::audio
namespace nfs::sweep11 {
void* ListPopFront_821bed(void* list);
void ListUnlink_821c0c(void* list, void* cell);
void* ListPushFront_821ba4(void* list, void* cell);
}

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
volatile Word& W(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile Word*>(address + offset);
}
volatile Byte& B(unsigned address) {
    return *reinterpret_cast<volatile Byte*>(address);
}
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
unsigned Address(void* value) { return reinterpret_cast<unsigned>(value); }
volatile Word& StreamSlot(unsigned index) {
    return W(NFS_AT(bss_009C1B68) + (index << 2));
}
using BuildDecoder = void*(void*, int, int, unsigned);
unsigned BuildVoice(unsigned stream, volatile unsigned* input) {
    const unsigned mode = input[4];
    if (mode == 0) {
        const unsigned second = input[3];
        const unsigned first = input[2];
        const unsigned payload = W(stream);
        return Address(CodeAt<BuildDecoder>(0x00862b65u)(
            Pointer(payload), Signed(first), Signed(second), 0x6c454353u));
    }
    if (mode == 1) {
        const unsigned first = input[2];
        const unsigned payload = W(stream);
        return Address(CodeAt<BuildDecoder>(0x00862b6eu)(
            Pointer(payload), Signed(first), 0, 0x6c454353u));
    }
    return input[3];
}
}  // namespace

void* StreamVoicePool::Find(int name) {
    const volatile unsigned heldName = Bits(name);
    if (Signed(heldName) < 0) return nullptr;
    const unsigned stream = TableWord_81c131(Signed(heldName & 0xffu));
    if (stream == 0) return nullptr;
    unsigned cell = W(stream, 0x120);
    while (cell != 0) {
        if (W(cell, 0x0c) == heldName) break;
        cell = W(cell);
    }
    return Pointer(cell);
}

void* StreamVoicePool::Recycle(int name) {
    const unsigned stream = StreamSlot(Bits(name) & 0xffu);
    void* const voice = Find(name);
    ::nfs::sweep11::ListUnlink_821c0c(Pointer(stream + 0x120u), voice);
    ::nfs::sweep11::ListPushFront_821ba4(Pointer(stream + 0x12cu), voice);
    const unsigned current = stream + 0x138u;
    if (W(current) == Address(voice)) W(current) = 0;
    return Pointer(current);
}

__attribute__((noipa)) int StreamVoicePool::StartIncoming(volatile unsigned* input) {
    if (B(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) return -10;
    const unsigned initialHandle = input[0];
    const unsigned stream = TableWord_81c131(Signed(initialHandle));
    if (stream == 0) return -8;
    if (W(stream, 0x134) == 0) return -13;
    const unsigned decoder = BuildVoice(stream, input);
    if (decoder == 0) return -1;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned cell = Address(::nfs::sweep11::ListPopFront_821bed(Pointer(stream + 0x12cu)));
    ZeroFill_822050(Pointer(cell), 0x28);
    Append_821bc8(Pointer(stream + 0x120u), Pointer(cell));
    W(cell, 8) = decoder;
    W(stream, 0x0c) = W(stream, 0x0c) + 0x100u;
    if (Signed(W(stream, 0x0c)) < 0) W(stream, 0x0c) = 0;
    const unsigned generation = W(stream, 0x0c);
    const unsigned handle = input[0];
    W(cell, 0x0c) = generation | handle;
    const unsigned tag = input[1];
    W(cell, 0x20) = tag;
    const unsigned name = W(cell, 0x0c);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return Signed(name);
}

__attribute__((noipa)) int StreamVoicePool::CloseIncoming(volatile unsigned* input) {
    if (B(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) return -10;
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned handle = input[0];
    const unsigned stream = TableWord_81c131(Signed(handle));
    if (stream == 0) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return -8;
    }
    SoundVoiceSlot::Release(Signed(handle));
    UnlinkAll_81be9f(Pointer(stream));
    if (CountLiveHandles_81c3b6() == 1) {
        SoundCallbackRegistry::Remove(CodeAddress<SoundCallbackRegistry::Callback*>(0x0081c7b4u));
        W(NFS_AT(bss_009C21EC)) = 0;
    }
    ::nfs::audio::StreamCallbackRegistry::Drop(Signed(W(stream, 8)));
    const unsigned payload = W(stream);
    const unsigned external = B(stream + 0x11u);
    StreamSlot(handle) = 0;
    ::nfs::audio::AudioLibraryMutex::Leave();
    if (external == 0) CodeAt<void(void*)>(0x00862b41u)(Pointer(payload));
    return 0;
}
}  // namespace nfs::audio

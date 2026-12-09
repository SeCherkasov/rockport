#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
// Accepted channel initializers: thiscall0, RET0; implementations are unchanged.
namespace {
constexpr unsigned kVoiceCounts = 4;
constexpr unsigned kStateDirectory = 0x5c;
constexpr unsigned kStateVoiceCount = 0x44;
constexpr unsigned kChannelStorage = 0x5c;
constexpr unsigned kChannelStride = 0x60;
constexpr unsigned kPointerStride = 4;

template <class T, class P>
volatile T& Field(P* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
unsigned char* Advance(const void* base, unsigned offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) + offset);
}
void* State(NFSMixMap* self, int index) {
    return Field<void*>(Field<void*>(self, kStateDirectory), static_cast<unsigned>(index) * kPointerStride);
}
void* Channel(NFSMixMap* self, int index, unsigned offset) {
    return Advance(Field<void*>(State(self, index), kChannelStorage), offset);
}

void CreateMainStates(NFSMixMap* self, int index, int count) {
    for (unsigned slot = 0; __builtin_bit_cast(int, slot) < count; ++slot) {
        NFSMixMap::CreateMainMapState(self, index, count, __builtin_bit_cast(int, slot));
        if (slot == 0) Field<int>(State(self, index), kStateVoiceCount) = count;
    }
}

void InitializeChannelStorage(NFSMixMap* self, int index, int count) {
    unsigned offset = 0;
    for (int left = count; left > 0; --left) {
        NFSMixMapState::InitializeSubChannels(static_cast<NFSMixMapState*>(Channel(self, index, offset)));
        NFSMixMapState::InitializeMasterChannels(static_cast<NFSMixMapState*>(Channel(self, index, offset)));
        offset += kChannelStride;
    }
}
}  // namespace

void NFS_THISCALL NFSMixMap::CreateStateChannels(NFSMixMap* self, int index, int count) {
    // Keep the incoming index value across callbacks, as the native EDI home did.
    int heldIndex = index;
    asm volatile("" : "+r"(heldIndex) : : "memory");
    Field<unsigned>(self, kVoiceCounts + static_cast<unsigned>(heldIndex) * kPointerStride) = 0;
    CreateMainStates(self, heldIndex, count);
    InitializeChannelStorage(self, heldIndex, count);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004f1780, nfs::audio::NFSMixMap::CreateStateChannels);
NFS_DIAGNOSTIC_CODE(0x004f1780, nfs::audio::NFSMixMap::CreateStateChannels);

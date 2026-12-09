#include "game/video/playback/decode_timing.h"
#include "game/input/replay/bench_audio.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/streams/stream_request_lifecycle.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/video/playback/av_player.h"
#include "game/video/playback/movie_stream.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/thread/timers.h"
#include "platform/win32/strmtrap.h"
#include "core/original_data/shared/objects.h"
#include <new>
#include <bit>
namespace nfs::audio {
int NFS_THISCALL ElapsedTicks_7f8139(void*);
bool NFS_THISCALL IsIdle_7f8464(void*);
int NFS_THISCALL SetLevel_7f83c1(void*, int);
void* Advance_4b3030(void*);
bool Test_4b3120(void*);
void Destroy_4c7f30(void**);
}
namespace nfs::sweep53 {
void NFS_THISCALL MakeStreamBuffer_7f78e6(void*,int,int,int,int,int,int,int,int,int,int);
}
namespace nfs::video {
float NFS_THISCALL AskRate_7f9abe(void*);
int NFS_THISCALL AskCount_7f9aad(void*);
unsigned NFS_THISCALL EnsureThenForward_7f9ad3(void*, unsigned);
bool Accepts_7faac2(unsigned);
bool Accepts_7faad1(unsigned);
bool Accepts_7faaee(unsigned);
unsigned ReadBigEndian_7f774f(const unsigned char*, unsigned);
void* Create_7fa9a6();
int NFS_THISCALL Attach_7f9a79(void*, void*, unsigned);
void Free_7f78c0(void*);
namespace {
template<class T> T& At(void* p,unsigned off) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+off); }
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Fn> Fn* Slot(void* p,unsigned off) { return At<Fn*>(*static_cast<void**>(p),off); }
}

// 0x007F7DCB has no native unwind state. The allocating caller owns failure cleanup.
AvPlayer* AvPlayer::Construct(void* storage,void* source,void* owner,int first,int second) {
    auto* player = ::new(storage) AvPlayer;
    player->callbackOwner = nullptr;
    // 0x007F9B4D is ClearThree: exactly three zero stores, with no cleanup.
    for (auto& entry : player->entries) {
        entry.originalBlock = nullptr;
        entry.data = nullptr;
        entry.size = 0u;
    }
    sweep53::MakeStreamBuffer_7f78e6(player,reinterpret_cast<int>(source),0,
        reinterpret_cast<int>(owner),0,0,0,0,0,first,second);
    return player;
}

// Preserve the wide comparison after the narrowed decodePosition store.
bool AvPlayer::IsTimeForDecode() {
    const int elapsed = audio::ElapsedTicks_7f8139(this);
    const float rate = AskRate_7f9abe(decoder);
    const unsigned ticks = elapsedOffset + static_cast<unsigned>(elapsed);
    return UpdateDecodePosition(ticks, rate, decodeThreshold, decodePosition);
}

int AvPlayer::SetLevel(unsigned level) {
    if (level > 0x4000u) {
        level = 0x4000u;
    }
    void* const sound = soundReader;
    if (sound != nullptr) {
        audio::SetLevel_7f83c1(sound, static_cast<int>(level));
    }
    static_cast<AvPlayerClock*>(clock)->SetLevel(level);
    return 0;
}

bool AvPlayer::IsAudioFinished() {
    void* const player = soundReader;
    if (player == nullptr) {
        return true;
    }
    return audio::IsIdle_7f8464(player);
}

// Store the encoded word before consuming it through the original _ftol boundary.
unsigned AvPlayer::SubmitEncoded(unsigned whenBits) {
    StoreWord(&decodePosition,0,whenBits);
    const int frame = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(whenBits);
    StoreWord(&field_74,0,EnsureThenForward_7f9ad3(decoder,static_cast<unsigned>(frame)));
    StoreWord(&decodeThreshold,0,AskCount_7f9aad(decoder));
    unsigned answer;
    __builtin_memcpy(&answer,&field_74,sizeof(answer));
    return answer;
}

int AvPlayer::FetchStreamEntry(void* player,void** entry) {
    replay::BenchAudioFetchScope benchFetch;
    replay::BeginBenchAudioFetch(benchFetch);
    int kind = 0;
    *entry = nullptr;
    void* const heldStream = stream;
    unsigned char* block;
    for (;;) {
        block = static_cast<unsigned char*>(audio::Advance_4b3030(heldStream));
        ::nfs::thread::ServiceTimers();
        if (block != nullptr) {
            const unsigned tag =
                ReadBigEndian_7f774f(block, 4);
            if (Accepts_7faaee(tag)) {
                kind = 2;
            }
            if (Accepts_7faad1(tag)) {
                kind = 5;
            }
            if (Accepts_7faac2(tag)) {
                kind = 4;
            }
            if (kind != 0) {
                replay::EndBenchAudioFetch(benchFetch);
                break;
            }
            audio::StreamRequestLifecycle::ReleaseBlock(heldStream, reinterpret_cast<unsigned*>(block));
        }
        const bool dry = audio::Test_4b3120(heldStream);
        if (dry) {
            replay::EndBenchAudioFetch(benchFetch);
            return static_cast<unsigned char>(dry);
        }
        if (block == nullptr) replay::ServiceBenchAudioFetch(benchFetch);
    }
    int index = std::bit_cast<int>(std::bit_cast<unsigned>(entryIndex) + 1u);
    entryIndex = index;
    if (index >= 2) {
        index = 0;
        entryIndex = 0;
    }
    // Preserve the original 32-bit address arithmetic, including a negative index.
    StreamEntry* const slot = reinterpret_cast<StreamEntry*>(
        reinterpret_cast<unsigned>(&entries[0]) + static_cast<unsigned>(index) * sizeof(StreamEntry));
    *entry = slot;
    slot->originalBlock = block;
    const unsigned size = At<unsigned>(block, 0x4);
    if (kind != 2 && kind != 4 && kind != 5) {
        block += 8;
    }
    slot->data = block;
    slot->size = size;
    if (At<unsigned>(player, 0x18) != 0) {
        return static_cast<int>(size);
    }
    void* codec;
    if (kind == 2) {
        codec = Create_7fa9a6();
    } else if (kind == 4) {
        codec = AvPlayerCodecPart::Create();
    } else {
        return static_cast<int>(size);
    }
    const int attached =
        Attach_7f9a79(player, codec, reinterpret_cast<unsigned>(slot));
    if (attached == 2) {
        return attached;
    }
    static_cast<AvPlayerAttachedPart*>(player)->Release();
    __asm__ volatile("int3");
    __builtin_unreachable();
}

void AvPlayer::ReleaseStreamEntry(void** entry) {
    audio::StreamRequestLifecycle::ReleaseBlock(stream,static_cast<unsigned*>(*entry));
}

// No native unwind frame: each owned field is cleared only after its release.
void AvPlayer::Destroy() {
    using DeleteFn = void NFS_THISCALL(void*, int);
    using FreeFn = void(void*);
    if (void* owned = decoder) {
        Slot<DeleteFn>(owned, 0x0)(owned, 1);
        decoder = nullptr;
    }
    if (void* head = soundReader) {
        static_cast<MovieStreamReader*>(head)->Delete(1u);
        soundReader = nullptr;
    }
    if (void* block = clock) {
        MovieAllocator::Release(block);
        clock = nullptr;
    }
    audio::Destroy_4c7f30(static_cast<void**>(stream));
    stream = nullptr;
    if (ownsAudioStream != 0) {
        audio::Destroy_4c7f30(static_cast<void**>(audioStream));
        audioStream = nullptr;
    }
    if (void* first = At<void*>(this, 0x20)) {
        Free_7f78c0(first);
        At<void*>(this, 0x20) = nullptr;
    }
    if (void* second = At<void*>(this, 0x28)) {
        Free_7f78c0(second);
        At<void*>(this, 0x28) = nullptr;
    }
    // The two stream buffers; the trap is off unless nfsmw_decomp.cfg says
    // `strmtrap`.
    if (void* block = videoBuffer) {
        if (::nfs::StreamTrapOn()) {
            ::nfs::NoteStreamFreed(block, __builtin_return_address(0));
        }
        ::nfs::video::MovieReleaseHook<FreeFn>()(block);
        videoBuffer = nullptr;
    }
    if (void* block = audioBuffer) {
        if (::nfs::StreamTrapOn()) {
            ::nfs::NoteStreamFreed(block, __builtin_return_address(0));
        }
        ::nfs::video::MovieReleaseHook<FreeFn>()(block);
        audioBuffer = nullptr;
    }
    // StreamEntry destruction (0x007F781C) is an empty leaf.
}

int AvPlayer::Unpause() {
    return SetLevel(0x1000u);
}

void* NFS_THISCALL Construct_7f7dcb(void* self,int a,int b,int c,int d) { return AvPlayer::Construct(self,reinterpret_cast<void*>(a),reinterpret_cast<void*>(b),c,d); }
bool NFS_THISCALL IsTimeForDecode_7f81df(void* self) { return static_cast<AvPlayer*>(self)->IsTimeForDecode(); }
int NFS_THISCALL SetLevel_7f7c24(void* self,unsigned level) { return static_cast<AvPlayer*>(self)->SetLevel(level); }
unsigned NFS_THISCALL Submit_7f7bba(void* self,unsigned word) { return static_cast<AvPlayer*>(self)->SubmitEncoded(word); }
int NFS_THISCALL Fetch_7f7c7e(void* self,void* context,void** entry) { return static_cast<AvPlayer*>(self)->FetchStreamEntry(context,entry); }
void NFS_THISCALL Release_7f7da3(void* self,void** entry) { static_cast<AvPlayer*>(self)->ReleaseStreamEntry(entry); }
}
namespace nfs::frontend {
bool NFS_THISCALL IsAudioFinished_7f7c16(void* self) { return static_cast<video::AvPlayer*>(self)->IsAudioFinished(); }
void NFS_THISCALL Destroy_7f7f1e(void* self) { static_cast<video::AvPlayer*>(self)->Destroy(); }
void NFS_THISCALL Nothing_7f781c(void*) {}
}
NFS_BIND_CODE(0x007f7dcb,nfs::video::Construct_7f7dcb);
NFS_DIAGNOSTIC_CODE(0x007f7dcb,nfs::video::Construct_7f7dcb);
NFS_BIND_CODE(0x007f81df,nfs::video::IsTimeForDecode_7f81df);
NFS_DIAGNOSTIC_CODE(0x007f81df,nfs::video::IsTimeForDecode_7f81df);
NFS_BIND_CODE(0x007f7c24,nfs::video::SetLevel_7f7c24);
NFS_DIAGNOSTIC_CODE(0x007f7c24,nfs::video::SetLevel_7f7c24);
NFS_BIND_CODE(0x007f7bba,nfs::video::Submit_7f7bba);
NFS_DIAGNOSTIC_CODE(0x007f7bba,nfs::video::Submit_7f7bba);
NFS_BIND_CODE(0x007f7c7e,nfs::video::Fetch_7f7c7e);
NFS_DIAGNOSTIC_CODE(0x007f7c7e,nfs::video::Fetch_7f7c7e);
NFS_BIND_CODE(0x007f7da3,nfs::video::Release_7f7da3);
NFS_DIAGNOSTIC_CODE(0x007f7da3,nfs::video::Release_7f7da3);
NFS_BIND_CODE(0x007f7c16,nfs::frontend::IsAudioFinished_7f7c16);
NFS_DIAGNOSTIC_CODE(0x007f7c16,nfs::frontend::IsAudioFinished_7f7c16);
NFS_BIND_CODE(0x007f7f1e,nfs::frontend::Destroy_7f7f1e);
NFS_DIAGNOSTIC_CODE(0x007f7f1e,nfs::frontend::Destroy_7f7f1e);
NFS_BIND_ENTRY(0x007f781c,nfs::frontend::Nothing_7f781c);

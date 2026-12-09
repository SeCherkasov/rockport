#include "game/runtime/flow/launch_flags.h"
#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "game/frontend/engine/fengine.h"
#include "game/video/playback/movie_player.h"
#include "game/video/playback/av_player.h"
#include "game/video/playback/movie_texture.h"
#include "game/thread/timers.h"
#include "game/time/clock.h"
#include "game/input/replay/session.h"
#include "game/runtime/frame_time.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend {
void RCMP_PlayerFree(void*);
int NFS_THISCALL SetVolume_7f7c69(void*, int);
int NFS_THISCALL Forward_7f9b09(void*, unsigned);
}
namespace nfs::file { unsigned THREAD_yield(unsigned); }
namespace nfs::video {
namespace {
template<class T> T& At(void* p,unsigned off) {return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+off);}
template<class T> T& Global(unsigned a) {return *reinterpret_cast<T*>(a);}
using AllocateFn=void*(const void*,unsigned,int,int,unsigned);
using FreeFn=void(void*);
struct Construction {
    void* room;
    void* source;
    void* owner;
    int first;
    int second;
    AvPlayer* result;
    bool armed;
};
void ConstructPlayer(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    state.result=AvPlayer::Construct(state.room,state.source,state.owner,state.first,state.second);
    state.armed=false;
}
// Play's original state0 / funclet0x0086FCF0 frees only the unpublished allocation.
void ReleaseUnpublishedPlayer(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.armed) ::nfs::video::MovieReleaseHook<FreeFn>()(state.room);
}
void BroadcastRefusal() {
    void* const registry=NFS_OBJ(publishedFrontendController);
    const unsigned anchor=At<unsigned>(registry,0)+0xd8u;
    if(anchor==0) return;
    for(void* row=*reinterpret_cast<void**>(anchor+8); row!=nullptr; row=At<void*>(row,4)) {
        static_cast<frontend::FEngine*>(At<void*>(registry, 0))->QueueMessage(
            reinterpret_cast<void*>(0xc3960eb9u),
            nullptr,row,reinterpret_cast<void*>(0xffffffffu),nullptr);
    }
}
}
MoviePlayer* MoviePlayer::Current() {
    return Global<MoviePlayer*>(NFS_ADDR(MoviePlayback().player));
}

// The load event and the native cdecl entry share this playback tail. Keep
// the zero EAX on the absent-player path and relay the void target's residue.
// Read the fresh receiver after the ticker call and before publishing the stamp.
void MoviePlayer::PlayCurrent() {
    asm volatile(
        "movl %c[player],%%eax\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "call %P[ticker]\n\t"
        "movl %c[player],%%ecx\n\tmovl %%eax,%c[stamp]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\t"
        "jmp %P[play]\n\t1: ret"
        : : [player] "i"(
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
                &moviePlaybackState
#else
                0x0091cb10u
#endif
            ),
            [stamp] "i"(NFS_AT(data_008F3814)),
            [ticker] "i"(&time::bGetTicker),
            [play] "i"(&PlayEntry)
        : "memory");
}

void NFS_THISCALL MoviePlayer::PlayEntry(MoviePlayer* player) {
    player->Play();
}

// Both native first-frame callers pass this word through to the decoder.
__attribute__((noipa, no_icf)) unsigned MoviePlayer::FirstFrameRequestWord() {
    return 2u;
}

void MoviePlayer::Play() {
    if (Global<unsigned>(NFS_AT(retailSkipMovies)) != 0) {
        BroadcastRefusal();
        return;
    }

    const int first = field_14 != 0 ? 1 : 0;
    const int second = field_15 != 0 ? 0 : 1;

    void* const room = ::nfs::video::MovieAllocationHook<AllocateFn>()(
        reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 0x94u, 0, 0,
        ::nfs::video::MovieMemoryHookState().context);

    AvPlayer* built = nullptr;
    if (room != nullptr) {
        Construction construction{room, reinterpret_cast<unsigned char*>(this)+0x18,
            field_4, first, second, nullptr, true};
        platform::RunWithRuntimeCleanup(ConstructPlayer,ReleaseUnpublishedPlayer,&construction);
        built=construction.result;
    }
    avPlayer = built;

    if (built == nullptr) {
        state = 2u;
        nextState = 2u;
        return;
    }

    const unsigned size =
        ::nfs::game::ReadVideoTimingMode() != 0 ? 0x20u : 0x28u;
    // The field is written here as a word and read below as a pointer
    // (0x00542AC6), so the store goes through StoreWord: the bits are the
    // same, but the compiler no longer has licence to let the read miss it.
    void* const request = reinterpret_cast<void*>(FirstFrameRequestWord());
    ::nfs::StoreWord(this, 0x144, avPlayer->GetFirstFrame(request, size));

    if (field_15 != 0) {
        frontend::SetVolume_7f7c69(avPlayer, reinterpret_cast<int>(field_0));
    }

    ++field_118;
    avPlayer->SetLevel(0u);

    void* const voice = inFlightFrame;
    if (voice == nullptr) {
        BroadcastRefusal();
        return;
    }

    MovieTexture::BindFirstFrame(&MovieTexture::PlaybackRecord(), At<void*>(voice, 4), 0u);

    void* const stamp = NFS_OBJ(bss_0091CB1C);
    if (stamp != nullptr) {
        At<unsigned>(stamp, 0x18) = time::ReadTicker();
    }

    state = 5u;
    nextState = 5u;
    avPlayer->Unpause();
}

void MoviePlayer::Update() {
    // This reentrancy flag is cleared on normal exits only, as in the original.

    if (Global<int>(NFS_AT(bss_0091CC80)) != 0) {
        return;
    }
    Global<int>(NFS_AT(bss_0091CC80)) = 1;

    ::nfs::thread::ServiceTimers();
    file::THREAD_yield(0u);

    bool blocked = true;
    if (avPlayer->IsTimeForDecode() != 0) {
        void* const flying = inFlightFrame;
        if (flying != nullptr) {
            frontend::Forward_7f9b09(avPlayer->decoder, reinterpret_cast<unsigned>(flying));

            AvPlayer* const device=avPlayer;
            unsigned positionBits;
            __builtin_memcpy(&positionBits,&device->decodePosition,sizeof(positionBits));
            inFlightFrame=reinterpret_cast<void*>(device->SubmitEncoded(positionBits));
            blocked = false;
        }
    }

    void* const still = inFlightFrame;
    if (still == nullptr) {
        if (avPlayer->IsAudioFinished() != 0) {
            nextState = 0;
        }
    } else if (!blocked) {
        MovieTexture::Fill(this, &MovieTexture::PlaybackRecord(), At<void*>(still, 0x04));
    }

    Global<int>(NFS_AT(bss_0091CC80)) = 0;
}

void MoviePlayer::FinishState() {
    if (state != 5u) {
        return;
    }

    Update();

    // The flag and the handle share one register in the original; they share
    // one variable here as well; the no-handler path retains the flag value.
    unsigned held = (nextState != 5u) ? 1u : 0u;

    if (::nfs::replay::PlaybackStateWord() != 0u) {
        void* const made = reinterpret_cast<void*>(replay::CurrentSession().Read(4u,8u));
        if (made != nullptr && held == 0u && nextState != 0u) {
            do {
                Update();
            } while (nextState != 0u);
        }
        held = reinterpret_cast<unsigned>(made);
    }

    replay::CurrentSession().Record(held, 4, 8u);

    if (held == 0u) {
        return;
    }

    state = nextState;

    void* const shell = NFS_OBJ(publishedFrontendController);
    const unsigned head = Global<unsigned>(reinterpret_cast<unsigned>(shell)) +
                          0xd8u;
    if (head != 0u) {
        void* node = Global<void*>(head + 8u);
        while (node != nullptr) {
            Global<frontend::FEngine*>(reinterpret_cast<unsigned>(shell))->QueueMessage(
                reinterpret_cast<void*>(0xc3960eb9u), nullptr,
                node,reinterpret_cast<void*>(0xffffffffu),nullptr);
            node = At<void*>(node, 0x4);
        }
    }

    // 0x004AF1E0 is an empty leaf in our runtime.
    audio::SoundChannelFlags::Apply(0u, 1, reinterpret_cast<void*>(NFS_AT(rdata_0089E3DC)));

    AvPlayer* const movie = avPlayer;
    if (movie != nullptr) {
        movie->Destroy();
        ::nfs::video::MovieReleaseHook<FreeFn>()(movie);
    }
    avPlayer = nullptr;

    frontend::RCMP_PlayerFree(NFS_OBJ(bss_0091CB18));
    NFS_OBJ(bss_0091CB18) = nullptr;

    field_124 = 0;
    field_128 = 1;
    field_129 = 0;
    field_12c = 0;
    field_130 = 0;
    field_134 = 0;
    field_138 = 0;
    field_13c = 0;
}

}  // namespace nfs::video
namespace nfs::frontend {
void NFS_THISCALL MoviePlayer_UpdateFunction(void* self) { static_cast<video::MoviePlayer*>(self)->Update(); }
void NFS_THISCALL FinishMovieState_542c50(void* self) { static_cast<video::MoviePlayer*>(self)->FinishState(); }
}
NFS_BIND_CODE(0x006caf50, nfs::video::MoviePlayer::FirstFrameRequestWord);
NFS_DIAGNOSTIC_CODE(0x006caf50, nfs::video::MoviePlayer::FirstFrameRequestWord);
NFS_BIND_CODE(0x0054f2f0,nfs::video::MoviePlayer::PlayCurrent);
NFS_DIAGNOSTIC_CODE(0x0054f2f0,nfs::video::MoviePlayer::PlayCurrent);
NFS_BIND_CODE(0x00542a40,nfs::video::MoviePlayer::PlayEntry);
NFS_DIAGNOSTIC_CODE(0x00542a40,nfs::video::MoviePlayer::PlayEntry);
NFS_BIND_CODE(0x00525f70,nfs::frontend::MoviePlayer_UpdateFunction);
NFS_DIAGNOSTIC_CODE(0x00525f70,nfs::frontend::MoviePlayer_UpdateFunction);
NFS_BIND_CODE(0x00542c50,nfs::frontend::FinishMovieState_542c50);
NFS_DIAGNOSTIC_CODE(0x00542c50,nfs::frontend::FinishMovieState_542c50);

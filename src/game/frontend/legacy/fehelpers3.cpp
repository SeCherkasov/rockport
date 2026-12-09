#include "game/sim/cinematic_storage.h"
#include "game/frontend/input/joy_input.h"
#include "game/memory/runtime_memory.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/world/streaming/track_streamer_memory_queries.h"
#include "game/world/streaming/track_streamer_user_memory.h"
#include "game/thread/thread_handle.h"
#include "game/thread/system_mutex.h"
#include "game/message/queues/actionqueue.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/video/playback/movie_player.h"
#include "game/video/playback/av_player.h"
#include "game/runtime/frame_time.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089ccb8.h"
#include "game/frontend/legacy/frontend_thread_worker.h"
#include "game/frontend/input/input_event_table.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
bool BlendJunkmanTuning_67c570(void* handle, float* out);;
using BlendJunkmanTuning_67c570Fn = bool(void* handle, float* out);;
}  // namespace nfs::attrib


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}  // namespace nfs::file
namespace nfs::frontend {
void NFS_THISCALL Reset_642d70(void* self);
void* NFS_THISCALL Counterpart_592410(void* self, const void* key);
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl



// Clear, Delete, Destroy, Flush and others, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::frontend



namespace nfs::frontend {
// 0x0056FD30, 37 bytes. Both slot pools held at 0x91CF9C and 0x91CFA0 are
// deleted (0x466330, cdecl, one word each; one `add esp,0x8`); only the

// 0x005247A0, 34 bytes. The action queue held at the object's +0x0, if
// any, is flushed (0x642D70, thiscall); then the first word of each of
// the sixteen event records is cleared. Thiscall, no stack words, `ret`.
void NFS_THISCALL Flush_5247a0(void* self) {
    void* const queue = At<void*>(self, 0x0);
    if (queue != nullptr) {
        reinterpret_cast<::nfs::message::ActionQueue*>(queue)->Reset();
    }
    auto* const events = ::nfs::Opaque(&FrontendInputEvents()[0]);
    for (unsigned i = 0; i < ::nfs::Opaque(kFrontendInputEventCount); ++i) {
        events[i].slotValues[0] = 0;
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00525760, 42 bytes. The object held at 0x9885C8, when there is one,
// gets its slot +0x30 (thiscall, no words); then the sound channel flags
// are set with (1, 0x10, 0x89CC18). Cdecl, no arguments.
void Pause_525760() {
    using PlainFn = void NFS_THISCALL(void* self);
    void* const object = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (object != nullptr) {
        Slot<PlainFn>(object, 0x30)(object);
    }
    ::nfs::audio::SoundChannelFlags::Apply(
        1, 0x10, reinterpret_cast<const char*>(NFS_AT(rdata_0089CC18)));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
using Plain525790Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00525790. Resumes after an error screen: applies (0, 0x10, 0x0089CC18),
// then calls slot 0x34 of the object at 0x009885C8 when there is one. With the flag
// set, the action queue at *0x0091CAD0 is flushed (0x00642D70) when there
// is one, and slot zero of the sixteen event records is cleared in table order.
// ecx is not read. stdcall, `ret 0x4`.
void NFS_THISCALL Resume_525790(void* /*self*/, unsigned char flush) {
    ::nfs::audio::SoundChannelFlags::Apply(
        0, 0x10, reinterpret_cast<const void*>(NFS_AT(rdata_0089CC18)));
    void* const listener = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (listener != nullptr) {
        Slot<Plain525790Fn>(listener, 0x34)(listener);
    }
    if (flush == 0) {
        return;
    }
    void* const queue = ::nfs::frontend::CurrentJoyInputSlot()->queue;
    if (queue != nullptr) {
        reinterpret_cast<::nfs::message::ActionQueue*>(queue)->Reset();
    }
    auto* const events = ::nfs::Opaque(&FrontendInputEvents()[0]);
    for (unsigned i = 0; i < ::nfs::Opaque(kFrontendInputEventCount); ++i) {
        ::nfs::Opaque(events + i)->slotValues[0] = 0;
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00525E60, 131 bytes. The object at +0x140 (null skipped) is torn down
// by 0x007F7F1E (thiscall, no words) and freed through the function held
// at 0x00909E58 (cdecl, one word); +0x140 cleared. The block at 0x0091CB18
// goes back to the track streamer 0x009AA9D0 (FreeUserMemory 0x007283D0,
// `ret 0x4`) when 0x009AA208 is set, the block is non-null and
// IsUserMemory (0x00723A50, `ret 0x4`) says so; otherwise to Heap_Free
// (0x004655F0, cdecl) -- with the streamer off even a null block, with it
// on a null block is not freed at all. The holder is cleared and 0x006DD1D0
// (cdecl, no words) is tail-jumped; its eax passes. thiscall, no stack
// words, `ret`.
using Release525e60Fn = void(void* object);
using Heap525e60Fn = void(void* block);
using After525e60Fn = unsigned();

unsigned NFS_THISCALL Release_525e60(void* self) {
    auto* moviePlayer = static_cast<video::MoviePlayer*>(self);
    video::AvPlayer* const object = moviePlayer->avPlayer;
    if (object != nullptr) {
        object->Destroy();
        ::nfs::video::MovieReleaseHook<Release525e60Fn>()(object);
    }
    moviePlayer->avPlayer = nullptr;
    void* const block = NFS_OBJ(bss_0091CB18);
    void* const streamer = &::nfs::world::TrackStreamer::Current();
    if (Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_838)) == 0u) {
        ::nfs::Named<Heap525e60Fn>(&::nfs::memory::HeapFree)(block);
    } else if (block != nullptr) {
        if (::nfs::world::TrackUserMemoryContains(
                streamer, reinterpret_cast<unsigned>(block)) != 0u) {
            ::nfs::world::ReleaseTrackUserMemory(streamer, block);
        } else {
            ::nfs::Named<Heap525e60Fn>(&::nfs::memory::HeapFree)(block);
        }
    }
    NFS_OBJ(bss_0091CB18) = nullptr;
    return ::nfs::CodeAt<After525e60Fn>(0x006dd1d0u)();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00525F40, 46 bytes. Asks the movie player (+0x140) for its first
// frame (RCMP::AV_PLAYER::GetFirstFrame 0x007F7FCD, thiscall, `ret 0x8`)
// with the first-frame request word (0x006CAF50, cdecl, no words) and a
// size of 0x20 when GetVideoMode (0x00653F60) answers non-zero, 0x28
// otherwise; the size is pushed first and outlives the request-word call. The
// frame goes to +0x144. thiscall, bare `ret`.
using Ask525f40Fn = unsigned ();

void NFS_THISCALL GetFirstFrame_525f40(void* self) {
    const int size =
        ::nfs::game::ReadVideoTimingMode() != 0 ? 0x20 : 0x28;
    const unsigned request = video::MoviePlayer::FirstFrameRequestWord();
    auto* moviePlayer = static_cast<video::MoviePlayer*>(self);
    StoreWord(&moviePlayer->inFlightFrame, 0, moviePlayer->avPlayer->GetFirstFrame(
        reinterpret_cast<void*>(request), static_cast<unsigned>(size)));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00526050, 38 bytes. The heap block at +0x4, when there is one, goes
// back to the heap (0x4655F0, cdecl) and the field is cleared; the global
// 0x91CB1C is cleared either way. Callers (0x0057E3D5 and two more) drop
// eax. Thiscall, no stack words, `ret`.
void NFS_THISCALL Clear_526050(void* self) {
    using HeapFreeFn = void(void* block);
    void* const block = At<void*>(self, 0x4);
    if (block != nullptr) {
        ::nfs::Named<HeapFreeFn>(&::nfs::memory::HeapFree)(block);
        At<void*>(self, 0x4) = nullptr;
    }
    Global<unsigned>(NFS_AT(bss_0091CB1C)) = 0;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005263B0, 39 bytes. Slot 5 of 0x89CCB8, the deleting destructor: the
// table 0x89CCB8 is stored, the mutex at +0x4 destroyed (0x7EC1B2,
// thiscall) and, with bit 0 of the flags, the block freed (0x652B00,
// cdecl, one word). Answers the object. Thiscall, one word, `ret 0x4`.
void* NFS_THISCALL Delete_5263b0(void* self, unsigned flags) {
    auto* const obj = static_cast<Class_0089CCB8*>(self);
    using PlainFn = void NFS_THISCALL(void* self);
    using FreeFn = void*(void* block);
    obj->field_0 = NFS_AT(rdata_0089CCB8);
    ::nfs::thread::SystemMutex::Destroy(static_cast<unsigned char*>(self) +
                                        0x4);
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// 0x00652B00: a five-byte `jmp 0x7C7250` onto the CRT free; the original
// calls it cdecl with one word and clears it itself.
using FreeFn = void(void* block);

}  // namespace

// 0x005264E0, 34 bytes. Slot 5 of 0x89CCE0: waits for the thread at +0x14
// with no timeout (0x7EC413, cdecl, two words), frees the block at +0x10
// (0x652B10, the CRT relay; one `add esp,0xc` for all three words) and
// clears the byte +0x24. The stack word is never read. Thiscall, one
// stack word, `ret 0x4`.
void NFS_THISCALL Stop_5264e0(void* self, unsigned /*unused*/) {
    auto* const obj = static_cast<FrontendThreadWorker*>(self);
    ::nfs::thread::ThreadHandle::WaitStopped(
        static_cast<unsigned char*>(self) + 0x14, 0);
    ::nfs::memory::runtime::Release(At<void*>(self, 0x10));
    obj->field_24 = 0;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005265C0, 44 bytes. Thread entry handed to 0x7EC44F by 0x00526580:
// yields (THREAD_yield 0x7EC298 with 1) until the byte at +0x24 is set,
// then calls the job's function at +0x8 with the job itself (cdecl, one
// word) and answers 0. Cdecl, one argument, `ret`.
int RunJob_5265c0(void* job) {
    using YieldFn = unsigned(unsigned milliseconds);
    using JobFn = void(void* job);
    while (At<unsigned char>(job, 0x24) == 0) {
        ::nfs::Named<YieldFn>(&::nfs::file::THREAD_yield)(1u);
    }
    At<JobFn*>(job, 0x8)(job);
    return 0;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {// 0x00652B00 and 0x00652AD0: jumps to the CRT free and allocator, cdecl.
using Free5334f0Fn = void* (void* block);

}  // namespace

// 0x00526630, 48 bytes. Scalar deleting destructor: clears the global
// [0x0091CB20] first, frees the block at +0x34 and, with bit 0 of the
// flags, the object itself (0x00652B00, the CRT free). Answers the object.
// thiscall, `ret 0x4`.
void* NFS_THISCALL Delete_526630(void* self, unsigned flags) {
    NFS_OBJ(bss_0091CB20, .field_00) = nullptr;
    ::nfs::memory::runtime::Release(At<void*>(self, 0x34));
    if ((flags & 1) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005247a0, nfs::frontend::Flush_5247a0);
NFS_DIAGNOSTIC_CODE(0x005247a0, nfs::frontend::Flush_5247a0);
NFS_BIND_CODE(0x00525760, nfs::frontend::Pause_525760);
NFS_DIAGNOSTIC_CODE(0x00525760, nfs::frontend::Pause_525760);
NFS_BIND_CODE(0x00525790, nfs::frontend::Resume_525790);
NFS_DIAGNOSTIC_CODE(0x00525790, nfs::frontend::Resume_525790);
NFS_BIND_CODE(0x00525e60, nfs::frontend::Release_525e60);
NFS_DIAGNOSTIC_CODE(0x00525e60, nfs::frontend::Release_525e60);
NFS_BIND_CODE(0x00525f40, nfs::frontend::GetFirstFrame_525f40);
NFS_DIAGNOSTIC_CODE(0x00525f40, nfs::frontend::GetFirstFrame_525f40);
NFS_BIND_CODE(0x00526050, nfs::frontend::Clear_526050);
NFS_DIAGNOSTIC_CODE(0x00526050, nfs::frontend::Clear_526050);
NFS_BIND_CODE(0x005263b0, nfs::frontend::Delete_5263b0);
NFS_DIAGNOSTIC_CODE(0x005263b0, nfs::frontend::Delete_5263b0);
NFS_BIND_CODE(0x005264e0, nfs::frontend::Stop_5264e0);
NFS_DIAGNOSTIC_CODE(0x005264e0, nfs::frontend::Stop_5264e0);
NFS_BIND_CODE(0x005265c0, nfs::frontend::RunJob_5265c0);
NFS_DIAGNOSTIC_CODE(0x005265c0, nfs::frontend::RunJob_5265c0);
NFS_BIND_CODE(0x00526630, nfs::frontend::Delete_526630);
NFS_DIAGNOSTIC_CODE(0x00526630, nfs::frontend::Delete_526630);

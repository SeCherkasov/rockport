#include "game/video/playback/movie_playback_state.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/feanytutorialscreen.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL Release_525e60(void* self);;
using Release_525e60Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::frontend
namespace nfs::net {
unsigned NFS_THISCALL ClearBlock_78b7d0(void* self);;
using ClearBlock_78b7d0Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);

void Leave_542940();
void NFS_THISCALL StepTimedEntries_54f350(void* self, unsigned key);
void* NFS_THISCALL ConstructSliderRow_592170(void* self, const char* screen, const char* label, const char* sliderName, unsigned char end, unsigned char hasHandle, unsigned char first, unsigned char second);
}  // namespace nfs::frontend
namespace nfs::sweep04 {
void NFS_THISCALL ResetTableUsingSingleton_795060(void* self);
}  // namespace nfs::sweep04



// Abandon, Construct, Create, Destroy and others, zFe.obj.

namespace nfs::frontend {

void NFS_THISCALL InitClock_517610(void* self);

}  // namespace nfs::frontend

namespace nfs::sweep48 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x00525E60 answers in eax; the named seat drops it.
using Self525e60Fn = unsigned NFS_THISCALL(void* self);
                             // ret
using OperatorDeleteFn = int (void* block);

inline void Delete(void* block) {
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00559820 -- answer whether the message may go on. Only kind 7 is handled;
// anything else answers true and changes nothing. Kind 7 winds the clock down,
// releases ds:0x0091CB10 and flushes 0x009AA9D0 exactly as 0x0054F310 does,
// then answers false. The original calls 0x00731160 here rather than leaving
// by `jmp`, so the answer is a plain zero and not that call's.
// ---------------------------------------------------------------------
bool NFS_STDCALL Filter_559820(void* message) {
    if (At<unsigned>(message, 0x18) != 7) {
        return true;
    }

    void* owned = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (owned != nullptr) {
        ::nfs::frontend::InitClock_517610(owned);
        owned = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    }
    Global<unsigned>(NFS_AT(data_008F3814)) = 0xffffffffu;
    if (owned != nullptr) {
        ::nfs::Named<::nfs::frontend::Release_525e60Fn>(&::nfs::frontend::Release_525e60)(owned);
        Delete(owned);
        Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) = nullptr;
    }
    ::nfs::world::RefreshTrackLoading(&::nfs::world::TrackStreamer::Current());
    return false;
}

}  // namespace nfs::sweep48

namespace nfs::memory {

// Already ours (memory/heap.cpp).
void HeapFree(void* block);

}  // namespace nfs::memory

namespace nfs::sweep18 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x00559880 (ret 0x10). Forward the message to the sub-object at +0x2C, then
// on three of them: unless the world has passed stage 0x0F and the meter at
// 0x008F3814 reads above the limit at 0x0089B5E4, copy the flag byte off the
// object at 0x0091CB10, release the block at +0x2C+4, and run the shared
// finish at 0x00542940.
void NFS_THISCALL Handle_559880(void* self, unsigned message,
                                unsigned /*first*/, unsigned /*second*/,
                                unsigned /*third*/) {
    unsigned char* const view = Bytes(self, 0x2c);
    ::nfs::Named<void NFS_THISCALL(void*, unsigned)>(&::nfs::frontend::StepTimedEntries_54f350)(view, message);
    if (message != 0x406415e3u && message != 0xb5af2461u) {
        if (message == 0xc3960eb9u) {
            ::nfs::Named<void()>(&::nfs::frontend::Leave_542940)();
        }
        return;
    }
    if (At<unsigned char>(At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10), 0xb0) >
        0x0fu) {
        // 0x00462430 is ours -- frontend/elapsedreading.cpp,
        // SecondsSinceReading. It ends on `fmulp`, so the answer sits in
        // st(0) at full width; `long double` here keeps the comparison below
        // reading what the original compared, and the argument is the reading
        // word rather than a pointer to it.
        const long double measured =
            ::nfs::Named<long double(unsigned)>(&::nfs::frontend::SecondsSinceReading)(
                Global<unsigned>(NFS_AT(data_008F3814)));
        if (!(measured > NFS_OBJ(rdata_0089B5E4, .field_00))) {
            return;
        }
    }
    void* const owner = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    if (owner != nullptr) {
        At<unsigned char>(view, 0x1d) =
            At<unsigned char>(owner, 0x129) != 0 ? 1 : 0;
        void* const block = At<void*>(view, 0x04);
        if (block != nullptr) {
            ::nfs::memory::HeapFree(block);
            At<void*>(view, 0x04) = nullptr;
        }
    }
    ::nfs::Named<void()>(&::nfs::frontend::Leave_542940)();
}
// 0x00559920 (ret 0x10). The sibling of the above, one sub-object lower
// (+0x3C) and with a different finish: 0x005258B0 always, plus one broadcast
// through 0x00516BE0 on the two "screen is done" messages.
void NFS_THISCALL Handle_559920(void* self, unsigned message,
                                unsigned /*first*/, unsigned /*second*/,
                                unsigned /*third*/) {
    static_cast<::nfs::frontend::FEAnyTutorialScreen*>(self)->HandleMessage(message);
}

}  // namespace nfs::sweep18

namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::frontend

NFS_BIND_CODE(0x00559820, nfs::sweep48::Filter_559820);
NFS_DIAGNOSTIC_CODE(0x00559820, nfs::sweep48::Filter_559820);
NFS_BIND_CODE(0x00559880, nfs::sweep18::Handle_559880);
NFS_DIAGNOSTIC_CODE(0x00559880, nfs::sweep18::Handle_559880);
NFS_BIND_CODE(0x00559920, nfs::sweep18::Handle_559920);
NFS_DIAGNOSTIC_CODE(0x00559920, nfs::sweep18::Handle_559920);

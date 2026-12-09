#include "game/audio/original_data/speech_dispatch_slots.h"
#include "game/audio/speech/speech_event_list.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/state/audio_feature_gates.h"
// 0x006FEF90 -- one request put to the session, and the code it comes back
// with.

#include "game/audio/queues/channel_queue.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Guarded_831a2a(void* first, void* second);
}  // namespace nfs::audio



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* const* VtableOf(void* self) {
    return *static_cast<void* const* const*>(self);
}

// 0x004B1D60 -- thiscall, one stack argument, `ret 0x4`.
using DescribeFn = void* NFS_THISCALL(void* request, unsigned which);

// 0x00831A2A -- cdecl, two arguments, bare `ret`: the code the attempt
// answers with, below nought when it did not go through.
using AttemptFn = int(void* subject, void* description);

// 0x0083196B -- thiscall, one stack argument, `ret 0x4`: what is done once
// before the attempt is made a second time.
using PrepareFn = void NFS_THISCALL(void* subject, void* first);

// Slot 0x38 of the object behind 0x00992230: the state both checks are put
// to. The vtable is read again for the second call because the original reads
// it again, and between them stands foreign code.
using StateFn = void* NFS_THISCALL(void* owner);

void* State() {
    void* const owner = NFS_OBJ(bss_00992230);
    return reinterpret_cast<StateFn*>(VtableOf(owner)[14])(owner);
}

constexpr int kRefused = -2;
constexpr int kNoState = -5;

}  // namespace

// 0x006FEF90, cdecl with two stack arguments, bare `ret`.
//
// Three ways of refusing outright, all of them -2: the word at 0x008F8700 is
// down, the word at 0x00992234 stands at three, or the caller named no
// request at all.
//
// Otherwise the attempt is made; a code below nought has it prepared and made
// once more, and the second code is the one that counts. The request is then
// published at 0x0099225C and the state asked two questions -- the first
// refuses with -5, and the second is asked only when the caller's flag is
// down. Its byte is kept on the request at +0x38 whether it passes or not,
// and a byte of nought turns the whole thing into a refusal after all.
int JoinSession_6fef90(void* request, unsigned char quietly) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0) {
        return kRefused;
    }
    if (::nfs::audio::SpeechManagerPhase() == 3) {
        return kRefused;
    }
    if (request == nullptr) {
        return kRefused;
    }

    int code = ::nfs::Named<AttemptFn>(&::nfs::audio::Guarded_831a2a)(
        At<void*>(request, 0x4),
        ::nfs::CodeAt<DescribeFn>(0x004b1d60u)(request, 0));

    if (code < 0) {
        ::nfs::audio::MessageBankDirectoryLookup::FindFunctionLocked(At<void*>(request, 0x4),
                                              At<void*>(request, 0x0));
        code = ::nfs::Named<AttemptFn>(&::nfs::audio::Guarded_831a2a)(
            At<void*>(request, 0x4),
            ::nfs::CodeAt<DescribeFn>(0x004b1d60u)(request, 0));
    }

    NFS_OBJ(publishedSpeechRegistry) = request;

    if (::nfs::audio::AudioChannelQueue::Drain(reinterpret_cast<unsigned>(State())) == 0) {
        return kNoState;
    }
    if (quietly != 0) {
        return code;
    }

    const unsigned char settled =
        static_cast<unsigned char>(::nfs::audio::AudioRuntimeSession::ServiceChannel(
            reinterpret_cast<unsigned>(State())));
    At<unsigned char>(request, 0x38) = settled;
    if (settled != 0) {
        return code;
    }
    return kRefused;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006fef90, nfs::attrib::JoinSession_6fef90);
NFS_DIAGNOSTIC_CODE(0x006fef90, nfs::attrib::JoinSession_6fef90);

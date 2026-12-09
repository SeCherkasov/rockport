#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
int JoinSession_6fef90(void* request, unsigned char quietly);
}  // namespace nfs::attrib
namespace nfs::audio {
int Call_4b1c90();
void ReleaseFromGlobal_4b1ce0(void* block);
void* NFS_THISCALL BlockAt40_4b1d60(void* self, unsigned* size);
}  // namespace nfs::audio
namespace nfs::sweep28 {
bool DecodeRange_701540(int value, unsigned* out);
}  // namespace nfs::sweep28



// 0x007051D0, 299 bytes, cdecl, bare `ret` -- the deepest incoming frame slot
// the body reads is `[esp+0x1c]` at 0x00705223, which with `sub esp,0xc` and
// the three words of the exception frame above it is the first argument and
// the only one. The answer is a byte in al: `sete al` at 0x007052D7 on the
// taken path, `xor al,al` on all four refusals. The database found this body
// by padding alone and knows no caller.
//
// Four gates before anything is built:
//   * 0x008F8700, the pursuit-bank flag (0x007051EF);
//   * the world at 0x00911FA8 and its member at +0x24 (0x007051FC, 0x00705207);
//   * that member's float at +0x04 against the cell at 0x00890968, which holds
//     0.0f. The mask is 0x44 -- C3 and C2 -- and of the four outcomes only
//     "equal" leaves an odd number of bits standing, so PF is clear for
//     "equal" alone; `jnp` at 0x0070521D therefore takes the refusal exactly
//     when the float IS zero, and a not-a-number carries on. `== 0.0f` is
//     false on a not-a-number in C++ too, so the test is written plainly;
//   * 0x00701540, which splits the argument into a pair of masks and refuses
//     anything outside 0x0A..0x69. `lea eax,[esp+0x4]` at 0x0070522B is the
//     ADDRESS of a two-word local, the out-parameter, not a field read; the
//     two words are read back at 0x007052AA and 0x007052AE.
//
// The request itself is a block from 0x004B1C90 -- whose two pushed words,
// 0x40 and 8, that body never reads: it takes no frame slot at all, so the
// call here carries none -- brought to life by 0x004B1C00 and stamped with
// four fields: the vtable 0x00901F64, the owner 0x0099262C, 0xCC at +0x08 and
// zero at +0x0C. 0x004B1D60 answers the block's own payload at +0x40, and the
// decoded pair is written there.
//
// 0x006FEF90 then joins the session quietly (its second word is 1), the
// request is unregistered by 0x004CCAB0 and given back by 0x004B1CE0, and the
// answer is whether the join code came out zero.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0087FA4F, the
// fs:0 link and the trylevel writes at 0x00705250 and 0x00705269 -- is not
// reproduced.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The cell, not the value: 0x00890968 is read as a float where it stands.
float Constant(unsigned address) { return Global<const float>(address); }

// 0x00701540, ours since audio/decoderange.cpp: cdecl, two words.
using DecodeFn = bool(int value, unsigned* out);

// 0x004B1C90, ours since audio/streamleaves.cpp: cdecl, and it reads no
// argument of its own.
using TakeBlockFn = int();

// 0x004B1D60, ours since audio/blockat40.cpp: thiscall, `ret 0x4`.
using PayloadFn = void* NFS_THISCALL(void* self, unsigned* size);

// 0x006FEF90, ours since attrib/sessionjoin.cpp: cdecl, two words.
using JoinFn = int(void* request, unsigned char quietly);

// 0x004B1CE0, ours since audio/streamleaves.cpp: cdecl, one word.
using ReleaseFn = void(void* block);

}  // namespace

bool PostRangeRequest_7051d0(int value) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0u) {
        return false;
    }

    void* const world = NFS_OBJ(bss_00911FA8, .field_00);
    if (world == nullptr) {
        return false;
    }

    void* const member = At<void*>(world, 0x24);
    if (member == nullptr) {
        return false;
    }
    if (At<float>(member, 0x4) == Constant(NFS_AT(sharedFloatZero))) {
        return false;
    }

    unsigned decoded[2];
    if (!::nfs::Named<DecodeFn>(&::nfs::sweep28::DecodeRange_701540)(value, decoded)) {
        return false;
    }

    const int block = ::nfs::Named<TakeBlockFn>(&::nfs::audio::Call_4b1c90)();
    void* request = nullptr;
    if (block != 0) {
        request = ::nfs::audio::ScheduledSpeechEvent::Initialize(
            reinterpret_cast<void*>(block));
    }
    if (request == nullptr) {
        return false;
    }

    At<unsigned>(request, 0x0) = ::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::CellCall);
    At<unsigned>(request, 0x4) = NFS_AT(bss_0099262C);
    At<unsigned>(request, 0xc) = 0u;
    At<unsigned>(request, 0x8) = 0xccu;

    void* const payload =
        ::nfs::Named<PayloadFn>(&::nfs::audio::BlockAt40_4b1d60)(request, nullptr);
    At<unsigned>(payload, 0x0) = decoded[0];
    At<unsigned>(payload, 0x4) = decoded[1];

    const int code = ::nfs::Named<JoinFn>(&::nfs::attrib::JoinSession_6fef90)(request, 1u);

    ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(request);
    ::nfs::Named<ReleaseFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(request);

    return code == 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007051d0, nfs::audio::PostRangeRequest_7051d0);
NFS_DIAGNOSTIC_CODE(0x007051d0, nfs::audio::PostRangeRequest_7051d0);

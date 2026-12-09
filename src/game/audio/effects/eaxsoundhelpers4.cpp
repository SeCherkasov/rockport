#include "game/audio/legacy/cpathline.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/effects/eaxsnd8wrapper.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_REGPARM3 parsechunks(void* stream);
int Snd_System_ReInit();
int Start_81c4b0(int first, int second, int third, int fourth);
}  // namespace nfs::audio
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory


// Close, Closest, Position, Push and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004BA2C0, 78 bytes. Resets a path line and adds its first stage: the
// words +0x0, +0x6C, +0x70, +0x74 and byte +0x78 are cleared, and six
// entries of four parallel word arrays (+0x4, +0x1C, +0x34, +0x54) and one
// byte array (+0x4C). The stage is added (cPathLine::AddStage 0x004B0040,
// thiscall `ret 0x10`) with the three arguments and a zero, and +0x74 then
// gets the first argument. Thiscall, `ret 0xc`.
void NFS_THISCALL Reset_4ba2c0(void* self, unsigned first, unsigned second,
                               unsigned third) {
    At<unsigned>(self, 0x74) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x70) = 0;
    At<unsigned>(self, 0x6c) = 0;
    for (unsigned i = 0; i < 6; ++i) {
        At<unsigned>(self, 0x1c + i * 4) = 0;
        At<unsigned>(self, 0x34 + i * 4) = 0;
        At<unsigned>(self, 0x4 + i * 4) = 0;
        At<unsigned char>(self, 0x4c + i) = 0;
        At<unsigned>(self, 0x54 + i * 4) = 0;
    }
    At<unsigned char>(self, 0x78) = 0;
    ::nfs::audio::cPathLine::AddStage(self, __builtin_bit_cast(float, first), __builtin_bit_cast(float, second), __builtin_bit_cast(int, third), 0);
    At<unsigned>(self, 0x74) = first;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using ClosestFn_4ba5c0 = unsigned(void* car, unsigned char flag, int* out);

}  // namespace

// 0x004BA5C0, 21 bytes. Asks 0x004B0790 (cdecl) for the closest player
// car with flag zero into a local word it never reads; eax is the
// callee's. Cdecl, `ret`.
unsigned Closest_4ba5c0(void* car) {
    int local;
    return ::nfs::CodeAt<ClosestFn_4ba5c0>(0x004b0790u)(car, 0, &local);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004BA680, 53 bytes. With 0x008F86F8 clear, clear 0x008F8704,
// 0x008F8700 and 0x008F86FC and answer 0. Otherwise store the word at
// +0x24 of the object at +0x24 of 0x00911FA8 into +0x14, select it
// (0x004B0AF0, stdcall, `ret 0x4`) and tail-jump to the sound re-init
// (0x0081B841, cdecl), whose answer is returned. thiscall, bare `ret`.
using Reinit4ba680SelectFn = int NFS_STDCALL(int mode);
using Reinit4ba680Fn = int();

int NFS_THISCALL Reinit_4ba680(void* self) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u) {
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0u;
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0u;
        return 0;
    }
    const int mode =
        At<int>(At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24), 0x24);
    At<int>(self, 0x14) = mode;
    ::nfs::CodeAt<Reinit4ba680SelectFn>(0x004b0af0u)(mode);
    return ::nfs::Named<Reinit4ba680Fn>(&::nfs::audio::Snd_System_ReInit)();
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004BA6F0, 60 bytes. Sets the value at +0x14: with the sound flag at
// 0x008F86F8 clear the three globals 0x008F8704, 0x008F8700, 0x008F86FC
// are zeroed and the argument answered as is; otherwise +0x14 takes the
// argument, 0x004B0AF0 (thiscall, `ret 0x4`) is told it, and +0x14 is
// read back as the answer. Thiscall, `ret 0x4`.
using Set4ba6f0ApplyFn = void NFS_THISCALL(void* self, int value);

int NFS_THISCALL Set_4ba6f0(void* self, int value) {
    auto* const obj = static_cast<nfs::audio::EAXSND8Wrapper*>(self);
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0;
        return value;
    }
    obj->field_14 = value;
    ::nfs::CodeAt<Set4ba6f0ApplyFn>(0x004b0af0u)(self, value);
    return obj->field_14;
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {

// --- 0x004BADF0 ------------------------------------------------------------

// 0x007EDA45 -- cdecl, one argument, `ret`.
using MeasureFn = int(void* handle);

// 0x004B27D0 -- the object arrives in eax and nowhere else (`mov esi,eax` is
// its first instruction after the pushes) and the answer is 0 or 1 in eax.
// GCC's regparm(3) hands the first integer argument in eax, which is exactly
// this.
using PumpFn = int NFS_REGPARM3(void* self);

// 0x004B2A30 and 0x004BAEC0 -- cdecl, two arguments, `ret`; both answer in eax
// and this function passes that answer straight out.
using StageFn = int(void* self, int index);

// 0x007EC1BD and 0x007EC1C8 -- eleven bytes each, `add ecx,4; push ecx;
// call ds:[...]`, so thiscall wrappers over Enter/LeaveCriticalSection that
// step four bytes past what they are given.
using SectionLockFn = void NFS_THISCALL(void* section);

}  // namespace

// ---------------------------------------------------------------------------
// 0x004BADF0 -- advance the stage the object at +0x6C describes and decide
// whether the step it just finished was the last one.
//
// cdecl, three stack arguments, `ret`; only the third is read. The shape comes
// from the two places it is used: one call pushes two zeros under the object,
// and one hands its address to the thread starter at 0x007EDABB, which is what
// gives it the three-argument signature it never uses in full.
//
// Every path ends on a call whose answer stays in eax and is passed straight
// out by the `ret` behind it, and the caller at 0x004BB15C does the same with
// what it gets. Declared `int` for that reason rather than `void`.
//
// The byte at 0x00911F94 is raised on entry and never lowered here.
//
// How far the step went is read one of two ways. When the stage kind at +0x10
// is 1, it is the object's own +0x188 and the step counts as finished once
// +0x180 has caught up with the stage's limit at +0x11C. Otherwise it is
// whatever 0x007EDA45 reports for the handle at +0x184, and the step counts as
// finished once that report stops falling short of +0x188. Both comparisons
// are signed, which is what `setge` and `setl` say.
//
// Either way the amount is added to +0x180 and +0x64 before the pump runs.
int readcallback(int, int, void* self) {
    NFS_OBJ(bss_00911F94, .field_00) = 1;

    void* const stage = At<void*>(self, 0x6c);

    int amount;
    bool arrived;
    if (At<int>(stage, 0x10) == 1) {
        amount = At<int>(self, 0x188);
        arrived = At<int>(self, 0x180) + amount >= At<int>(stage, 0x11c);
    } else {
        amount = ::nfs::CodeAt<MeasureFn>(0x007eda45u)(At<void*>(self, 0x184));
        arrived = amount < At<int>(self, 0x188);
    }

    At<int>(self, 0x180) += amount;
    At<int>(self, 0x64) += amount;

    const int busy = ::nfs::Named<PumpFn>(&::nfs::audio::parsechunks)(self);

    if (At<int>(stage, 0x04) == 4) {
        return ::nfs::CodeAt<StageFn>(0x004b2a30u)(self, At<int>(self, 0x4c));
    }

    if (!arrived && busy == 0) {
        return ::nfs::CodeAt<StageFn>(0x004baec0u)(self, At<int>(self, 0x4c) - 1);
    }

    void* const section = static_cast<unsigned char*>(self) + 4;
    ::nfs::thread::SystemMutex::Lock(section);
    if (At<int>(stage, 0x04) != 4) {
        At<int>(stage, 0x04) = 3;
    }
    ::nfs::thread::SystemMutex::Unlock(section);

    return ::nfs::CodeAt<StageFn>(0x004b2a30u)(self, At<int>(self, 0x4c));
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004C12D0, 62 bytes. Appends a word to the index-th 0x74-byte vector
// of this object: when the count at +0xC has reached the capacity at +0x8
// (unsigned `jb`), the vector's slot +0xC (thiscall, one word) sizes the
// growth from count + 1 and 0x004C0140 (thiscall, `ret 0x4`) reserves it;
// the word goes to [+0x4] + count * 4 unless that address is null, and
// the count is bumped. Thiscall, `ret 0x8` (value, then index).
using Push4c12d0GrowFn = unsigned NFS_THISCALL(void* self, unsigned need);
using Push4c12d0ReserveFn = void NFS_THISCALL(void* self, unsigned size);

void NFS_THISCALL Push_4c12d0(void* self, unsigned value, int index) {
    // 0x004CCC03 builds three inline 25-word vectors of stride 0x74.
    if (static_cast<unsigned>(index) >= 3u) {
        return;
    }
    unsigned char* const vector =
        static_cast<unsigned char*>(self) + index * 0x74;
    const unsigned count = At<unsigned>(vector, 0xc);
    if (count >= 25u || count > At<unsigned>(vector, 0x8)) {
        return;
    }
    if (count >= At<unsigned>(vector, 0x8)) {
        const unsigned size =
            Slot<Push4c12d0GrowFn>(vector, 0xc)(vector, count + 1u);
        ::nfs::CodeAt<Push4c12d0ReserveFn>(0x004c0140u)(vector, size);
    }
    const unsigned used = At<unsigned>(vector, 0xc);
    unsigned* const data = At<unsigned*>(vector, 0x4);
    if (data == nullptr || used >= 25u || used >= At<unsigned>(vector, 0x8)) {
        return;
    }
    unsigned* const cell = data + used;
    *cell = value;
    ++At<unsigned>(vector, 0xc);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004C3750, 61 bytes. The same setter as 0x004BA6F0 on the part at
// +0x7C (read before the flag test): with the sound flag at 0x008F86F8
// clear the globals 0x008F8704, 0x008F8700, 0x008F86FC are zeroed and the
// argument answered; otherwise the part's +0x14 takes it, 0x004B0AF0
// (thiscall on the part, `ret 0x4`) is told it, and the part's +0x14 is
// answered. Thiscall, `ret 0x4`.
using Set4c3750ApplyFn = void NFS_THISCALL(void* self, int value);

int NFS_THISCALL SetPart_4c3750(void* self, int value) {
    void* const part = At<void*>(self, 0x7c);
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled)) = 0;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) = 0;
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) = 0;
        return value;
    }
    At<int>(part, 0x14) = value;
    ::nfs::CodeAt<Set4c3750ApplyFn>(0x004b0af0u)(part, value);
    return At<int>(part, 0x14);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ba2c0, nfs::audio::Reset_4ba2c0);
NFS_DIAGNOSTIC_CODE(0x004ba2c0, nfs::audio::Reset_4ba2c0);
NFS_BIND_CODE(0x004ba5c0, nfs::audio::Closest_4ba5c0);
NFS_DIAGNOSTIC_CODE(0x004ba5c0, nfs::audio::Closest_4ba5c0);
NFS_BIND_CODE(0x004ba680, nfs::audio::Reinit_4ba680);
NFS_DIAGNOSTIC_CODE(0x004ba680, nfs::audio::Reinit_4ba680);
NFS_BIND_CODE(0x004ba6f0, nfs::audio::Set_4ba6f0);
NFS_DIAGNOSTIC_CODE(0x004ba6f0, nfs::audio::Set_4ba6f0);
NFS_BIND_CODE(0x004badf0, nfs::audio::readcallback);
NFS_DIAGNOSTIC_CODE(0x004badf0, nfs::audio::readcallback);
NFS_BIND_CODE(0x004c12d0, nfs::audio::Push_4c12d0);
NFS_DIAGNOSTIC_CODE(0x004c12d0, nfs::audio::Push_4c12d0);
NFS_BIND_CODE(0x004c3750, nfs::audio::SetPart_4c3750);
NFS_DIAGNOSTIC_CODE(0x004c3750, nfs::audio::SetPart_4c3750);

#include "game/render/postprocess/accumulation_buffer.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/memory/runtime_memory.h"
#include "game/world/scenery/screen_effect_views.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/textures/texture_animations.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int NFS_THISCALL eViewPlatInterface_GetVisibleStateSB(void* self, const float* point, int);
void AdvanceToggleTimers();
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math



// Small render helpers: light context, emitters, matrices, frame end.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x00444FE0, CopyMatrix4x4: cdecl, two words.
using Copy4ff080Fn = void(void* destination, const void* source);
// 0x004FD630, Attrib::Gen::emittergroup::emittergroup: thiscall, three
// stack words, `ret 0xc`, answers `this`.
using Bind4fe520Fn = void* NFS_THISCALL(void* self, void* source,
                                        unsigned unknown_0c,
                                        void* unknown_00);
// 0x006BE8F0, eViewPlatInterface::GetVisibleStateSB: thiscall, two stack
// words, `ret 0x8`.
using Visible4fa740Fn = int NFS_THISCALL(void* self, const float* point,
                                         int unused);
// 0x006BE300 elInitPlat and 0x004FC7B0 eInitLightFlarePool: cdecl, no
// arguments.
using Init4fca20Fn = void();
// 0x005030D0, 0x0072AA70, 0x004FC800, 0x00725560: cdecl, no arguments.
using Step504d00Fn = void();
// 0x00652B00: cdecl, one word.
using Free507da0Fn = void* (void* block);

}  // namespace

// 0x00509B20, 16 bytes. CleanParticlesOnRaceRestart: kills the effects of
// the emitter system at 0x009166C0 matching the flags 0xF7000000
// (0x00509AD0). Cdecl, no arguments, bare `ret`.
void CleanParticlesOnRaceRestart_509b20() {
    EmitterSystem::Current().RemoveEffects(0xf7000000u);
}

// 0x004FDE80, 18 bytes. 1 when the flags at +0x18 share a bit with `mask`,
// else 0 (`cmp`/`sbb`/`neg`, all of eax). Thiscall, one stack word,
// `ret 0x4`.
int NFS_THISCALL HasFlag_4fde80(void* self, unsigned mask) {
    return (At<unsigned>(self, 0x18) & mask) != 0u ? 1 : 0;
}

// 0x004FEBA0, 19 bytes. The short at +0x9C of the record at +0x8 of the
// object at +0x7C, zero-extended, plus 2. Thiscall, bare `ret`.
int NFS_THISCALL Count_4feba0(void* self) {
    void* const owner = At<void*>(self, 0x7c);
    void* const record = At<void*>(owner, 0x8);
    return At<unsigned short>(record, 0x9c) + 2;
}

// 0x004FF080, 21 bytes. Copies (0x00444FE0) the matrix `*source` points at
// into `destination`. Cdecl, two words, bare `ret`.
void CopyFrom_4ff080(void* const* source, void* destination) {
    ::nfs::Named<Copy4ff080Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(destination, *source);
}

// 0x004FE520, 23 bytes. Binds the emitter group (0x004FD630) to `key` with
// two zero words; answers `this`. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Construct_4fe520(void* self, void* key) {
    ::nfs::CodeAt<Bind4fe520Fn>(0x004fd630u)(self, key, 0u, nullptr);
    return self;
}

// 0x004FECD0, 23 bytes. Stores 0 at `*first` and -1 at `*second`, in that
// order. Stdcall, two words, `ret 0x8`.
void NFS_STDCALL Reset_4fecd0(unsigned* first, unsigned* second) {
    *first = 0u;
    *second = 0xffffffffu;
}

// 0x004FA740, 24 bytes. 1 when GetVisibleStateSB (0x006BE8F0, on this same
// object) answers non-zero, else 0 (`neg`/`sbb`/`neg`). Thiscall, two
// stack words, `ret 0x8`.
int NFS_THISCALL IsVisible_4fa740(void* self, const float* point,
                                  int unused) {
    return ::nfs::Named<Visible4fa740Fn>(&::nfs::math::eViewPlatInterface_GetVisibleStateSB)(self, point,
                                                       unused) != 0
               ? 1
               : 0;
}

// 0x004FB7B0, 27 bytes. With the object at +0xC present, copies
// (0x00444FE0) its matrix at +0x40 into `destination`. Thiscall, one stack
// word, `ret 0x4`.
void NFS_THISCALL CopyMatrix_4fb7b0(void* self, void* destination) {
    unsigned char* const object = At<unsigned char*>(self, 0xc);
    if (object != nullptr) {
        ::nfs::Named<Copy4ff080Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(destination, object + 0x40);
    }
}

// 0x004FCA20, 27 bytes. elInit: clears the 0x2A words the pointer at
// 0x008F23E8 names, then elInitPlat (0x006BE300) and, as a tail jump,
// eInitLightFlarePool (0x004FC7B0). Cdecl, no arguments, bare `ret`.
void elInit_4fca20() {
    ::nfs::FillWords(NFS_OBJ(data_008F23E8), 0u, 0x2au);
    ::nfs::CodeAt<Init4fca20Fn>(0x006be300u)();
    PooledFlareRenderer::InitializeRecords();
}

// 0x004FD050, 30 bytes. A counter that starts at 1 and wraps back to 1
// whenever it reaches zero, stepped `count` times; the answer is therefore
// always 1. The first and third words are not read. Stdcall, three words,
// `ret 0xc`.
int NFS_STDCALL Wrap_4fd050(unsigned /*unused*/, int count,
                            unsigned /*unused*/) {
    int value = 1;
    for (int left = count; left > 0; --left) {
        if (--value == 0) {
            value = 1;
        }
    }
    return value;
}

// 0x00504D00, 30 bytes. ePostDisplay: texture animations (0x005030D0),
// screen effects (0x0072AA70), toggle timers (0x004FC800), then, when
// QueryFlushAccumulationBuffer (0x00725570) answers non-zero,
// AccumulationBufferFlushed (0x00725560) as a tail jump. Cdecl, bare `ret`.
void ePostDisplay_504d00() {
    TextureAnimations::Update();
    ::nfs::world::ScreenEffectViews::Update();
    ::nfs::Named<Step504d00Fn>(&::nfs::math::AdvanceToggleTimers)();
    if (AccumulationBuffer::PendingFlush() != 0) {
        AccumulationBuffer::CompleteFlush();
    }
}

// 0x00507DA0, 31 bytes. eDestroyTextureInfo: frees (0x00652B00) the block
// at `*info` when there is one, then `info` itself. Cdecl, one word, bare
// `ret`.
void eDestroyTextureInfo_507da0(void** info) {
    if (*info != nullptr) {
        ::nfs::memory::runtime::Release(*info);
    }
    ::nfs::memory::runtime::Release(info);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00509b20, nfs::render::CleanParticlesOnRaceRestart_509b20);
NFS_DIAGNOSTIC_CODE(0x00509b20, nfs::render::CleanParticlesOnRaceRestart_509b20);
NFS_BIND_CODE(0x004fde80, nfs::render::HasFlag_4fde80);
NFS_DIAGNOSTIC_CODE(0x004fde80, nfs::render::HasFlag_4fde80);
NFS_BIND_CODE(0x004feba0, nfs::render::Count_4feba0);
NFS_DIAGNOSTIC_CODE(0x004feba0, nfs::render::Count_4feba0);
NFS_BIND_CODE(0x004ff080, nfs::render::CopyFrom_4ff080);
NFS_DIAGNOSTIC_CODE(0x004ff080, nfs::render::CopyFrom_4ff080);
NFS_BIND_CODE(0x004fe520, nfs::render::Construct_4fe520);
NFS_DIAGNOSTIC_CODE(0x004fe520, nfs::render::Construct_4fe520);
NFS_BIND_CODE(0x004fecd0, nfs::render::Reset_4fecd0);
NFS_DIAGNOSTIC_CODE(0x004fecd0, nfs::render::Reset_4fecd0);
NFS_BIND_CODE(0x004fa740, nfs::render::IsVisible_4fa740);
NFS_DIAGNOSTIC_CODE(0x004fa740, nfs::render::IsVisible_4fa740);
NFS_BIND_CODE(0x004fb7b0, nfs::render::CopyMatrix_4fb7b0);
NFS_DIAGNOSTIC_CODE(0x004fb7b0, nfs::render::CopyMatrix_4fb7b0);
NFS_BIND_CODE(0x004fca20, nfs::render::elInit_4fca20);
NFS_DIAGNOSTIC_CODE(0x004fca20, nfs::render::elInit_4fca20);
NFS_BIND_CODE(0x004fd050, nfs::render::Wrap_4fd050);
NFS_DIAGNOSTIC_CODE(0x004fd050, nfs::render::Wrap_4fd050);
NFS_BIND_CODE(0x00504d00, nfs::render::ePostDisplay_504d00);
NFS_DIAGNOSTIC_CODE(0x00504d00, nfs::render::ePostDisplay_504d00);
NFS_BIND_CODE(0x00507da0, nfs::render::eDestroyTextureInfo_507da0);
NFS_DIAGNOSTIC_CODE(0x00507da0, nfs::render::eDestroyTextureInfo_507da0);

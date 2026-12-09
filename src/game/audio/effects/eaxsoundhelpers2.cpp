#include "game/anim/resources/animation_library_allocators.h"
#include "game/audio/state/listener_vectors.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/vehicle/eax_car.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895c98.h"
#include "game/audio/legacy/class_00897098.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::anim {
void NFS_THISCALL Clear_492540(void* self);
}  // namespace nfs::anim
namespace nfs::audio {
int Shutdown_81b93c();
void NFS_THISCALL Load_491660(void* self, unsigned tag);
void NFS_THISCALL ResolveImports_4a2200(void* self);
}  // namespace nfs::audio
namespace nfs::hash {
unsigned long long Hash64String(const char* text);
}  // namespace nfs::hash
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory



// Any, Construct, Delete, Field and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004A8220, 65 bytes. Forwards three words to the object at +0xC through
// its vtable slot +0xC (thiscall, three words). While byte +0x19 is clear
// that is a tail call with the words as given. Otherwise the third word is
// replaced by +0x14 for the slot, and then 0x0049E7A0 (thiscall on +0x10,
// `ret 0x10`) gets +0x14, the original third word, byte +0x18 and 0; its
// answer is returned. Thiscall, `ret 0xC` (vtable 0x00895C98 slot 19).
using Forward4a8220Fn = int NFS_THISCALL(void* self, unsigned first,
                                         unsigned second, unsigned third);
using Forward4a8220PlayFn = int NFS_THISCALL(void* self, unsigned handle,
                                             unsigned third, unsigned flag,
                                             unsigned zero);

int NFS_THISCALL Forward_4a8220(void* self, unsigned first, unsigned second,
                                unsigned third) {
    auto* const obj = static_cast<::nfs::anim::Class_00895C98*>(self);
    void* const target = At<void*>(self, 0xc);
    if (obj->field_19 == 0u) {
        return Slot<Forward4a8220Fn>(target, 0xc)(target, first, second,
                                                  third);
    }
    Slot<Forward4a8220Fn>(target, 0xc)(target, first, second,
                                       obj->field_14);
    return ::nfs::CodeAt<Forward4a8220PlayFn>(0x0049e7a0u)(
        At<void*>(self, 0x10), obj->field_14, third,
        At<unsigned char>(self, 0x18), 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A8270, 76 bytes. Forwards to slot +0x18 of the object at +0xC
// (three words, callee pops). With byte +0x19 clear it is a tail jump with
// the caller's own arguments; otherwise the middle argument is replaced by
// +0x14, and a true answer is passed on to 0x0049E7A0 (thiscall on +0x10,
// `ret 0x10`: +0x14, first argument, byte +0x18, third argument). Answers
// the slot's answer. Thiscall, `ret 0xc`.
using Forward4a8270SlotFn = bool NFS_THISCALL(void* object, unsigned first,
                                              unsigned second, unsigned third);
using Forward4a8270PassFn = void NFS_THISCALL(void* self, unsigned value,
                                              unsigned first, unsigned flag,
                                              unsigned third);

bool NFS_THISCALL Forward_4a8270(void* self, unsigned first, unsigned second,
                                 unsigned third) {
    auto* const obj = static_cast<::nfs::anim::Class_00895C98*>(self);
    void* const target = At<void*>(self, 0xc);
    Forward4a8270SlotFn* const slot = Slot<Forward4a8270SlotFn>(target, 0x18);
    if (obj->field_19 == 0) {
        return slot(target, first, second, third);
    }
    const bool answer = slot(target, first, obj->field_14, third);
    if (answer) {
        ::nfs::CodeAt<Forward4a8270PassFn>(0x0049e7a0u)(
            At<void*>(self, 0x10), obj->field_14, first,
            At<unsigned char>(self, 0x18), third);
    }
    return answer;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A85C0, 53 bytes. The argument points 0x18 into an object: give
// that object vtable 0x00895BB0 (0x004A07B0, cdecl). When the word at +0x10
// is set, it too points 0x18 into an object, which gets vtable 0x00895B60
// (0x004A07C0, cdecl), is handed the inner pointer through its slot +0x40
// (thiscall, one stack word), and replaces the word at +0x10. cdecl, bare
// `ret`.
using Retype4a85c0Fn = void(void* object);
using Retype4a85c0SlotFn = void NFS_THISCALL(void* self, void* inner);

void Retype_4a85c0(unsigned char* inner) {
    ::nfs::CodeAt<Retype4a85c0Fn>(0x004a07b0u)(inner - 0x18);
    unsigned char* const next = At<unsigned char*>(inner, 0x10);
    if (next == nullptr) {
        return;
    }
    void* const object = next - 0x18;
    ::nfs::CodeAt<Retype4a85c0Fn>(0x004a07c0u)(object);
    Slot<Retype4a85c0SlotFn>(object, 0x40)(object, next);
    At<void*>(inner, 0x10) = object;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004A8F70, 64 bytes. Scalar deleting destructor: 0x00492540
// (thiscall, bare `ret`) runs first, the word array at +0x8 (+0x4 words)
// goes to the free hook at 0x008EE4D4 (cdecl: block, bytes) and the field
// is cleared; with bit 0 of the flags the 0x14-byte object itself goes to
// the same hook. Answers this. Thiscall, `ret 0x4`.
using Delete4a8f70Fn = void NFS_THISCALL(void* self);
using Delete4a8f70FreeFn = void(void* block, unsigned size);

void* NFS_THISCALL Delete_4a8f70(void* self, unsigned flags) {
    ::nfs::Named<Delete4a8f70Fn>(&::nfs::anim::Clear_492540)(self);
    void* const words = At<void*>(self, 0x8);
    if (words != nullptr) {
        ::nfs::anim::ReadAnimationReleaser<Delete4a8f70FreeFn>()(
            words, At<unsigned>(self, 0x4) << 2);
        At<void*>(self, 0x8) = nullptr;
    }
    if ((flags & 1u) != 0u) {
        ::nfs::anim::ReadAnimationReleaser<Delete4a8f70FreeFn>()(self, 0x14u);
    }
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using PlainFn = void NFS_THISCALL(void* self);
// The EAGL4 free hook held at 0x008EE4D4: cdecl, block and its size.
using FreeFn = void(void* block, unsigned size);

// Shared by 0x004A9080 and 0x004A90E0, which are the same body twice: two
// arrays at +0x0 and +0x14 are each reset (0x00492540, thiscall) and, when
// their block (+0x8) is set, the block goes back through the free hook with
// four bytes per element (+0x4) and +0x8 is cleared.
inline void ReleaseHalf(unsigned char* half) {
    ::nfs::Named<PlainFn>(&::nfs::anim::Clear_492540)(half);
    void* const block = At<void*>(half, 0x8);
    if (block != nullptr) {
        ::nfs::anim::ReadAnimationReleaser<FreeFn>()(block, At<unsigned>(half, 0x4) << 2);
        At<void*>(half, 0x8) = nullptr;
    }
}

}  // namespace

// 0x004A9080, 82 bytes. Releases both arrays (see ReleaseHalf). Thiscall,
// bare `ret`.
void NFS_THISCALL Release_4a9080(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    ReleaseHalf(at);
    ReleaseHalf(at + 0x14);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A90E0, 82 bytes. The same body as 0x004A9080.
void NFS_THISCALL Release_4a90e0(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    ReleaseHalf(at);
    ReleaseHalf(at + 0x14);
}

}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AA8B0, 39 bytes. A planar vector returned through the hidden
// pointer: normalise the source into a local pair (bNormalize, 0x0045F3C0,
// cdecl: result, source) and copy both words out. cdecl, bare `ret`.
using Normalise4aa8b0Fn = void(unsigned* result, const void* source);

unsigned* Normalised_4aa8b0(unsigned* result, const void* source) {
    unsigned local[2];
    ::nfs::CodeAt<Normalise4aa8b0Fn>(0x0045f3c0u)(local, source);
    result[0] = local[0];
    result[1] = local[1];
    return result;
}

}  // namespace nfs::audio

namespace nfs::leaf {
// mov eax,[esp+4] / shl eax,Shift / add eax,Base / ret
template <unsigned Shift, unsigned Base>
unsigned ScaleAdd(unsigned index) {
    return (index << Shift) + []() -> unsigned {
        if constexpr (Base == 0x00914430u) {
            return NFS_ADDR(::nfs::audio::ListenerVectors().points);
        } else if constexpr (Base == 0x00914560u) {
            return NFS_AT(bss_00914560);
        } else if constexpr (Base == 0x00914520u) {
            return NFS_AT(bss_00914520);
        } else if constexpr (Base == 0x00914540u) {
            return NFS_AT(bss_00914540);
        } else if constexpr (Base == 0x00914450u) {
            return NFS_ADDR(::nfs::audio::ListenerVectors().directions);
        } else if constexpr (Base == 0x008f2268u) {
            return NFS_AT(data_008F2268);
        } else if constexpr (Base == 0x00914580u) {
            return NFS_AT(bss_00914580);
        } else {
            static_assert(Base == 0x0000009cu);
            return Base;
        }
    }();
}

}  // namespace nfs::leaf

namespace nfs::audio {
// 0x004ABEE0, 16 bytes. Moves the word at +0x70 to +0x74 and stores the
// argument at +0x70. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Push_4abee0(void* self, unsigned value) {
    At<unsigned>(self, 0x74u) = At<unsigned>(self, 0x70u);
    At<unsigned>(self, 0x70u) = value;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AC150, 65 bytes. Resets an asset description as the constructor
// 0x004B8A90 finishes it: word +0x0 becomes -1, both hashes of the empty
// name 0x00890978 (StringHash64 0x004522F0, StringHash32 0x004519D0,
// cdecl) go to +0x8/+0xC and +0x10, the name to +0x14 and +0x18 is
// cleared. Nothing is answered (eax is the 32-bit hash, not `this`).
// Thiscall, bare `ret`.
using Reset4ac150WideFn = unsigned long long(const char* text);
using Reset4ac150NarrowFn = unsigned(const char* text);

void NFS_THISCALL Reset_4ac150(void* self) {
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    At<int>(self, 0x0) = -1;
    const unsigned long long wide =
        ::nfs::Named<Reset4ac150WideFn>(&::nfs::hash::Hash64String)(empty);
    const unsigned narrow =
        ::nfs::Named<Reset4ac150NarrowFn>(&::nfs::HashString)(empty);
    At<unsigned>(self, 0x8) = static_cast<unsigned>(wide);
    At<unsigned>(self, 0xc) = static_cast<unsigned>(wide >> 32);
    At<const char*>(self, 0x14) = empty;
    At<unsigned>(self, 0x10) = narrow;
    At<unsigned>(self, 0x18) = 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AC370, 17 bytes. Stores the second word into slot `index` of the
// array held at +0x0C. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL SetEntry_4ac370(void* self, unsigned index,
                                  unsigned value) {
    static_cast<unsigned*>(At<void*>(self, 0xcu))[index] = value;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using CellFn_4ac3e0 = int* NFS_THISCALL(void* self);

}  // namespace

// 0x004AC3E0, 16 bytes. Twelve bits from bit 4 of the cell answered by
// slot +0x04 of this (arithmetic shift, then mask). Thiscall, `ret`.
unsigned NFS_THISCALL Field_4ac3e0(void* self) {
    const int* const cell = Slot<CellFn_4ac3e0>(self, 0x4u)(self);
    return static_cast<unsigned>(*cell >> 4) & 0xfffu;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using GuardedFn_4ad5d0 = int NFS_THISCALL(void* self, unsigned arg);

}  // namespace

// 0x004AD5D0, 16 bytes. Runs 0x0083198B (thiscall `ret 0x4`) on the
// object 0x00914804 with 0x008F0358; eax is its answer. Cdecl, `ret`.
int Guard_4ad5d0() {
    return ::nfs::CodeAt<GuardedFn_4ad5d0>(0x0083198bu)(
        reinterpret_cast<void*>(NFS_AT(bss_00914804)), NFS_AT(data_008F0358));
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AD650, 54 bytes. Ask three registries (0x0083198B, thiscall,
// `ret 0x4`) for the objects at 0x008F0340, 0x008F0348 and 0x008F0350, in
// that order, and answer the answers or-ed together. cdecl, bare `ret`.
using Any4ad650Fn = int NFS_THISCALL(void* list, void* request);

int Any_4ad650() {
    int answer = ::nfs::CodeAt<Any4ad650Fn>(0x0083198bu)(
        reinterpret_cast<void*>(NFS_AT(bss_00914854)),
        reinterpret_cast<void*>(NFS_AT(data_008F0340)));
    answer |= ::nfs::CodeAt<Any4ad650Fn>(0x0083198bu)(
        reinterpret_cast<void*>(NFS_AT(bss_009148AC)),
        reinterpret_cast<void*>(NFS_AT(data_008F0348)));
    return ::nfs::CodeAt<Any4ad650Fn>(0x0083198bu)(
               reinterpret_cast<void*>(NFS_AT(bss_009148B4)),
               reinterpret_cast<void*>(NFS_AT(data_008F0350))) |
           answer;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// Slot 0 of a vtable: the scalar deleting destructor, `ret 0x4`.
using DeleteFn = void NFS_THISCALL(void* self, int flags);

}  // namespace

// 0x004AFE90, 43 bytes. vtable 0x00896FA8 slot 61. Clear the byte +0xFC,
// call slot +0x1C of the object at +0xF0 (when set), count +0xF4 down and
// delete self (slot 0 with 1) when it reaches zero. thiscall, bare `ret`.
void NFS_THISCALL Release_4afe90(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00897098*>(self);
    void* const held = obj->releaseListener;
    obj->field_fc = 0u;
    if (held != nullptr) {
        Slot<PlainFn>(held, 0x1c)(held);
    }
    obj->field_f4 = obj->field_f4 - 1;
    if (obj->field_f4 == 0) {
        Slot<DeleteFn>(self, 0x0)(self, 1);
    }
}

void* NFS_THISCALL Class_00897098::SetReleaseListener(Class_00897098* self, void* listener) {
    static_cast<volatile Class_00897098*>(self)->releaseListener = listener;
    return listener;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004afec0, nfs::audio::Class_00897098::SetReleaseListener);
NFS_DIAGNOSTIC_CODE(0x004afec0, nfs::audio::Class_00897098::SetReleaseListener);

namespace nfs::audio {
// 0x0081B93C: stops the mixer engine, cdecl, answers 0.
using StopEngine4b0a50Fn = int();
// 0x004655F0, Heap_Free, and 0x00652B00: cdecl, one word.
using Free4b0a50Fn = void (void* block);
// 0x00652B00 answers in eax; the named seat drops it.
using Free652b00Fn = void*(void* block);

// 0x004B0A50, 56 bytes. Stops the engine through 0x0081B93C, then frees
// +0x4 to the general heap and +0x8 through 0x00652B00, clearing each
// pointer that was set. Thiscall, bare `ret`.
void NFS_THISCALL Shutdown_4b0a50(void* self) {
    (void)::nfs::Named<StopEngine4b0a50Fn>(&::nfs::audio::Shutdown_81b93c)();
    if (void* const block = At<void*>(self, 0x4u); block != nullptr) {
        ::nfs::Named<Free4b0a50Fn>(&::nfs::memory::HeapFree)(block);
        At<void*>(self, 0x4u) = nullptr;
    }
    if (void* const block = At<void*>(self, 0x8u); block != nullptr) {
        ::nfs::memory::runtime::Release(block);
        At<void*>(self, 0x8u) = nullptr;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a8220, nfs::audio::Forward_4a8220);
NFS_DIAGNOSTIC_CODE(0x004a8220, nfs::audio::Forward_4a8220);
NFS_BIND_CODE(0x004a8270, nfs::audio::Forward_4a8270);
NFS_DIAGNOSTIC_CODE(0x004a8270, nfs::audio::Forward_4a8270);
NFS_BIND_CODE(0x004a85c0, nfs::audio::Retype_4a85c0);
NFS_DIAGNOSTIC_CODE(0x004a85c0, nfs::audio::Retype_4a85c0);
NFS_BIND_CODE(0x004a8f70, nfs::audio::Delete_4a8f70);
NFS_DIAGNOSTIC_CODE(0x004a8f70, nfs::audio::Delete_4a8f70);
NFS_BIND_CODE(0x004a9080, nfs::audio::Release_4a9080);
NFS_DIAGNOSTIC_CODE(0x004a9080, nfs::audio::Release_4a9080);
NFS_BIND_CODE(0x004a90e0, nfs::audio::Release_4a90e0);
NFS_DIAGNOSTIC_CODE(0x004a90e0, nfs::audio::Release_4a90e0);
NFS_BIND_CODE(0x004aa8b0, nfs::audio::Normalised_4aa8b0);
NFS_DIAGNOSTIC_CODE(0x004aa8b0, nfs::audio::Normalised_4aa8b0);
NFS_BIND_CODE(0x004abb30, nfs::leaf::ScaleAdd<4u, 0x00914430u>);
NFS_DIAGNOSTIC_CODE(0x004abb30, nfs::leaf::ScaleAdd<4u, 0x00914430u>);
NFS_BIND_CODE(0x004abbb0, nfs::leaf::ScaleAdd<4u, 0x00914560u>);
NFS_DIAGNOSTIC_CODE(0x004abbb0, nfs::leaf::ScaleAdd<4u, 0x00914560u>);
NFS_BIND_CODE(0x004abbc0, nfs::leaf::ScaleAdd<4u, 0x00914520u>);
NFS_DIAGNOSTIC_CODE(0x004abbc0, nfs::leaf::ScaleAdd<4u, 0x00914520u>);
NFS_BIND_CODE(0x004abbd0, nfs::leaf::ScaleAdd<4u, 0x00914540u>);
NFS_DIAGNOSTIC_CODE(0x004abbd0, nfs::leaf::ScaleAdd<4u, 0x00914540u>);
NFS_BIND_CODE(0x004abbf0, nfs::leaf::ScaleAdd<4u, 0x00914560u>);
NFS_DIAGNOSTIC_CODE(0x004abbf0, nfs::leaf::ScaleAdd<4u, 0x00914560u>);
NFS_BIND_CODE(0x004abc10, nfs::leaf::ScaleAdd<4u, 0x00914430u>);
NFS_DIAGNOSTIC_CODE(0x004abc10, nfs::leaf::ScaleAdd<4u, 0x00914430u>);
NFS_BIND_CODE(0x004d2780, nfs::leaf::ScaleAdd<4u, 0x00914450u>);
NFS_DIAGNOSTIC_CODE(0x004d2780, nfs::leaf::ScaleAdd<4u, 0x00914450u>);
NFS_BIND_CODE(0x004fb0d0, nfs::leaf::ScaleAdd<5u, 0x008f2268u>);
NFS_DIAGNOSTIC_CODE(0x004fb0d0, nfs::leaf::ScaleAdd<5u, 0x008f2268u>);
NFS_BIND_CODE(0x00620600, nfs::leaf::ScaleAdd<4u, 0x00914580u>);
NFS_DIAGNOSTIC_CODE(0x00620600, nfs::leaf::ScaleAdd<4u, 0x00914580u>);
NFS_BIND_CODE(0x0081daf0, nfs::leaf::ScaleAdd<5u, 0x0000009cu>);
NFS_DIAGNOSTIC_CODE(0x0081daf0, nfs::leaf::ScaleAdd<5u, 0x0000009cu>);
NFS_BIND_CODE(0x004abee0, nfs::audio::Push_4abee0);
NFS_DIAGNOSTIC_CODE(0x004abee0, nfs::audio::Push_4abee0);
NFS_BIND_CODE(0x004ac150, nfs::audio::Reset_4ac150);
NFS_DIAGNOSTIC_CODE(0x004ac150, nfs::audio::Reset_4ac150);
NFS_BIND_CODE(0x004ac370, nfs::audio::SetEntry_4ac370);
NFS_DIAGNOSTIC_CODE(0x004ac370, nfs::audio::SetEntry_4ac370);
NFS_BIND_CODE(0x004ac3e0, nfs::audio::Field_4ac3e0);
NFS_DIAGNOSTIC_CODE(0x004ac3e0, nfs::audio::Field_4ac3e0);
NFS_BIND_CODE(0x004ad5d0, nfs::audio::Guard_4ad5d0);
NFS_DIAGNOSTIC_CODE(0x004ad5d0, nfs::audio::Guard_4ad5d0);
NFS_BIND_CODE(0x004ad650, nfs::audio::Any_4ad650);
NFS_DIAGNOSTIC_CODE(0x004ad650, nfs::audio::Any_4ad650);
NFS_BIND_CODE(0x004afe90, nfs::audio::Release_4afe90);
NFS_DIAGNOSTIC_CODE(0x004afe90, nfs::audio::Release_4afe90);
NFS_BIND_CODE(0x004b0a50, nfs::audio::Shutdown_4b0a50);
NFS_DIAGNOSTIC_CODE(0x004b0a50, nfs::audio::Shutdown_4b0a50);

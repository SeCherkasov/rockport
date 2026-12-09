#include "game/audio/speech/speech_eventhistory.h"
#include "game/audio/speech/speech_event_list.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ReleaseVectorTable_70e570();
}  // namespace nfs::audio
namespace nfs::stl {
void NFS_THISCALL ListClear_7053d0(void* self);
}  // namespace nfs::stl



// 0x0070F230: the globals that hold the engine tables are let go.
//
// cdecl, bare `ret`, and not one slot of the incoming frame is read: it takes
// nothing. Both of its callers (0x004D1460 and 0x004D17E0) are the two
// phase-specific tear-downs that 0x004D1BE0 dispatches to, which is what puts
// this body in the same batch as that one.
//
// The head is a three-way on the phase word at 0x00992234, written by MSVC as
// `dec eax; je` / `sub eax,2; jne`: phase 1 releases the object at 0x00992230
// and then falls into phase 3's work, phase 3 releases the object at
// 0x0099222C, anything else skips both. The fall-through is not an accident
// of layout -- 0x0070F244 is an explicit `jmp` into the middle of the second
// arm -- but its effect is the same as writing the two arms one after the
// other with only the first one guarded.

namespace nfs::audio {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
inline Fn* VirtualSlot(void* self, unsigned offset) {
    void* table = *static_cast<void**>(self);
    return *reinterpret_cast<Fn**>(static_cast<char*>(table) + offset);
}

// `mov eax,[ecx]; push 0x1; call [eax]` -- slot 0 of a real vtable with the
// "free the block too" flag.
inline void ReleaseThroughSlotZero(unsigned address) {
    void* held = Global<void*>(address);
    if (held == nullptr) {
        return;
    }
    VirtualSlot<void NFS_THISCALL(void*, int)>(held, 0)(held, 1);
    Global<void*>(address) = nullptr;
}

// 0x004AC0E0 opens `mov eax,[esp+0x4]` and ends `ret 0x4`, and the original
// puts the pool in ecx at 0x0070F27C: thiscall, one stack argument.
using PoolReleaseFn = void NFS_THISCALL(void* pool, void* block);

// 0x0070E570 takes nothing and ends on a bare `ret`.
using DrainFn = void();

// 0x007053D0 opens `mov edi,ecx`: thiscall, and the object is the literal
// 0x009933E4.
using ClearListFn = void NFS_THISCALL(void* self);

// 0x005D0370 FastMem_Free -- ours, in memory/fastmem.cpp. thiscall, three
// stack arguments (`ret 0xC`).

}  // namespace

// 0x0070F230, body 248 bytes, cdecl, no arguments.
void Speech_Manager_Destroy() {
    const int phase = static_cast<int>(::nfs::audio::SpeechManagerPhase());
    if (phase == 1) {
        ReleaseThroughSlotZero(NFS_AT(bss_00992230));
    }
    if (phase == 1 || phase == 3) {
        ReleaseThroughSlotZero(NFS_AT(bss_0099222C));
    }

    void* block = NFS_OBJ(bss_00992240);
    if (block != nullptr) {
        ::nfs::CodeAt<PoolReleaseFn>(0x004ac0e0u)(
            ::nfs::audio::kPool, block);
        NFS_OBJ(bss_00992240) = nullptr;
    }

    ::nfs::Named<DrainFn>(&::nfs::audio::ReleaseVectorTable_70e570)();
    ::nfs::Named<ClearListFn>(&::nfs::stl::ListClear_7053d0)(
        &::nfs::audio::SharedSpeechEvents().events);

    // 0x0070F2A4: a counted loop whose body is empty -- MSVC kept the element
    // walk of a destructor that does nothing at all, and all it leaves behind
    // is the count at nought. The guard is the original's `jle`, on a signed
    // comparison.
    if (Global<int>(NFS_ADDR(SharedSpeechHistory().count)) > 0) {
        Global<int>(NFS_ADDR(SharedSpeechHistory().count)) = 0;
    }

    void* head = Global<Speech_EventHistory::Entry*>(NFS_ADDR(SharedSpeechHistory().entries));
    if (head != nullptr) {
        // 0x0070F2C6: `mov ecx,0x992718` is the ADDRESS of the object and
        // `mov edx,ds:0x992718` is the word at it, which is its vtable. Two
        // dereferences, so the object goes in ecx and the slot is 0x8.
        void* owner = &SharedSpeechHistory();
        VirtualSlot<void NFS_THISCALL(void*, void*, unsigned)>(owner, 0x8)(
            owner, head, SharedSpeechHistory().capacity);
        Global<Speech_EventHistory::Entry*>(NFS_ADDR(SharedSpeechHistory().entries)) = nullptr;
        SharedSpeechHistory().capacity = 0u;
        Global<int>(NFS_ADDR(SharedSpeechHistory().count)) = 0;
    }

    char* first = Global<char*>(NFS_AT(bss_00993C44, __builtin_offsetof(::nfs::copy::Bss_00993C44, field_08)));
    if (first != nullptr) {
        // 0x0070F2F2: the magic 0x2E8BA2E9 with `sar edx,3` is a signed
        // divide by 44 (0x2C), and the product back up is the byte count of
        // the whole array.
        const int count =
            static_cast<int>(Global<char*>(NFS_AT(bss_00993C44, 0x10)) - first) / 0x2c;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, first,
            static_cast<unsigned>(count) * 0x2cu, nullptr);
    }
    NFS_OBJ(bss_00993C44, .field_08) = nullptr;
    NFS_OBJ(bss_00993C44, .field_0C) = nullptr;
    Global<void*>(NFS_AT(bss_00993C44, 0x10)) = nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070f230, nfs::audio::Speech_Manager_Destroy);
NFS_DIAGNOSTIC_CODE(0x0070f230, nfs::audio::Speech_Manager_Destroy);

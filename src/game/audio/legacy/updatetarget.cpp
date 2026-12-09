#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/speech/speech_target_state.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <unsigned SpeechTargetState::*Field>
unsigned NFS_THISCALL __attribute__((noipa)) StoreSpeechTargetWord(
    SpeechTargetState* self, unsigned value) {
    self->*Field = value;
    return value;
}

// These virtual slots change AL only. The remaining EAX bits and flags
// belong to the caller and are left untouched by the original entries.
void NFS_THISCALL __attribute__((naked)) StoreHasTarget(
    SpeechTargetState*, unsigned char) {
    asm volatile("movb 4(%esp), %al\n\tmovb %al, 0x35(%ecx)\n\tret $4");
}

unsigned char NFS_THISCALL __attribute__((naked)) ReadTargetUpdated(
    const SpeechTargetState*) {
    asm volatile("movb 0x36(%ecx), %al\n\tret");
}

void NFS_THISCALL __attribute__((naked)) StoreTargetUpdated(
    SpeechTargetState*, unsigned char) {
    asm volatile("movb 4(%esp), %al\n\tmovb %al, 0x36(%ecx)\n\tret $4");
}

unsigned NFS_THISCALL SpeechTargetSourceCode(const SpeechTargetState*) {
    return 2;
}
}  // namespace
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// UpdateTarget, zSpeech.obj.

namespace nfs::stl {void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::sweep06 {
float Distance_4100a0(const float* a, const float* b);
}  // namespace nfs::sweep06

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& AtGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* FindPair_5d51f0(void* first, void* last, void* key) {
    using Fn = void*(void*, void*, void*);
    return ::nfs::CodeAt<Fn>(0x005d51f0u)(first, last, key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00707760  227 bytes. Refreshing the cached position of whatever the object
// is pointed at: the handle comes from a virtual, the record from the sorted
// array at 0x0092FEB4, and the position and distance are copied into the
// object at +0x1c..+0x2c. When there is no record the cached flag and count
// are cleared instead.
void NFS_THISCALL UpdateTarget_707760(void* self) {
    auto* const object = static_cast<::nfs::audio::SpeechTargetState*>(self);
    void* found = nullptr;
    {
        using Fn = void* NFS_THISCALL(void*);
        void* const handle = At<Fn**>(self, 0x00)[10](self);
        if (handle != nullptr) {
            const unsigned count = AtGlobal<unsigned>(NFS_AT_INT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
            unsigned char* const base = AtGlobal<unsigned char*>(NFS_AT_INT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
            void* const record =
                FindPair_5d51f0(base, base + count * 8, handle);
            if (record != nullptr) {
                found = At<void*>(record, 0x04);
            }
        }
    }

    void* target = nullptr;
    if (found != nullptr) {
        target = stl::SortedFindValue8(At<void*>(found, 0x04),
                                       CodeAddress(0x004040e0));
    } else {
        object->hasTarget = 0;
        object->unk_10 = 0;
    }

    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (world == nullptr || target == nullptr ||
        object->hasTarget == 0) {
        return;
    }

    using PosFn = float* NFS_THISCALL(void*);
    float* const position = At<PosFn**>(target, 0x00)[3](target);

    At<float>(self, 0x1c) = position[0];
    At<float>(self, 0x20) = position[1];
    At<float>(self, 0x24) = position[2];

    float here[3];
    float there[3];
    here[0] = At<float>(world, 0x10c);
    here[1] = At<float>(world, 0x110);
    here[2] = At<float>(world, 0x114);
    there[0] = position[0];
    there[1] = position[1];
    there[2] = position[2];

    using SizeFn = float NFS_THISCALL(void*);
    const float size = At<SizeFn**>(target, 0x00)[38](target);
    At<float>(self, 0x28) = size * AtGlobal<float>(NFS_AT_INT(sharedMilesPerHourPerMetrePerSecond));
    At<float>(self, 0x2c) = sweep06::Distance_4100a0(there, here);
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00707760, nfs::sweep28::UpdateTarget_707760);
NFS_DIAGNOSTIC_CODE(0x00707760, nfs::sweep28::UpdateTarget_707760);

#define BIND_SPEECH_TARGET_ENTRY(address, function) \
    NFS_BIND_CODE(address, nfs::audio::function); \
    NFS_DIAGNOSTIC_CODE(address, nfs::audio::function)
BIND_SPEECH_TARGET_ENTRY(0x007001d0, StoreSpeechTargetWord<&nfs::audio::SpeechTargetState::unk_10>);
BIND_SPEECH_TARGET_ENTRY(0x00700210, StoreSpeechTargetWord<&nfs::audio::SpeechTargetState::unk_14>);
BIND_SPEECH_TARGET_ENTRY(0x00700220, StoreSpeechTargetWord<&nfs::audio::SpeechTargetState::unk_18>);
BIND_SPEECH_TARGET_ENTRY(0x00700230, StoreSpeechTargetWord<&nfs::audio::SpeechTargetState::eventTargetWord>);
BIND_SPEECH_TARGET_ENTRY(0x00700280, StoreSpeechTargetWord<&nfs::audio::SpeechTargetState::targetSizeBits>);
BIND_SPEECH_TARGET_ENTRY(0x007002c0, StoreHasTarget);
BIND_SPEECH_TARGET_ENTRY(0x007002f0, ReadTargetUpdated);
BIND_SPEECH_TARGET_ENTRY(0x00700300, StoreTargetUpdated);
BIND_SPEECH_TARGET_ENTRY(0x00700310, SpeechTargetSourceCode);
#undef BIND_SPEECH_TARGET_ENTRY

#include "game/attrib/collections/collection_handle.h"
#include "game/audio/vehicle/engine_audio_selection.h"
#include "game/audio/vehicle/vehicle_sound_state.h"

#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sweep24 { int PickSlot_4d5a10(int along, int across, int limit); }

namespace nfs::audio {
namespace {
using attrib::CollectionHandle;
using BindAudio = CollectionHandle* NFS_THISCALL(CollectionHandle*, void*, unsigned, void*);
using AudioCount = unsigned NFS_THISCALL(CollectionHandle*);

template<class T> volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}

void* ValueOrDefault(CollectionHandle* handle, unsigned key, unsigned size) {
    void* value = attrib::GetValuePtr(handle, key, 0);
    return value != nullptr ? value : attrib::DefaultValuePtr(size);
}
}  // namespace

struct EngineAudioSelection::Selection {
    VehicleSoundState* vehicle;
    const volatile unsigned* upgrade;
    CollectionHandle source;
    CollectionHandle audio;
    volatile int stage;
    unsigned answer;
};

unsigned EngineAudioSelection::Select(VehicleSoundState*, int) {
    // The upgrade word is intentionally read after the source lookup.
    __asm__ volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tcall %P0\n\t"
                     "addl $4,%%esp\n\tret"
                     : : "i"(&SelectBorrowed) : "memory");
}

unsigned EngineAudioSelection::SelectBorrowed(const volatile unsigned* arguments) {
    Selection selection;
    selection.vehicle = reinterpret_cast<VehicleSoundState*>(arguments[0]);
    selection.upgrade = arguments + 1;
    selection.stage = -1;
    platform::RunWithRuntimeCleanup(&Resolve, &ReleaseOnUnwind, &selection);
    return selection.answer;
}

void EngineAudioSelection::Resolve(void* payload) {
    auto& selection = *static_cast<Selection*>(payload);
    VehicleSoundState* const vehicle = selection.vehicle;
    CollectionHandle::CopyPhysicsVehicle(&selection.source, &vehicle->owner);
    void* const originalBase = reinterpret_cast<void*>(
        static_cast<volatile CollectionHandle&>(selection.source).base);
    const unsigned heldCount = Field<unsigned>(originalBase, 0x28);
    selection.stage = 0;

    unsigned index = Field<unsigned>(ValueOrDefault(&selection.source, 0xb12ccb69u, 4), 0);
    if (static_cast<volatile VehicleSoundState*>(vehicle)->field_228 == 1) {
        const unsigned headroom = 4u - heldCount;
        const unsigned allowed = static_cast<int>(headroom) <= 0 ? 0u
            : (static_cast<int>(headroom) <= 4 ? headroom : 4u);
        const unsigned remaining = *selection.upgrade - allowed;
        index = static_cast<int>(remaining) < 0 ? 0u : remaining;
    }

    // ValueCount may change the source handle. Retail keeps this base, but
    // reads its count only after that call returns.
    void* const heldBase = reinterpret_cast<void*>(
        static_cast<volatile CollectionHandle&>(selection.source).base);
    const unsigned valueCount = CodeAt<AudioCount>(0x4d21f0u)(&selection.source);
    const int slot = sweep24::PickSlot_4d5a10(
        static_cast<int>(index), Field<int>(heldBase, 0x28), static_cast<int>(valueCount));
    void* named = attrib::GetValuePtr(&selection.source, 0x50eab0e6u, slot);
    if (named == nullptr) named = attrib::DefaultValuePtr(0xc);
    CodeAt<BindAudio>(0x4d23f0u)(&selection.audio, named, 0, nullptr);
    selection.stage = 1;
    selection.answer = attrib::HandleGetCollectionKey(&selection.audio);
    selection.stage = 0;
    selection.audio.Release();
    selection.stage = -1;
    selection.source.Release();
}

void EngineAudioSelection::ReleaseOnUnwind(void* payload) {
    auto& selection = *static_cast<Selection*>(payload);
    const int stage = selection.stage;
    selection.stage = stage - 1;
    if (stage == 1) {
        platform::RunWithRuntimeCleanup(
            [](void* value) { static_cast<Selection*>(value)->audio.Release(); },
            &ReleaseOnUnwind, &selection);
        ReleaseOnUnwind(&selection);
    } else if (stage == 0) {
        selection.source.Release();
    }
}

}  // namespace nfs::audio

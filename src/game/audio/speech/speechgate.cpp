#include "game/audio/speech/ramp_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/runtime/exit_registry.h"
#include "game/sim/random.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::attrib {
Collection* FindCollectionOrDefault(unsigned class_key, unsigned collection_key);;
using FindCollectionOrDefaultFn = Collection*(unsigned class_key, unsigned collection_key);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Gate, zSpeech.obj.

// zSpeech.obj: a random gate on a speech event.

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

// 0x006FE680 -- the attribute instance's constructor: thiscall, `ret 0xc`.
using Construct704490Fn = void* NFS_THISCALL(void* self, void* collection,
                                             unsigned index, void* layout);
// 0x00456050 -- Attrib::FindCollectionWithDefault: cdecl, two stack words.
using Collection704490Fn = void*(unsigned klass, unsigned key);
// 0x0045A760 -- Attrib_HandleSetCollection: thiscall, `ret 0x4`.
using SetCollection704490Fn = void NFS_THISCALL(void* self, void* collection);
// 0x006ED200 -- Sim::GetRandom: cdecl, no stack words.
// 0x00627320 -- SimRandom::Generate: thiscall, bare `ret`.

void ReleaseSpeechGateCollection() {
    reinterpret_cast<attrib::CollectionHandle*>(NFS_AT(bss_00993F08))->Release();
}

}  // namespace

// 0x00704490, 221 bytes. An event whose key (word at +0x04 of the record at
// +0x08) is not in the table at 0x00992718 (0x004CB460) passes. Otherwise
// the function-local attribute instance at 0x00993F08 is built once (flag
// bit 0 of 0x00993F1C raised first; 0x006FE680 with 0, 0, 0; its destructor
// 0x0088EB40 goes to atexit), bound to the collection 0xBC683501 of class 0
// when its collection word at 0x00993F0C is null (0x00456050, 0x0045A760),
// and a random draw (0x006ED200, 0x00627320) scaled by the float at
// 0x00890980 is compared wide against the float at 0x00901BC0: `test
// ah,0x41` / `jnp` passes on "less" and "equal", so a NaN fails. The EH
// frame only unwinds the static build. cdecl, one stack word, answer in al.
bool Gate_704490(void* event) {
    const unsigned key = At<unsigned>(At<void*>(event, 0x8), 0x4);
    if (::nfs::audio::SharedSpeechHistory().UseCount(key) == 0) {
        return true;
    }
    void* const instance = reinterpret_cast<void*>(NFS_AT(bss_00993F08));
    if ((Global<const unsigned char>(NFS_AT(bss_00993F1C)) & 1u) == 0u) {
        NFS_OBJ(bss_00993F1C) = NFS_OBJ(bss_00993F1C) | 1u;
        ::nfs::CodeAt<Construct704490Fn>(0x006fe680u)(instance, nullptr, 0,
                                                      nullptr);
        ::nfs::runtime::ExitRegistry::RegisterAtExit(&ReleaseSpeechGateCollection);
    }
    if (Global<void*>(NFS_AT(bss_00993F08, 0x4)) == nullptr) {
        void* const collection =
            ::nfs::Named<::nfs::attrib::FindCollectionOrDefaultFn>(&::nfs::attrib::FindCollectionOrDefault)(0xbc683501u, 0);
        ::nfs::CodeAt<SetCollection704490Fn>(0x0045a760u)(instance,
                                                          collection);
    }
    auto& source = sim::SimulationRandom::Shared();
    const int draw = static_cast<int>(source.Next());
    const long double scaled =
        static_cast<long double>(NFS_OBJ(sharedFixed16Unit)) * draw;
    return scaled <= NFS_OBJ(speechActivityRamp);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00704490, nfs::audio::Gate_704490);
NFS_DIAGNOSTIC_CODE(0x00704490, nfs::audio::Gate_704490);

#include "game/world/parameters/parameteraccessor.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/anim/resources/symbol_registries.h"
#include "core/opaque.h"
#include "core/field.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ClassifyHost_825b6e(void);
}  // namespace nfs::audio
namespace nfs::world {
void* NFS_THISCALL ConstructNamed_75e850(void* self, const void* name);
}  // namespace nfs::world



// Static initialisers of sound globals (entries of the initialiser tables
// 0x008EA004, 0x008EA1BC and 0x008EA484). Placement by the readers: the
// flag source 0x008F86F8 is read almost only by audio code, the animation
// symbol capacity by the teardown 0x0088E0B0, the named objects 0x0091474C and 0x00914A84
// by audio/syncplayers.cpp and the sound code at 0x004BEA70.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0075E850 -- the named-object constructor (world/constructnamed.cpp),
// object in ecx, the name on the stack, `ret 4`.
using ConstructNamed885c90Fn = void* NFS_THISCALL(void* self,
                                                  const void* name);

}  // namespace

// 0x00884A60, 16 bytes. The byte 0x0090DB20 = whether the word 0x008F86F8
// is non-zero (`test; setne al`). Cdecl, bare `ret`.
void Initialise_884a60() {
    Global<unsigned char>(NFS_AT(data_0090DB20)) =
        Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 0 ? 1u : 0u;
}

// 0x00885200. Sets the global animation symbol capacity and registers
// its teardown. The return value is the registration result.
int Initialise_885200() {
    const unsigned capacity = NFS_OBJ(data_008EE4E0);
    anim::AnimationSymbols::GlobalRegistry().capacity = capacity;
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        CodeAddress<void (*)()>(0x0088e0b0u));
}

// 0x00885C90, 27 bytes. 0x0091474C built named "Speech" (0x00899BFC)
// through 0x0075E850, teardown 0x0088E280 registered. Cdecl, bare `ret`,
// answers atexit's word.
int Initialise_885c90() {
    ::nfs::Named<ConstructNamed885c90Fn>(&::nfs::world::ConstructNamed_75e850)(
        reinterpret_cast<void*>(NFS_AT(bss_0091474C)),
        reinterpret_cast<const void*>(NFS_AT(rdata_00899BFC)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        [] { world::Destroy_75a650(OpaqueAt<void>(NFS_AT(bss_0091474C))); });
}

// 0x00885CE0, 27 bytes. 0x00914A84 built named "Reverb" (0x00899C04),
// teardown 0x0088E2A0 registered. Cdecl, bare `ret`, answers atexit's
// word.
int Initialise_885ce0() {
    ::nfs::Named<ConstructNamed885c90Fn>(&::nfs::world::ConstructNamed_75e850)(
        reinterpret_cast<void*>(NFS_AT(bss_00914A84)),
        reinterpret_cast<const void*>(NFS_AT(rdata_00899C04)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        [] { world::Destroy_75a650(OpaqueAt<void>(NFS_AT(bss_00914A84))); });
}

// 0x00885D00, 27 bytes. 0x00914A30 built named "Ambience" (0x00899C0C),
// teardown 0x0088E2B0 registered. Cdecl, bare `ret`, answers atexit's
// word.
int Initialise_885d00() {
    ::nfs::Named<ConstructNamed885c90Fn>(&::nfs::world::ConstructNamed_75e850)(
        reinterpret_cast<void*>(NFS_AT(bss_00914A30)),
        reinterpret_cast<const void*>(NFS_AT(rdata_00899C0C)));
    return ::nfs::runtime::ExitRegistry::RegisterAtExit(
        [] { world::Destroy_75a650(OpaqueAt<void>(NFS_AT(bss_00914A30))); });
}

namespace {

// 0x00825B6E -- asks GetVersionExA (0x008900E0) and answers a word; cdecl,
// no arguments.
using Version88debbFn = int();

}  // namespace

// 0x0088DEEB, 11 bytes. 0x009C2540 = the answer of 0x00825B6E (the OS
// version probe; the word is read by audio/codec.cpp at 0x00828ED3).
// Cdecl, bare `ret`.
void Initialise_88deeb() {
    Global<int>(NFS_AT(bss_009C2540)) = ::nfs::Named<Version88debbFn>(&::nfs::audio::ClassifyHost_825b6e)();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0088deeb, nfs::audio::Initialise_88deeb);
NFS_DIAGNOSTIC_CODE(0x0088deeb, nfs::audio::Initialise_88deeb);
NFS_BIND_CODE(0x00884a60, nfs::audio::Initialise_884a60);
NFS_DIAGNOSTIC_CODE(0x00884a60, nfs::audio::Initialise_884a60);
NFS_BIND_CODE(0x00885200, nfs::audio::Initialise_885200);
NFS_DIAGNOSTIC_CODE(0x00885200, nfs::audio::Initialise_885200);
NFS_BIND_CODE(0x00885c90, nfs::audio::Initialise_885c90);
NFS_DIAGNOSTIC_CODE(0x00885c90, nfs::audio::Initialise_885c90);
NFS_BIND_CODE(0x00885ce0, nfs::audio::Initialise_885ce0);
NFS_DIAGNOSTIC_CODE(0x00885ce0, nfs::audio::Initialise_885ce0);
NFS_BIND_CODE(0x00885d00, nfs::audio::Initialise_885d00);
NFS_DIAGNOSTIC_CODE(0x00885d00, nfs::audio::Initialise_885d00);

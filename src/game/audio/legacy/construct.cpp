#include "game/audio/state/vehicle_sound_registries.h"
#include "game/sim/world.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/original_data/location.h"
#include "game/containers/linked_list.h"
#include "game/audio/effects/common_sound.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/controllers/sound_controller.h"
#include "game/audio/state/sound_state_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/effects/eaxsound.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::array {
void CSTATEMGR_CarState_DestroyCar(void* owner);
}  // namespace nfs::array
namespace nfs::audio {
void* NFS_THISCALL FindNodeByKey_4d96b0(void* self, void* key);
}  // namespace nfs::audio
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::world {
}  // namespace nfs::world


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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x004AF110, 104 bytes. When the audio flag 0x008F86F8 is set, picks the
// sound owner of the car by its kind +0x228 (switch at 0x004AF129, table
// 0x004AF178: kinds 0..3 read 0x00911F68..0x00911F74, any other kind
// 0x00911F90), finds the car's connection in it (0x004D96B0, thiscall,
// `ret 0x4`) and, when both exist, calls the connection's slot +0x1C
// (thiscall, no argument); then destroys the car state (0x004F3200, cdecl,
// one argument). Stdcall, `ret 0x4`.
using Destroy4af110FindFn = void* NFS_THISCALL(void* owner, void* car);
using Destroy4af110SlotFn = void NFS_THISCALL(void* connection);
using Destroy4af110StateFn = void(void* car);

void NFS_STDCALL DestroyCar_4af110(void* car) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    void* owner;
    switch (At<unsigned>(car, 0x228)) {
    case 0u: owner = NFS_OBJ(bss_00911F68); break;
    case 1u: owner = NFS_OBJ(bss_00911F6C); break;
    case 2u: owner = NFS_OBJ(bss_00911F70); break;
    case 3u: owner = Global<void*>(NFS_AT(bss_00911F74)); break;
    default: owner = NFS_OBJ(bss_00911F90); break;
    }
    if (owner != nullptr) {
        void* const connection =
            ::nfs::Named<Destroy4af110FindFn>(&::nfs::audio::FindNodeByKey_4d96b0)(owner, car);
        if (connection != nullptr) {
            Slot<Destroy4af110SlotFn>(connection, 0x1c)(connection);
        }
    }
    ::nfs::Named<Destroy4af110StateFn>(&::nfs::array::CSTATEMGR_CarState_DestroyCar)(car);
}


namespace {

using Make4befa0LargestFn = int(unsigned pool);
using Make4befa0DumpFn = void(unsigned pool, unsigned zero, unsigned limit);
using Make4befa0AllocFn = void*(unsigned size, unsigned flags);

// The 0x28-byte sound object of both factories below: flags 0x1000, or
// 0x1040 when the argument is set; the pool word 0x008EE558 low nibble is
// added when bLargestMalloc (0x00464080) allows 0x28 bytes (signed `jl`),
// else the pool is dumped first (0x00464A50, pool, 0, 0x7FFFFFFF). A
// block gets SndBase (0x004D61D0, thiscall), +0x24 = 0 and the vtable.
template <auto kVtable>
void* MakeSound4befa0(int placed) {
    const unsigned flags = placed == 0 ? 0x1000u : 0x1040u;
    void* block;
    if (::nfs::CodeAt<Make4befa0LargestFn>(0x00464080u)(
            Global<unsigned>(NFS_AT(data_008EE558))) >= 0x28) {
        block = ::nfs::CodeAt<Make4befa0AllocFn>(0x00465a70u)(
            0x28, (Global<unsigned>(NFS_AT(data_008EE558)) & 0xfu) + flags);
    } else {
        ::nfs::CodeAt<Make4befa0DumpFn>(0x00464a50u)(
            Global<unsigned>(NFS_AT(data_008EE558)), 0, 0x7fffffffu);
        block = ::nfs::CodeAt<Make4befa0AllocFn>(0x00465a70u)(0x28, flags);
    }
    if (block == nullptr) {
        return nullptr;
    }
    reinterpret_cast<::nfs::audio::SoundController*>(block)->Initialize();
    At<unsigned>(block, 0x24) = 0;
    At<unsigned>(block, 0x0) = kVtable.Address();
    return block;
}

}  // namespace

// 0x004BF100, 283 bytes. Factory of the sound object with vtable
// 0x00896DFC (see MakeSound4befa0); the name word 0x008EE784 goes to the
// dead argument slot. The EH frame only unwinds. Cdecl, one stack
// argument, the object in eax.
void* Make_4bf100(int placed) {
    return MakeSound4befa0<NFS_COPY_LOCATION(rdata_00896DFC)>(placed);
}



// 0x004C2100, 111 bytes. Walks the car list 0x00913DB4 (count 0x00913DBC,
// both re-read each step). A car whose +0x228 is clear is counted and
// offered to 0x00911F68 slot +0xC (thiscall, `ret 0x4`); an answer object
// gets the car (re-read) through its own slot +0xC. The walk ends after
// the second such car when Sim::GetUserMode (0x006E8DF0, cdecl) is 1, or
// after the first when it is not. Cdecl, no arguments.
using Offer4c2100Fn = void* NFS_THISCALL(void* object, void* car);
using Offer4c2100ModeFn = unsigned ();

void OfferCars_4c2100() {
    int counted = 0;
    for (int i = 0; i < PlayerCarSoundRegistry().count; ++i) {
        void* const car = reinterpret_cast<void**>(PlayerCarSoundRegistry().data)[i];
        if (At<int>(car, 0x228) != 0) {
            continue;
        }
        void* const picker = NFS_OBJ(bss_00911F68);
        ++counted;
        void* const answer = Slot<Offer4c2100Fn>(picker, 0xc)(picker, car);
        if (answer == nullptr) {
            continue;
        }
        Slot<Offer4c2100Fn>(answer, 0xc)(answer,
                                         reinterpret_cast<void**>(PlayerCarSoundRegistry().data)[i]);
        if (::nfs::sim::SimulationWorld::UserMode() == 1 &&
            counted == 2) {
            return;
        }
        if (::nfs::sim::SimulationWorld::UserMode() != 1 &&
            counted == 1) {
            return;
        }
    }
}



}  // namespace nfs::audio

NFS_BIND_CODE(0x004af110, nfs::audio::DestroyCar_4af110);
NFS_DIAGNOSTIC_CODE(0x004af110, nfs::audio::DestroyCar_4af110);
NFS_BIND_CODE(0x004bf100, nfs::audio::Make_4bf100);
NFS_DIAGNOSTIC_CODE(0x004bf100, nfs::audio::Make_4bf100);
NFS_BIND_CODE(0x004c2100, nfs::audio::OfferCars_4c2100);
NFS_DIAGNOSTIC_CODE(0x004c2100, nfs::audio::OfferCars_4c2100);

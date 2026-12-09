#include "game/audio/controllers/pathfinder_voice_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/frontend/manager/manager.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL CaptureData_74b640(void* self, unsigned across, unsigned down);
}  // namespace nfs::world



// PickBank, zEAXSound2.obj.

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

}  // namespace

using TunerCar4df6d0Fn = void* NFS_THISCALL(void* sound, int which);
using Capture4df6d0Fn = void NFS_THISCALL(void* accessor, unsigned first,
                                          unsigned second);
using Field4df6d0Fn = int NFS_THISCALL(void* accessor, unsigned index);

// 0x004DF6D0, 244 bytes. Picks the music bank +0x11C. In game (+0x150 is
// 1) the bank is field 0 of the parameter accessor 0x00914A30 captured for
// the player tuner car's attributes (+0x40, +0x44 of its +0x34), 0 when
// any link is missing; it is stored when it is in 0..13 and either differs
// from the current one or the current stream 0x009121D8[+0x13C] is in
// state 1. Out of game, bit 9 of [0x0091CF90]+0x12C forces bank 13;
// otherwise the front end state picks 9 for 2, 10 for 3 and 4, 12 for 5
// and 11 for anything else. Thiscall, `ret 0x4`; the stack word is not
// read.
void SFXObj_PFEATrax::SelectMusicBank() {
    auto* const self = this;
    if (At<int>(self, 0x150u) == 1) {
        int bank = 0;
        void* const car = ::nfs::CodeAt<TunerCar4df6d0Fn>(0x004af050u)(
            NFS_OBJ(bss_00911FA8, .field_00), 0);
        if (car != nullptr) {
            void* const attributes = At<void*>(car, 0x34u);
            if (attributes != nullptr &&
                Global<void*>(NFS_AT(bss_00914A30, __builtin_offsetof(::nfs::copy::Bss_00914A30, field_0C))) != nullptr) {
                void* const accessor = reinterpret_cast<void*>(NFS_AT(bss_00914A30));
                ::nfs::Named<Capture4df6d0Fn>(&::nfs::world::CaptureData_74b640)(
                    accessor, At<unsigned>(attributes, 0x40u),
                    At<unsigned>(attributes, 0x44u));
                bank = ::nfs::CodeAt<Field4df6d0Fn>(0x0073d810u)(accessor,
                                                                 0);
            }
        }
        if (At<int>(self, 0x11cu) == bank) {
            const unsigned index = field_13c;
            void* const stream = pathfinder_voices::Slot(index);
            if (At<int>(stream, 0x38u) != 1) {
                return;
            }
        }
        if (bank < 0xe && bank >= 0) {
            At<int>(self, 0x11cu) = bank;
        }
        return;
    }
    if (((At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12cu) >> 9) & 1u) !=
        0) {
        At<int>(self, 0x11cu) = 0xd;
        return;
    }
    switch (::nfs::frontend::FEManager::Current()->GarageType()) {
    case 2:
        At<int>(self, 0x11cu) = 0x9;
        return;
    case 3:
    case 4:
        At<int>(self, 0x11cu) = 0xa;
        return;
    case 5:
        At<int>(self, 0x11cu) = 0xc;
        return;
    default:
        At<int>(self, 0x11cu) = 0xb;
        return;
    }
}

// Native callers still pass a stack word that the bank selection does not use.
void NFS_THISCALL SelectMusicBankEntry(SFXObj_PFEATrax* self, float) {
    self->SelectMusicBank();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004df6d0, nfs::audio::SelectMusicBankEntry);
NFS_DIAGNOSTIC_CODE(0x004df6d0, nfs::audio::SelectMusicBankEntry);

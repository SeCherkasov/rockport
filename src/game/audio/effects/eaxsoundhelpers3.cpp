#include "game/audio/state/engine_sound_registries.h"
#include "game/audio/nis/nis_audio_cues.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/banks/audio_module_installer.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/math/sampling/average.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
Collection* FindCollectionOrDefault(unsigned class_key, unsigned collection_key);;
using FindCollectionOrDefaultFn = Collection*(unsigned class_key, unsigned collection_key);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int FlagClear_81d51c();
int SpeakerCount_81b190();
void* NFS_STDCALL Lookup_4aeaa0(unsigned key);
}  // namespace nfs::audio



// Attach, Check, Construct, Delete and others, zEAXSound.obj.

namespace nfs::audio {
namespace {

using AnswerFn = void* NFS_THISCALL(void* self);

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

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
}  // namespace


}  // namespace nfs::audio

namespace nfs::audio {


}  // namespace nfs::audio

namespace nfs::audio {


}  // namespace nfs::audio

namespace nfs::audio {


}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B67E0, 36 bytes. vtable 0x00896EA0 slot 4. Keep the argument at
// +0x2C when its record (slot +0x4, thiscall) carries kind 1 in bits
// 4..15. thiscall, `ret 0x4`.
void NFS_THISCALL Keep_4b67e0(void* self, void* item) {
    void* const record = Slot<AnswerFn>(item, 0x4)(item);
    if (((At<int>(record, 0x0) >> 4) & 0xfff) == 1) {
        At<void*>(self, 0x2c) = item;
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using PointerFn = void NFS_THISCALL(void* self, void* pointer);

}  // namespace

// 0x004B6820, 50 bytes. vtable 0x00896EA0 slot 7. Copy the word +0x1C of
// the object at +0x14 into +0x28, then hand the object at +0x2C the
// addresses +0x30, +0x50 and +0x40 through its slots +0x38, +0x40 and
// +0x3C (thiscall, one stack word each). thiscall, bare `ret`.
void NFS_THISCALL Publish_4b6820(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<unsigned>(self, 0x28) = At<unsigned>(At<void*>(self, 0x14), 0x1c);
    void* target = At<void*>(self, 0x2c);
    Slot<PointerFn>(target, 0x38)(target, at + 0x30);
    target = At<void*>(self, 0x2c);
    Slot<PointerFn>(target, 0x40)(target, at + 0x50);
    target = At<void*>(self, 0x2c);
    Slot<PointerFn>(target, 0x3c)(target, at + 0x40);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B8D10, 55 bytes. When both 0x008F86F8 and 0x008F86FC are set, look
// up the object 0x40000050 (0x004AEAA0, stdcall, `ret 0x4`) and pass it the
// three arguments and a zero (0x004F0990, thiscall, `ret 0x10`). The one
// caller (0x006EF4F4) does not read eax. stdcall, `ret 0xc`.
using Play4b8d10LookupFn = void* NFS_STDCALL(unsigned id);

void NFS_THISCALL Play_4b8d10(void* /*self*/, unsigned first, unsigned second,
                             unsigned third) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u ||
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0u) {
        return;
    }
    void* const object =
        ::nfs::Named<Play4b8d10LookupFn>(&::nfs::audio::Lookup_4aeaa0)(0x40000050u);
    SFXObj_NISStream::RequestWithProgress(
        static_cast<SFXObj_NISStream*>(object), first, second, third, 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// 0x004AEAA0, EAXSound::GetSFXBase_Object: stdcall, `ret 0x4`.
using SfxBaseFn = void* NFS_STDCALL(unsigned key);

}  // namespace

// 0x004B8D50, 37 bytes. With sound up (0x008F86F8) and the SFX set there
// (0x008F86FC): fetch the SFX base object 0x40000050 and answer the byte at
// 0x00914340; otherwise 1. cdecl, bare `ret`.
unsigned char NFS_THISCALL Ready_4b8d50(void* /*self*/) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0u ||
        Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0u) {
        return 1u;
    }
    ::nfs::Named<SfxBaseFn>(&::nfs::audio::Lookup_4aeaa0)(0x40000050u);
    return NisAudioCues().playbackReady;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B9250, 36 bytes. Schedule the routine 0x004AF3B0 for the handle at
// +0x28 of [0x0091236C] (0x0081D17D, cdecl: handle, 0, 0, routine) and keep
// the answer at +0x34 of the same object, read again. cdecl, bare `ret`.

void Schedule_4b9250() {
    const int answer = AudioModuleInstaller::Prepare(
        At<void*>(NFS_OBJ(bss_00912270, .field_FC), 0x28), nullptr, 0,
        CodeAddress<AudioModuleInstaller::Relocate*>(0x004af3b0u));
    At<int>(NFS_OBJ(bss_00912270, .field_FC), 0x34) = answer;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B9280, 64 bytes. Nothing while the record at +0xFC has its byte
// +0x38 set. For a record of kind 3 a positive answer of 0x0081B190
// (cdecl) runs 0x004AF350; for kind 4 a positive answer of 0x0081D51C
// (cdecl) does so only while the byte at +0x10D is clear. 0x004AF350 is
// reached by a tail jump with this object in ecx, which it never reads
// (cdecl, bare `ret`). Thiscall, bare `ret`.
using Poll4b9280Fn = int();

void NFS_THISCALL Poll_4b9280(void* self) {
    auto* const manager = static_cast<::nfs::copy::Bss_00912270*>(self);
    void* const record = manager->field_FC;
    if (At<unsigned char>(record, 0x38) != 0u) {
        return;
    }
    const int kind = At<int>(record, 0x0);
    if (kind == 3) {
        if (::nfs::Named<Poll4b9280Fn>(&::nfs::audio::SpeakerCount_81b190)() <= 0) {
            return;
        }
    } else if (kind == 4) {
        if (::nfs::Named<Poll4b9280Fn>(&::nfs::audio::FlagClear_81d51c)() <= 0 ||
            manager->field_10D != 0u) {
            return;
        }
    } else {
        return;
    }
    AemsManager::MarkCurrentLoaded();
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B9CD0, 63 bytes. Attaches a car record: while 0x00914620 is set,
// the record's collection handle at +0x214 (Attrib_HandleSetCollection
// 0x0045A760, thiscall, `ret 0x4`) takes the collection 0x50EAB0E6 found
// with the default [[0x00914618]] (0x00456050, cdecl); then EAXCar::Attach
// (0x004E4FD0, thiscall, `ret 0x4`) gets the record. Thiscall, `ret 0x4`
// (vtable 0x00896FA8 slot 23).
using Attach4b9cd0SetFn = void NFS_THISCALL(void* handle, void* collection);

void NFS_THISCALL Attach_4b9cd0(void* self, void* record) {
    if (Global<int>(NFS_ADDR(PickedEngineSoundKeys().count)) != 0) {
        void* const collection = ::nfs::Named<::nfs::attrib::FindCollectionOrDefaultFn>(
            &::nfs::attrib::FindCollectionOrDefault)(
            0x50eab0e6u, *Global<unsigned*>(NFS_ADDR(PickedEngineSoundKeys().data)));
        ::nfs::CodeAt<Attach4b9cd0SetFn>(0x0045a760u)(
            static_cast<unsigned char*>(record) + 0x214, collection);
    }
    static_cast<EaxCar*>(self)->Attach(static_cast<VehicleSoundState*>(record));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b67e0, nfs::audio::Keep_4b67e0);
NFS_DIAGNOSTIC_CODE(0x004b67e0, nfs::audio::Keep_4b67e0);
NFS_BIND_CODE(0x004b6820, nfs::audio::Publish_4b6820);
NFS_DIAGNOSTIC_CODE(0x004b6820, nfs::audio::Publish_4b6820);
NFS_BIND_CODE(0x004b8d10, nfs::audio::Play_4b8d10);
NFS_DIAGNOSTIC_CODE(0x004b8d10, nfs::audio::Play_4b8d10);
NFS_BIND_CODE(0x004b8d50, nfs::audio::Ready_4b8d50);
NFS_DIAGNOSTIC_CODE(0x004b8d50, nfs::audio::Ready_4b8d50);
NFS_BIND_CODE(0x004b9250, nfs::audio::Schedule_4b9250);
NFS_DIAGNOSTIC_CODE(0x004b9250, nfs::audio::Schedule_4b9250);
NFS_BIND_CODE(0x004b9280, nfs::audio::Poll_4b9280);
NFS_DIAGNOSTIC_CODE(0x004b9280, nfs::audio::Poll_4b9280);
NFS_BIND_CODE(0x004b9cd0, nfs::audio::Attach_4b9cd0);
NFS_DIAGNOSTIC_CODE(0x004b9cd0, nfs::audio::Attach_4b9cd0);

#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/banks/aems_manager.h"
#include "core/original_data/location.h"
#include "game/audio/mixer/nfsmixmapstate.h"
#include "game/audio/banks/stream_bank.h"
#include "core/field.h"
#include "game/audio/effects/sfx_object.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "core/x87.h"
#include "game/audio/vehicle/carsfx_windnoise.h"
#include "game/audio/legacy/class_00898c28.h"
#include "game/audio/legacy/class_00897098.h"
#include "game/audio/legacy/class_008992e4.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/audio/legacy/audiomem.h"


// Build, Construct, Create, Destroy and others, zEAXSound2.obj.

namespace nfs::audio {
namespace {

using ThisFn_4e9b20 = void NFS_THISCALL(void* self);

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004F41B0, 186 bytes. Builds the mix map: +0x38 takes +0x54, the map is
// preprocessed and its mixer memory allocated, every one of the thirteen
// map states (counts at +0x4..+0x34, reread each pass) creates its slots
// through 0x004F16F0, the input arrays are allocated, each sub-state
// (0x60 bytes apart from the state's +0x5C) creates its sub and master mix
// channels, and the state procedures are set up before the tail call to
// 0x004E9960. 0x004E3520 is entered with the ecx 0x004E33B0 left alone
// (that body never writes ecx), which is the same sub-state. Thiscall, bare
// `ret`.
void NFS_THISCALL Build_4f41b0(void* self) {
    At<int>(self, 0x38u) = At<int>(self, 0x54u);
    NFSMixMap::CountWorkingBuffers(static_cast<NFSMixMap*>(self));
    NFSMixMap::AllocateWorkingBuffers(static_cast<NFSMixMap*>(self));
    for (int index = 0; index < 13; ++index) {
        const unsigned at = 0x4u + static_cast<unsigned>(index) * 4u;
        for (int slot = 0; slot < At<int>(self, at); ++slot) {
            NFSMixMap::CreateMainMapState(static_cast<NFSMixMap*>(
                self), index, At<int>(self, at), slot);
        }
    }
    NFSMixMap::AllocateDistinctInputs(static_cast<NFSMixMap*>(self));
    for (int index = 0; index < 13; ++index) {
        const unsigned at = 0x4u + static_cast<unsigned>(index) * 4u;
        unsigned offset = 0;
        for (int slot = 0; slot < At<int>(self, at); ++slot) {
            void* const sub =
                At<unsigned char*>(At<void**>(self, 0x5cu)[index], 0x5cu) +
                offset;
            NFSMixMapState::CreateSubMixChannels(static_cast<NFSMixMapState*>(sub));
            NFSMixMapState::CreateMasterMixChannels(static_cast<NFSMixMapState*>(sub));
            offset += 0x60u;
        }
    }
    NFSMixMap::InitializeStateChannels(static_cast<NFSMixMap*>(self));
    NFSMixMap::ResolveWorkingInputs(static_cast<NFSMixMap*>(self));
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F4A80, 21 bytes. Constructor: registers the member at +0x04
// (0x004EAFF0) and sets vtable 0x00899290. Thiscall, `ret`, answers this.
void* NFS_THISCALL Construct_4f4a80(void* self) {
    ::nfs::CodeAt<ThisFn_4e9b20>(0x004eaff0u)(
        static_cast<unsigned char*>(self) + 0x4u);
    At<unsigned>(self, 0x0u) = ::nfs::audio::kProximityEntryBaseDispatch.Address();
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F4AA0, 19 bytes. Unregisters the member at +0x04 (0x004F24D0, tail
// jump), passing null for a null this. Thiscall, `ret`.
void NFS_THISCALL Destroy_4f4aa0(void* self) {
    void* const member =
        self != nullptr ? static_cast<unsigned char*>(self) + 0x4u : nullptr;
    ::nfs::CodeAt<ThisFn_4e9b20>(0x004f24d0u)(member);
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PlainFn = void* NFS_THISCALL (void* self);

}  // namespace

// 0x004F4B70, 41 bytes. vtable 0x00898BBC slot 34. Stop everything
// (0x004F4AF0, thiscall); when the object at +0x44 is there, hand it 0
// (0x004AFEC0, thiscall, `ret 0x4`), call its slot +0x4 (thiscall, no
// stack words) and clear the field. Answers 1. thiscall, bare `ret`.

bool NFS_THISCALL Shutdown_4f4b70(void* self) {
    auto* const obj = static_cast<Class_00898C28*>(self);
    SFXObj::StopAll(static_cast<SFXObj*>(self));
    void* const held = obj->field_44;
    if (held != nullptr) {
        Class_00897098::SetReleaseListener(static_cast<Class_00897098*>(held), nullptr);
        void* const again = obj->field_44;
        Slot<PlainFn>(again, 0x4)(again);
        obj->field_44 = nullptr;
    }
    return true;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F4BB0, 25 bytes, slot 78 of 0x00898BBC. Stops all (0x004F4AF0);
// when it reports success clears the word at +0x44 and sets al to one.
// Otherwise eax is the callee's. Thiscall, `ret`.
unsigned NFS_THISCALL Stop_4f4bb0(void* self) {
    const unsigned stopped = SFXObj::StopAll(static_cast<SFXObj*>(self));
    if ((stopped & 0xffu) == 0u) {
        return stopped;
    }
    At<unsigned>(self, 0x44u) = 0u;
    return (stopped & 0xffffff00u) | 1u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F4CB0, 19 bytes. Byte-for-byte twin of 0x004F4AA0. Thiscall,
// `ret`.
void NFS_THISCALL Destroy_4f4cb0(void* self) {
    void* const member =
        self != nullptr ? static_cast<unsigned char*>(self) + 0x4u : nullptr;
    ::nfs::CodeAt<ThisFn_4e9b20>(0x004f24d0u)(member);
}

}  // namespace nfs::audio

namespace nfs::audio {
__attribute__((naked, noipa))
Class_008992E4::SourceRecord* NFS_THISCALL
Class_008992E4::SourceRecordEntry(Class_008992E4*) {
    constexpr unsigned offset = offsetof(Class_008992E4, source);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadPositionedSoundOwner(const Class_008992E4* sound) {
    return sound->field_20;
}

// 0x004F5200, 53 bytes. Constructor: the member at +0x4 (0x004EAFF0,
// thiscall), vtable 0x008992E4, the three words of the first argument at
// +0x10 (the two floats through the coprocessor, +0x14 and +0x18), the
// second argument at +0x20. thiscall, `ret 0x8`.
void* NFS_THISCALL Construct_4f5200(void* self, void* source,
                                    unsigned owner) {
    auto* const obj = static_cast<Class_008992E4*>(self);
    ::nfs::CodeAt<PlainFn>(0x004eaff0u)(
        static_cast<unsigned char*>(self) + 0x4);
    obj->field_0 = ::nfs::audio::kProximitySourceEntryDispatch.Address();
    const float first = At<float>(source, 0x4);
    const float second = At<float>(source, 0x8);
    obj->source.firstWord = At<unsigned>(source, 0x0);
    obj->source.second = first;
    obj->source.third = second;
    obj->field_20 = owner;
    return self;
}

}  // namespace nfs::audio

namespace nfs::shape34 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Shape 2. 0x004B8F80 ends on `ret 0x10`: four arguments on the stack and a
// this of its own, which is the pointer the original loads out of 0x00911FA8.
using AnnounceFn =
    unsigned NFS_THISCALL(void* self, void* object, int, int code, int);
// 0x004CA430 ends on `ret 4`: the registry in ecx, the object on the stack.

constexpr unsigned kAnnounce = 0x004b8f80u;
constexpr auto kAnnounceSelf = NFS_DATA_LOCATION(bss_00911FA8);
constexpr auto kFirstBaseVtable = NFS_DATA_LOCATION(rdata_008983E8);
constexpr auto kSecondBaseVtable = NFS_DATA_LOCATION(soundObjectBaseDispatch);

}  // namespace

// ---------------------------------------------------------------------------
// Shape 2.
// ---------------------------------------------------------------------------

template <auto Vtable, int Code>
void NFS_THISCALL AnnounceThenUnregister(void* self) {
    At<unsigned>(self, 0x00) = Vtable.Address();

    CodeAt<AnnounceFn>(kAnnounce)(
        Global<void*>(NFS_LOCATION_ADDRESS(kAnnounceSelf)), nullptr, 0, Code, 0);

    At<unsigned>(self, 0x00) = NFS_LOCATION_ADDRESS(kFirstBaseVtable);
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(self);
    At<unsigned>(self, 0x00) = NFS_LOCATION_ADDRESS(kSecondBaseVtable);
}


}  // namespace nfs::shape34

namespace nfs::shape34 {void NFS_THISCALL Destroy_4f66a0(void* self) {
    AnnounceThenUnregister<NFS_COPY_LOCATION(rdata_00899664, 0x1a4), 7>(self);
}

}  // namespace nfs::shape34

namespace nfs::shape34 {void NFS_THISCALL Destroy_4f7230(void* self) {
    AnnounceThenUnregister<NFS_COPY_LOCATION(rdata_00899664, 0x38c), 5>(self);
}

}  // namespace nfs::shape34

namespace nfs::audio {
namespace {// 0x004AC040, AudioAlloc: thiscall, `ret 0xc` (bytes, name, flag).
using PoolAllocFn = void* NFS_THISCALL(void* pool, unsigned bytes,
                                       const char* name, unsigned flag);

}  // namespace

// 0x004F7F30, 70 bytes. As 0x004F7EC0 with the name at 0x008EFB50 and
// vtable 0x00899610. cdecl, bare `ret`.
void* Create_4f7f30(int shared) {
    void* const block = ::nfs::CodeAt<PoolAllocFn>(0x004ac040u)(
        ::nfs::audio::kPool, 0x90u,
        Global<const char*>(NFS_AT(data_008EFB50)), shared != 0 ? 1u : 0u);
    if (block == nullptr) {
        return nullptr;
    }
    static_cast<StreamBank*>(block)->Construct();
    static_cast<StreamBank*>(block)->vtable = NFS_AT(rdata_00899610);
    return block;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f41b0, nfs::audio::Build_4f41b0);
NFS_DIAGNOSTIC_CODE(0x004f41b0, nfs::audio::Build_4f41b0);
NFS_BIND_CODE(0x004f4a80, nfs::audio::Construct_4f4a80);
NFS_DIAGNOSTIC_CODE(0x004f4a80, nfs::audio::Construct_4f4a80);
NFS_BIND_CODE(0x004f4aa0, nfs::audio::Destroy_4f4aa0);
NFS_DIAGNOSTIC_CODE(0x004f4aa0, nfs::audio::Destroy_4f4aa0);
NFS_BIND_CODE(0x004f4b70, nfs::audio::Shutdown_4f4b70);
NFS_DIAGNOSTIC_CODE(0x004f4b70, nfs::audio::Shutdown_4f4b70);
NFS_BIND_CODE(0x004f4bb0, nfs::audio::Stop_4f4bb0);
NFS_DIAGNOSTIC_CODE(0x004f4bb0, nfs::audio::Stop_4f4bb0);
NFS_BIND_CODE(0x004f4cb0, nfs::audio::Destroy_4f4cb0);
NFS_DIAGNOSTIC_CODE(0x004f4cb0, nfs::audio::Destroy_4f4cb0);
NFS_BIND_CODE(0x004f5200, nfs::audio::Construct_4f5200);
NFS_DIAGNOSTIC_CODE(0x004f5200, nfs::audio::Construct_4f5200);
NFS_BIND_CODE(0x004f66a0, nfs::shape34::Destroy_4f66a0);
NFS_DIAGNOSTIC_CODE(0x004f66a0, nfs::shape34::Destroy_4f66a0);
NFS_BIND_CODE(0x004f7230, nfs::shape34::Destroy_4f7230);
NFS_DIAGNOSTIC_CODE(0x004f7230, nfs::shape34::Destroy_4f7230);
NFS_BIND_CODE(0x004f7f30, nfs::audio::Create_4f7f30);
NFS_DIAGNOSTIC_CODE(0x004f7f30, nfs::audio::Create_4f7f30);

NFS_BIND_CODE(0x004f5250, nfs::audio::ReadPositionedSoundOwner);
NFS_DIAGNOSTIC_CODE(0x004f5250, nfs::audio::ReadPositionedSoundOwner);
NFS_BIND_CODE(0x004f5240, nfs::audio::Class_008992E4::SourceRecordEntry);
NFS_DIAGNOSTIC_CODE(0x004f5240, nfs::audio::Class_008992E4::SourceRecordEntry);

#include "game/audio/nis/nis_audio_cues.h"
#include "game/audio/registry/vehicle_sound_factories.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {

// game/stl/lists/listlink.cpp and game/stl/trees/treeops.cpp; by name, same reason.
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);

}  // namespace nfs::stl

namespace nfs::sweep26 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// -------------------------------------------------------------------------
// The audio-object base, inlined into all twenty-two constructors below.
//
// The two globals are cleared by every one of them, which is what says this
// is a base constructor and not a coincidence: an object's own constructor
// has no business zeroing a pair of file-static words, but a base that keeps
// a scratch pair does it every time it is built.
void ClearAudioBase(void* self) {
    At<unsigned short>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x0c) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x04) = 0u;
    At<unsigned char>(self, 0x08) = 0u;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0u;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0u;
}

}  // namespace



// 0x004F5A40, vtable 0x00899494.

// 0x004F6710, vtable 0x0089983C.
void* NFS_THISCALL Construct_4f6710(void* self) {
    ClearAudioBase(self);
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_00899664, 0x1d8);
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
    return self;
}



// 0x004F71B0, vtable 0x008999F0. "SFXObj_NISStream", 52 bytes.
//
// Three bytes of file-static state go with it -- 0x00914340..0x00914342 --
// on top of the pair the base clears. A stream object that is also the only
// one of its kind, then.
void* NFS_THISCALL Construct_4f71b0(void* self) {
    auto* const sfxobj_nisstream = static_cast<::nfs::audio::SFXObj_NISStream*>(self);
    ClearAudioBase(self);
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_00899664, 0x38c);
    sfxobj_nisstream->field_28 = 0u;
    ::nfs::audio::NisAudioCues().secondaryQueryRequested = 0u;
    ::nfs::audio::NisAudioCues().playbackReady = 0u;
    ::nfs::audio::NisAudioCues().secondaryQueryReady = 0u;
    sfxobj_nisstream->field_29 = 1u;
    At<unsigned>(self, 0x30) = 0u;
    return self;
}


// ===========================================================================
// The one-offs.
// ===========================================================================

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListLinkTailFn = decltype(::nfs::stl::ListLinkTail);

// 0x004F2B00. Eleven descriptors linked onto the tail of the list at
// 0x009145B0, in the order they appear -- a registration table written out
// as code rather than walked.
void RegisterStates() {
    void* const list = reinterpret_cast<void*>(NFS_AT_INT(bss_009145B0));
    auto& vehicles = audio::GetVehicleSoundFactories();
    const auto registerVehicle = [list](audio::VehicleSoundFactoryDescriptor& descriptor) {
        ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(
            list, reinterpret_cast<unsigned>(&descriptor.tag));
    };
    registerVehicle(vehicles.aiTuner);
    registerVehicle(vehicles.traffic);
    registerVehicle(vehicles.tuner);
    registerVehicle(vehicles.truck);
    registerVehicle(vehicles.police);
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, NFS_AT(data_008EF9C4));
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, NFS_AT(data_008EF9D4));
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, NFS_AT(data_008EF9E4));
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, NFS_AT(data_008EF9F4));
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, NFS_AT(data_008EFA04));
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, NFS_AT(data_008EFA28));
}

}  // namespace nfs::sweep26

NFS_BIND_CODE(0x004f6710, nfs::sweep26::Construct_4f6710);
NFS_DIAGNOSTIC_CODE(0x004f6710, nfs::sweep26::Construct_4f6710);
NFS_BIND_CODE(0x004f71b0, nfs::sweep26::Construct_4f71b0);
NFS_DIAGNOSTIC_CODE(0x004f71b0, nfs::sweep26::Construct_4f71b0);
NFS_BIND_CODE(0x004f2b00, nfs::sweep26::RegisterStates);
NFS_DIAGNOSTIC_CODE(0x004f2b00, nfs::sweep26::RegisterStates);

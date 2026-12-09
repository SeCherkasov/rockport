#include "game/array/element_lifetime.h"
#include "game/attrib/database/attribute_entries.h"
// 0x004AE3F0 -- SoundConn::Pkt_Car_Service::Pkt_Car_Service, of zEAXSound.obj.
//
// thiscall, one stack argument, `ret 0x4` at 0x004AE546, answering `this` in
// eax. The single argument is kept at +0x94 and nothing else is read.
//
// The one call is MSVC's vector constructor iterator at 0x007C90A0: four
// elements of 0x14 bytes at +0x44, built by 0x004AAA60 and torn down by
// 0x004690B0 if one of them throws. That accounts for +0x44..+0x93, which is
// why the argument lands at +0x94 and not before.
//
// Several fields are written twice at two widths -- +0xDC takes a word at
// 0x004AE467 and its low byte again at 0x004AE4EF -- and both are kept, since
// the second is what the object is left holding.
//
// The C++ exception frame (0x004AE3F0..0x004AE404 and the unregistration at
// 0x004AE53C) is unwind bookkeeping for that vector; the module is built
// -fno-exceptions.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/soundconn_pkt_car_service.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

void* NFS_THISCALL Pkt_Car_Service_Pkt_Car_Service(void* self, void* owner) {
    auto* const soundConnPktCarService = static_cast<::nfs::audio::SoundConn_Pkt_Car_Service*>(self);
    soundConnPktCarService->field_0 = NFS_AT(rdata_00896828);
    soundConnPktCarService->field_4 = 0;
    soundConnPktCarService->field_8 = 0;
    soundConnPktCarService->field_c = 0;
    soundConnPktCarService->field_10 = 0;
    soundConnPktCarService->field_14 = 0;
    soundConnPktCarService->field_18 = 1;
    soundConnPktCarService->field_2c = -1;
    soundConnPktCarService->field_30 = 0;
    soundConnPktCarService->field_34 = 0;
    soundConnPktCarService->field_38 = 0;
    soundConnPktCarService->field_3c = 0;
    ::nfs::StoreWord(self, 0x40u, 1.0f);

    ::nfs::array::ConstructElements(
        &At<unsigned char>(self, 0x44), 0x14u, 4,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x004aaa60u),
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&::nfs::attrib::HandleRelease));

    At<unsigned>(self, 0xdc) = 0;
    soundConnPktCarService->field_94 = owner;
    soundConnPktCarService->field_e0 = 0;
    soundConnPktCarService->field_e4 = 0;
    soundConnPktCarService->field_e8 = 0;
    soundConnPktCarService->field_f0 = 0;
    soundConnPktCarService->field_f4 = 0;
    soundConnPktCarService->field_f8 = 0;
    soundConnPktCarService->field_ef = 0;
    soundConnPktCarService->field_ee = 0;
    soundConnPktCarService->field_ed = 0;
    soundConnPktCarService->field_ec = 0;

    ::nfs::StoreWord(self, 0x28u, 1.0f);
    ::nfs::StoreWord(self, 0x24u, 1.0f);
    ::nfs::StoreWord(self, 0x20u, 1.0f);
    ::nfs::StoreWord(self, 0x1cu, 1.0f);

    soundConnPktCarService->field_b0 = 0;
    soundConnPktCarService->field_b4 = 0;
    soundConnPktCarService->field_a8 = 0;
    soundConnPktCarService->field_ac = 0;
    soundConnPktCarService->field_a0 = 0;
    soundConnPktCarService->field_a4 = 0;
    soundConnPktCarService->field_98 = 0;
    soundConnPktCarService->field_9c = 0;

    At<unsigned char>(self, 0xdc) = 0;
    soundConnPktCarService->field_da = 0;
    soundConnPktCarService->field_d9 = 0;
    soundConnPktCarService->field_d8 = 0;

    soundConnPktCarService->field_c4 = 0;
    soundConnPktCarService->field_c0 = 0;
    soundConnPktCarService->field_bc = 0;
    soundConnPktCarService->field_b8 = 0;
    soundConnPktCarService->field_d4 = 0;
    soundConnPktCarService->field_d0 = 0;
    soundConnPktCarService->field_cc = 0;
    soundConnPktCarService->field_c8 = 0;
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ae3f0, nfs::audio::Pkt_Car_Service_Pkt_Car_Service);
NFS_DIAGNOSTIC_CODE(0x004ae3f0, nfs::audio::Pkt_Car_Service_Pkt_Car_Service);

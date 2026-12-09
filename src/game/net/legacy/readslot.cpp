#include "game/net/legacy/bitstreamrecord.h"
#include "game/race/racers/racerslot.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"



namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00761700: thiscall, ret 0x10.
using SetUp761a80Fn = void NFS_THISCALL(void* self, int slot, int second,
                                        int third, const char* name);
// 0x004E4EA0 Attrib::Gen::pvehicle::pvehicle: thiscall, ret 0xc;
// 0x0045A430 Attrib::Instance::~Instance: thiscall.

namespace {

void DrainSlotPayload(void* stream) {
    unsigned ignoredKey;
    ::nfs::net::BitStreamRecord::ReadCounted(stream, &ignoredKey, 4u);

    unsigned flag = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &flag, 1u);
    if (flag != 0) {
        unsigned char ignoredCustomization[0x198];
        ::nfs::net::BitStreamRecord::ReadCounted(
            stream, ignoredCustomization, sizeof ignoredCustomization);
    }
}

}  // namespace

// 0x00761A80, 161 bytes. Reads a slot's state from `stream`: a 16-char
// name to set the slot up with, the vehicle key (+0xFA4), one flag bit
// (+0xFA8) and, when set, 0x198 bytes of customization (+0xFAC); then
// binds and releases a pvehicle for the key. thiscall, ret 0x8.
void NFS_THISCALL ReadSlot_761a80(void* self, int slot, void* stream) {
    char name[0x10];
    ::nfs::net::BitStreamRecord::ReadString(stream, name, 0x10u);

    if (slot < 0 || static_cast<unsigned>(slot) >=
                        ::nfs::race::kRacerSlotCount) {
        DrainSlotPayload(stream);
        return;
    }

    ::nfs::CodeAt<SetUp761a80Fn>(0x00761700u)(self, slot, 0, 0, name);
    auto* const entry = static_cast<::nfs::frontend::OnlineRacer*>(
        ::nfs::race::RacerSlotAtIndex(self, static_cast<unsigned>(slot)));
    if (entry == nullptr) {
        DrainSlotPayload(stream);
        return;
    }

    ::nfs::net::BitStreamRecord::ReadCounted(stream, &entry->field_fa4, 4u);
    unsigned flag = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &flag, 1u);
    const bool customized = flag != 0;
    entry->field_fa8 = customized;
    if (customized) {
        ::nfs::net::BitStreamRecord::ReadCounted(
            stream, &entry->field_fac, 0x198u);
    }
    unsigned handle[5];
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle), entry->field_fa4);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(handle));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00761a80, nfs::net::ReadSlot_761a80);
NFS_DIAGNOSTIC_CODE(0x00761a80, nfs::net::ReadSlot_761a80);

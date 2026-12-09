#include "game/message/events/nis_aerodynamics_requests.h"
#include "game/message/events/arena.h"
#include "game/lua/state/value_stack.h"
#include "core/hook.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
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

void* NFS_THISCALL NISAerodynamicsRequests::PublishBits(void* self, unsigned value) {
    unsigned* const w = static_cast<unsigned*>(self);
    w[0x1] = 0x10u;
    w[0x0] = NFS_AT(rdata_008A6E64, __builtin_offsetof(::nfs::copy::Rdata_008A6E64, field_0C));
    w[0x2] = value;
    Global<unsigned>(NFS_AT(bss_00937800)) = value;
    return self;
}

void NISAerodynamicsRequests::Record(void* message) {
    void* const entry = EventArena::Allocate(0x10);
    if (entry == nullptr) {
        return;
    }
    const float value = At<float>(message, 0x4);
    At<unsigned>(entry, 0x4) = 0x10u;
    At<float>(entry, 0x8) = value;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6E64, __builtin_offsetof(::nfs::copy::Rdata_008A6E64, field_0C));
    NFS_OBJ(bss_00937800) = value;
}

int NISAerodynamicsRequests::RecordFromScript(void* message) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(message)) != 1) {
        return 0;
    }
    void* const entry = EventArena::Allocate(0x10);
    if (entry == nullptr) {
        return 0;
    }
    const float value = static_cast<::nfs::lua::ValueStack*>(message)->Number(1);
    At<float>(entry, 0x8) = value;
    At<unsigned>(entry, 0x4) = 0x10u;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A6E64, __builtin_offsetof(::nfs::copy::Rdata_008A6E64, field_0C));
    NFS_OBJ(bss_00937800) = value;
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006229b0, nfs::message::NISAerodynamicsRequests::PublishBits);
NFS_DIAGNOSTIC_CODE(0x006229b0, nfs::message::NISAerodynamicsRequests::PublishBits);
NFS_BIND_CODE(0x0062da50, nfs::message::NISAerodynamicsRequests::Record);
NFS_DIAGNOSTIC_CODE(0x0062da50, nfs::message::NISAerodynamicsRequests::Record);
NFS_BIND_CODE(0x0062da90, nfs::message::NISAerodynamicsRequests::RecordFromScript);
NFS_DIAGNOSTIC_CODE(0x0062da90, nfs::message::NISAerodynamicsRequests::RecordFromScript);

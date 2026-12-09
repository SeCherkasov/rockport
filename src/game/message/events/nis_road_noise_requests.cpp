#include "game/nis/original_data/nis_road_noise_gate.h"
#include "game/message/events/nis_road_noise_requests.h"
#include "game/message/events/arena.h"
#include "game/lua/state/value_stack.h"
#include "game/math/scalar/integer_conversion.h"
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

void* NFS_THISCALL NISRoadNoiseRequests::Publish(void* self, unsigned first) {
    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A7044, __builtin_offsetof(::nfs::copy::Rdata_008A7044, field_10));
    At<unsigned>(self, 0x04) = 0x10u;
    At<unsigned>(self, 0x08) = first;
    *reinterpret_cast<unsigned*>(NFS_AT_INT(nisRoadNoiseGate)) = first;
    return self;
}

void NISRoadNoiseRequests::Record(void* message) {
    void* const entry = EventArena::Allocate(0x10);
    if (entry == nullptr) {
        return;
    }
    const unsigned first = At<unsigned>(message, 0x4);
    At<unsigned>(entry, 0x4) = 0x10;
    At<unsigned>(entry, 0x0) = NFS_AT(rdata_008A7044, __builtin_offsetof(::nfs::copy::Rdata_008A7044, field_10));
    At<unsigned>(entry, 0x8) = first;
    NFS_OBJ(nisRoadNoiseGate) = first;
}

int NISRoadNoiseRequests::RecordFromScript(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    void* const record = EventArena::Allocate(0x10);
    if (record == nullptr) {
        return 0;
    }
    const int value =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    At<unsigned>(record, 0x4) = 0x10u;
    At<unsigned>(record, 0x0) = NFS_AT(rdata_008A7044, __builtin_offsetof(::nfs::copy::Rdata_008A7044, field_10));
    At<int>(record, 0x8) = value;
    Global<int>(NFS_AT(nisRoadNoiseGate)) = value;
    return 0;
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006234b0, nfs::message::NISRoadNoiseRequests::Publish);
NFS_DIAGNOSTIC_CODE(0x006234b0, nfs::message::NISRoadNoiseRequests::Publish);
NFS_BIND_CODE(0x0062e9f0, nfs::message::NISRoadNoiseRequests::Record);
NFS_DIAGNOSTIC_CODE(0x0062e9f0, nfs::message::NISRoadNoiseRequests::Record);
NFS_BIND_CODE(0x0062ea30, nfs::message::NISRoadNoiseRequests::RecordFromScript);
NFS_DIAGNOSTIC_CODE(0x0062ea30, nfs::message::NISRoadNoiseRequests::RecordFromScript);

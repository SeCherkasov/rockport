#pragma once

#include "game/audio/connections/car_sound_connection.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/math/vectors/spanvector.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL Pkt_Car_Service_Pkt_Car_Service(void*, void*);
void NFS_THISCALL Destroy_4ae660(void*);
}

namespace nfs::audio::carconnectiondetail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class T> volatile T& At(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
inline unsigned Word(const void* base, unsigned offset = 0) {
    unsigned value;
    asm volatile("movl (%1,%2),%0" : "=r"(value) : "r"(base), "r"(offset) : "memory");
    return value;
}
// Raw stores can target fields whose accepted state type is float.
inline void Store(void* base, unsigned offset, unsigned value) {
    asm volatile("movl %2,(%0,%1)" : : "r"(base), "r"(offset), "r"(value) : "memory");
}
inline unsigned char Byte(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned char*>(static_cast<const unsigned char*>(base) + offset);
}
inline unsigned OwnTable() { return NFS_AT_INT(rdata_00897740); }
using MemberFn = void NFS_THISCALL(void*);
using ReferenceCtorFn = void* NFS_THISCALL(void*, unsigned);
using ReferenceSetFn = void* NFS_THISCALL(void*, void*);
using NewFn = void*(unsigned);
using FailedFastFn = void(void*, unsigned);
using FailedStateFn = void(void*, const char*, unsigned);
using FailedEventFn = void(void*, unsigned);
using EventFn = void* NFS_THISCALL(void*);

inline void ReleaseReference(void* reference) {
    CodeAt<MemberFn>(0x007831e0u)(reference);
}
inline void UnregisterMember(void* member) {
    CodeAt<MemberFn>(0x004c96d0u)(member);
}
}

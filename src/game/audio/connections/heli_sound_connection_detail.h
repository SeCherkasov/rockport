#pragma once

#include "game/audio/connections/heli_sound_connection.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/transforms/transform.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL ConstructHeliState_4ca090(void*, unsigned, unsigned);
void* NFS_THISCALL FindNodeByKey_4d96b0(void*, void*);
}
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::audio::heliconnectiondetail {
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
inline unsigned Word(const void* base, unsigned offset = 0) {
    unsigned value;
    asm volatile("movl (%1,%2),%0" : "=r"(value) : "r"(base), "r"(offset) : "memory");
    return value;
}
inline void* Interior(void* base, unsigned offset) { return static_cast<unsigned char*>(base) + offset; }
using MemberFn = void NFS_THISCALL(void*);
using ReferenceCtorFn = void* NFS_THISCALL(void*, unsigned);
using ReferenceSetFn = void* NFS_THISCALL(void*, void*);
using NewFn = void*(unsigned);
using FailedFastFn = void(void*, unsigned);
using FailedStateFn = void(void*, const char*, unsigned);
using RequestFn = unsigned NFS_THISCALL(void*, unsigned);
inline unsigned OwnTable() { return kHelicopterConnectionDispatch.Address(); }
inline void ReleaseReference(void* reference) { CodeAt<MemberFn>(0x007831e0)(reference); }
inline void UnregisterMember(void* member) { CodeAt<MemberFn>(0x004c9750)(member); }
}

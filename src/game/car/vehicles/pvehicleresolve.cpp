#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// Resolve, zSim.obj.

// zSim.obj: resolving a vehicle's words through its pvehicle attributes.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Attrib::Instance as the original lays it in its frame.
struct Instance6eee00 {
    unsigned words[5];
};

using Test6eee00Fn = unsigned char NFS_THISCALL(void* self,
                                                Instance6eee00* handle);
using Resolve6eee00Fn = unsigned char(Instance6eee00* handle, void* out);

}  // namespace

// 0x006EEE00, 126 bytes. A pvehicle instance of the key at +0x0
// (0x004E4EA0 with 0, 0) is offered to the tuning at +0x8 when there is
// one (0x0056F210, its answer unread), then 0x00679580 resolves it into
// `out`; the instance is released (Attrib::Instance::~Instance) and that
// answer comes back in al. Thiscall, one stack word, `ret 0x4`; the EH
// frame only unwinds.
unsigned char NFS_THISCALL Resolve_6eee00(void* self, void* out) {
    Instance6eee00 handle;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(&handle), At<unsigned>(self, 0x0));
    void* const tuning = At<void*>(self, 0x8);
    if (tuning != nullptr) {
        ::nfs::CodeAt<Test6eee00Fn>(0x0056f210u)(tuning, &handle);
    }
    const unsigned char answer =
        ::nfs::CodeAt<Resolve6eee00Fn>(0x00679580u)(&handle, out);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(&handle));
    return answer;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x006eee00, nfs::ai::Resolve_6eee00);
NFS_DIAGNOSTIC_CODE(0x006eee00, nfs::ai::Resolve_6eee00);

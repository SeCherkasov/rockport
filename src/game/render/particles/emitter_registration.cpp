#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emittergroup.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
}

namespace nfs::render {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}

void EmitterSystem::RegisterGroup(EmitterGroup* group) {
    auto* const head = reinterpret_cast<unsigned char*>(this) + 0x378;
    if (stl::RingPositionOf(head, group) != 0) return;
    void* const tail = At<void*>(head, 4);
    At<void*>(tail, 0) = group;
    At<void*>(head, 4) = group;
    At<void*>(group, 4) = tail;
    At<void*>(group, 0) = head;
    ++field_390;
    void* const holder = At<void*>(group, 0x70);
    field_394 += static_cast<int>(::nfs::Named<decltype(attrib::ArrayGetCount)>(
        &attrib::ArrayGetCount)(At<const attrib::Array*>(holder, 8)));
}

void EmitterSystem::UnregisterGroup(EmitterGroup* group) {
    auto* const head = reinterpret_cast<unsigned char*>(this) + 0x378;
    if (stl::RingPositionOf(head, group) == 0) return;
    // The original removes only the group count; the emitter count is
    // decremented when the group's children are released.
    At<unsigned>(this, 0x390) -= 1u;
    void* const next = At<void*>(group, 0);
    void* const previous = At<void*>(group, 4);
    At<void*>(previous, 0) = next;
    At<void*>(next, 4) = previous;
}
}

namespace nfs::file {
void NFS_THISCALL EmitterSystem_AddEmitterGroup(void* self, void* node) {
    static_cast<render::EmitterSystem*>(self)->RegisterGroup(
        static_cast<render::EmitterGroup*>(node));
}
void NFS_THISCALL Detach_503cd0(void* self, void* node) {
    static_cast<render::EmitterSystem*>(self)->UnregisterGroup(
        static_cast<render::EmitterGroup*>(node));
}
}
NFS_BIND_CODE(0x00503c80, nfs::file::EmitterSystem_AddEmitterGroup);
NFS_DIAGNOSTIC_CODE(0x00503c80, nfs::file::EmitterSystem_AddEmitterGroup);
NFS_BIND_CODE(0x00503cd0, nfs::file::Detach_503cd0);
NFS_DIAGNOSTIC_CODE(0x00503cd0, nfs::file::Detach_503cd0);

#include "game/ai/actions/registered_activity_tables.h"
#include "core/hook.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original.h"
#include "game/init/legacy/class_008a68cc.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::message {
unsigned* MBreakerStopCops__GetKind(unsigned* out);
void* NFS_THISCALL Post_654af0(void* self, unsigned word);
}  // namespace nfs::message



// An event destructor of zMain.obj: the one that tells the cop manager the
// breaker has stopped. Belongs next to init/eventdestructors.cpp; its
// deleting destructor is 0x0062AF60.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The 0x24-byte message built on the frame at 0x00620E78..0x00620EA7:
// kind, port (0 until the post writes it), size, a zero word, the
// position, and the event's +0xC and +0x8.
struct BreakerMessage {
    unsigned kind;
    unsigned port;
    unsigned size;
    unsigned zero;
    unsigned position[3];
    unsigned second;
    unsigned first;
};

}  // namespace

// 0x005CC240 stringhash32: cdecl, one word.
using Hash620df0Fn = unsigned(const char* text);
// 0x00405B70 MBreakerStopCops::_GetKind: cdecl, the out word.
using Kind620df0Fn = unsigned*(unsigned* out);
// 0x00654AF0 (message/post.cpp): thiscall, the port word, `ret 4`;
// its answer is not read.
using Post620df0Fn = void* NFS_THISCALL(void* message, unsigned port);
// 0x005E4850 (math/geom.cpp ClearFlagWithinSphere): thiscall, the point
// and the radius, `ret 8`.
using Clear620df0Fn = void NFS_THISCALL(void* self, const unsigned* point,
                                        unsigned radius);

// 0x00620DF0, 238 bytes. Destructor body: vtable 0x008A68CC; the position
// words at +0x10..+0x18 are copied, "AICopManager" (0x00891664) hashed,
// and an MBreakerStopCops message of the position, +0xC and +0x8 posted
// to that port (0x00654AF0). Then the manager at [0x0091E00C] (no null
// test) clears the flag of whatever lies within 20.0 (0x41A00000) of the
// copy (0x005E4850), and the base vtable 0x008A66F8 goes back. Thiscall,
// no stack words, bare `ret`. The EH frame only unwinds.
void NFS_THISCALL Destroy_620df0(void* self) {
    auto* const obj = static_cast<::nfs::init::Class_008A68CC*>(self);
    obj->field_0 = NFS_AT(rdata_008A68C0, __builtin_offsetof(::nfs::copy::Rdata_008A68C0, field_0C));
    unsigned position[3];
    position[0] = obj->field_10;
    position[1] = obj->field_14;
    position[2] = obj->field_18;
    const unsigned port = ::nfs::Named<Hash620df0Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name))));
    BreakerMessage message;
    message.first = obj->field_8;
    message.second = obj->field_c;
    ::nfs::Named<Kind620df0Fn>(&::nfs::message::MBreakerStopCops__GetKind)(&message.kind);
    message.port = 0;
    message.zero = 0;
    message.size = 0x24;
    message.position[0] = position[0];
    message.position[1] = position[1];
    message.position[2] = position[2];
    ::nfs::Named<Post620df0Fn>(&::nfs::message::Post_654af0)(&message, port);
    ::nfs::CodeAt<Clear620df0Fn>(0x005e4850u)(static_cast<void*>(::nfs::attrib::GameplayManager::Current()),
                                              position, 0x41a00000u);
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00620DF0, nfs::init::Destroy_620df0);
NFS_DIAGNOSTIC_CODE(0x00620DF0, nfs::init::Destroy_620df0);

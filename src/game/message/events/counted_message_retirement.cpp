#include "game/message/events/e911_call_event.h"
#include "game/message/events/vector_event.h"

#include "core/hook.h"
#include "game/message/events/arena.h"

namespace nfs::message {
E911CallEvent* E911CallEvent::Retire(const volatile unsigned char& flags) {
    Release(this);
    if ((flags & 1u) != 0) {
        EventArena::RetireCharge(unk_04);
    }
    return this;
}

E911CallEvent* NFS_THISCALL E911CallEvent::RetireStorage(
    E911CallEvent* self, unsigned flags) {
    return self->Retire(*reinterpret_cast<const volatile unsigned char*>(&flags));
}

VectorEvent* VectorEvent::Retire(const volatile unsigned char& flags) {
    Destroy();
    if ((flags & 1u) != 0) {
        EventArena::RetireCharge(field_4);
    }
    return this;
}

VectorEvent* NFS_THISCALL VectorEvent::RetireStorage(
    VectorEvent* self, unsigned flags) {
    return self->Retire(*reinterpret_cast<const volatile unsigned char*>(&flags));
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006400f0, nfs::message::E911CallEvent::RetireStorage);
NFS_DIAGNOSTIC_CODE(0x006400f0, nfs::message::E911CallEvent::RetireStorage);
NFS_BIND_CODE(0x0062d870, nfs::message::VectorEvent::RetireStorage);
NFS_DIAGNOSTIC_CODE(0x0062d870, nfs::message::VectorEvent::RetireStorage);

#include "game/net/sessions/runtime_storage.h"
#include "game/frontend/online/onlineracer.h"
#include "game/net/sessions/session_ring_owner.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
void Shutdown_7a12e0();
}  // namespace nfs::net



// CalmAllHolders, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// The block 0x007361E0 writes out four times, once per holder. A state of
// four, six, five or nothing is left where it stands; anything else is put
// back to nothing. The countdown at +0x1170 is set either way, and a holder
// that is not there is passed over.
inline void CalmHolder_7361e0(void* holder) {
    if (holder == nullptr) {
        return;
    }
    const int state = static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_1144;
    if (state != 4 && state != 6 && state != 0 && state != 5) {
        static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_1144 = 0;
    }
    At<int>(holder, 0x1170) = 12;
}

// 0x007361E0. Four holders calmed and a fifth given a state of its own. The
// whole thing is skipped unless the byte at +0x118 says one or the object at
// 0x009B42A4 answers; the four are touched only while the switch at 0x009B416C
// stands.
//
// The state the fifth is given is five when that byte says one and four when
// it does not, so the arm that follows it -- the one guarded by a state of two
// -- can never be reached. It is written out because the original has it: the
// three numbers there say what a state of two would have meant.
unsigned char NFS_THISCALL CalmAllHolders_7361e0(void* self) {
    const int ready = ::nfs::Named<int NFS_THISCALL(void*)>(&::nfs::net::Availability_78b260)(
        ::nfs::OpaqueAt<unsigned char>(static_cast<int>(::nfs::net::SessionRingOwner::GlobalAddress())));
    if (At<unsigned char>(self, 0x118) != 1 && ready == 0) {
        return 0;
    }

    if (Global<int>(NFS_AT(networkServerMode)) != 0) {
        CalmHolder_7361e0(At<void*>(self, 0x08));
        CalmHolder_7361e0(At<void*>(self, 0x0c));
        CalmHolder_7361e0(At<void*>(self, 0x10));
        CalmHolder_7361e0(At<void*>(self, 0x14));
    }

    void* const leader = At<void*>(self, 0x04);
    const int state = static_cast<::nfs::frontend::OnlineRacer*>(leader)->field_1144;
    const int wanted = At<unsigned char>(self, 0x118) != 1 ? 4 : 5;
    if (state != 4 && state != 6 && state != 0 && state != 5 &&
        wanted != state) {
        static_cast<::nfs::frontend::OnlineRacer*>(leader)->field_1144 = wanted;
        if (wanted == 2) {
            At<int>(leader, 0x1258) = 0x13880;
            At<int>(leader, 0x1254) = 0x5dc0;
            static_cast<::nfs::frontend::OnlineRacer*>(leader)->field_1260 = 0;
        }
    }
    At<int>(leader, 0x1170) = 12;

    ::nfs::Named<void()>(&::nfs::net::Shutdown_7a12e0)();
    At<int>(self, 0xc4) = 1;
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007361e0, nfs::world::CalmAllHolders_7361e0);
NFS_DIAGNOSTIC_CODE(0x007361e0, nfs::world::CalmAllHolders_7361e0);

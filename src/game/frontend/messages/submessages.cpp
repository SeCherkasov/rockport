#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL DispatchScreenMessage_5a4820(void* self, unsigned key, void* second, void* third, void* fourth);
void NFS_THISCALL RelayIndexedMessage_5724d0(void* self, unsigned message, unsigned, unsigned, unsigned);
}  // namespace nfs::frontend



// zFe2.obj: two relays that hand a four-word message to the object held at
// +0x1C, and answer nothing when there is none (`ret 0x10` straight
// away). Nothing in the image refers to either.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005724D0 (frontend/messageindex.cpp, RelayIndexedMessage_5724d0):
// thiscall, `ret 0x10`. Its `or edx,-1` writes edx before any read.
using Relay585670Fn = void NFS_THISCALL(void* self, unsigned message,
                                        unsigned second, unsigned third,
                                        unsigned fourth);

// 0x00585670, 15 bytes. Relay to 0x005724D0 on [this+0x1C] (tail jump),
// skipped when that is null. Thiscall, `ret 0x10`.
void NFS_THISCALL Relay_585670(void* self, unsigned message, unsigned second,
                               unsigned third, unsigned fourth) {
    void* const inner = At<void*>(self, 0x1c);
    if (inner == nullptr) {
        return;
    }
    ::nfs::Named<Relay585670Fn>(&::nfs::frontend::RelayIndexedMessage_5724d0)(inner, message, second, third,
                                              fourth);
}

// 0x005A4820 (frontend/lobbyscreendispatch.cpp,
// DispatchScreenMessage_5a4820): thiscall, `ret 0x10`.
using Relay5a8af0Fn = void NFS_THISCALL(void* self, unsigned message,
                                        void* second, void* third,
                                        void* fourth);

// 0x005A8AF0, 15 bytes. Relay to 0x005A4820 on [this+0x1C] (tail jump),
// skipped when that is null. Thiscall, `ret 0x10`.
void NFS_THISCALL Relay_5a8af0(void* self, unsigned message, void* second,
                               void* third, void* fourth) {
    void* const inner = At<void*>(self, 0x1c);
    if (inner == nullptr) {
        return;
    }
    ::nfs::Named<Relay5a8af0Fn>(&::nfs::frontend::DispatchScreenMessage_5a4820)(inner, message, second, third,
                                              fourth);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00585670, nfs::frontend::Relay_585670);
NFS_DIAGNOSTIC_CODE(0x00585670, nfs::frontend::Relay_585670);
NFS_BIND_CODE(0x005a8af0, nfs::frontend::Relay_5a8af0);
NFS_DIAGNOSTIC_CODE(0x005a8af0, nfs::frontend::Relay_5a8af0);

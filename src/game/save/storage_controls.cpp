#include "game/save/storage.h"
#include "game/save/requests.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::save {
namespace {
template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}
}

// 0x007F71BF: the callback can replace itself during phase one.
int StoragePhaseNotifications::Notify() {
    callback(1);
    return callback(2);
}

// 0x007F43FE: operation publication follows both callbacks, retaining EAX.
int SaveStorageBackend::SignalReady() {
    auto* const notifications = static_cast<StoragePhaseNotifications*>(
        Field<void*>(this, offsetof(SaveStorageBackend, device)));
    const int answer = notifications->Notify();
    Field<int>(this, offsetof(SaveStorageBackend, operation)) = 2;
    return answer;
}

void SaveStorageBackend::ConfigureAutosave(int mode) {
    if (mode == 1) {
        Field<unsigned char>(this, offsetof(SaveStorageBackend, autosave)) = 1;
        Field<int>(this, offsetof(SaveStorageBackend, operation)) = 0x80;
        return;
    }
    Field<unsigned char>(this, offsetof(SaveStorageBackend, autosave)) = 0;
    auto* const queue = Field<SaveRequestQueue*>(
        this, offsetof(SaveStorageBackend, requests));
    queue->Complete(0, 0, &mode);
}

unsigned SaveStorageBackend::UpdateFlags(unsigned which, unsigned bits) {
    if (which == 1) {
        Field<unsigned>(this, offsetof(SaveStorageBackend, deviceFlags)) |= bits;
        Field<unsigned>(this, offsetof(SaveStorageBackend, suppressedFlags)) &= ~bits;
    } else if (which == 2) {
        Field<unsigned>(this, offsetof(SaveStorageBackend, suppressedFlags)) |= bits;
        Field<unsigned>(this, offsetof(SaveStorageBackend, deviceFlags)) &= ~bits;
    } else {
        Field<unsigned>(this, offsetof(SaveStorageBackend, deviceFlags)) &= ~bits;
        Field<unsigned>(this, offsetof(SaveStorageBackend, suppressedFlags)) &= ~bits;
    }
    return ~bits;
}

// 0x007F5CF1 holds the device through its stop callback, then clears state.
unsigned SaveStorageBackend::StopOperation() {
    void* const heldDevice = Field<void*>(this, offsetof(SaveStorageBackend, device));
    void* const table = Field<void*>(heldDevice, 0);
    using Stop = unsigned NFS_THISCALL(void*);
    const unsigned answer = Field<Stop*>(table, 0x6c)(heldDevice);
    Field<int>(this, offsetof(SaveStorageBackend, operation)) = 0;
    Field<unsigned>(this, offsetof(SaveStorageBackend, step)) = 0;
    return answer;
}

}  // namespace nfs::save

namespace nfs::net {
int NFS_THISCALL Signal_7f43fe(void* self, unsigned) {
    return static_cast<save::SaveStorageBackend*>(self)->SignalReady();
}
int NFS_THISCALL Signal_7f71bf(void* self) {
    return static_cast<save::StoragePhaseNotifications*>(self)->Notify();
}
unsigned NFS_THISCALL Reset_7f5cf1(void* self) {
    return static_cast<save::SaveStorageBackend*>(self)->StopOperation();
}
}  // namespace nfs::net

NFS_BIND_CODE(0x007f43fe, nfs::net::Signal_7f43fe);
NFS_DIAGNOSTIC_CODE(0x007f43fe, nfs::net::Signal_7f43fe);
NFS_BIND_CODE(0x007f71bf, nfs::net::Signal_7f71bf);
NFS_DIAGNOSTIC_CODE(0x007f71bf, nfs::net::Signal_7f71bf);
NFS_BIND_CODE(0x007f5cf1, nfs::net::Reset_7f5cf1);
NFS_DIAGNOSTIC_CODE(0x007f5cf1, nfs::net::Reset_7f5cf1);

#include "game/frontend/widgets/fe_slider_widget.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"




namespace nfs::shape13 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The second argument is handed on three times: once to a method by address,
// once to a slot of the object's own table, and the last call takes nothing.
// The flag between them is set after the first call and before the second,
// which is the order the original wrote and the order kept here. The first
// argument is never read by anybody.
inline void NFS_THISCALL BeginAndNotify(void* self, void*, void* value) {
    static_cast<::nfs::frontend::FESliderWidget*>(self)->AcceptIfMatched(value);
    At<unsigned char>(self, 0x2a) = 1;
    (*reinterpret_cast<void(NFS_THISCALL**)(void*, void*)>(
        At<unsigned char*>(self, 0) + 0x38))(self, value);
    (*reinterpret_cast<void(NFS_THISCALL**)(void*)>(
        At<unsigned char*>(self, 0) + 0xc))(self);
}

}  // namespace nfs::shape13

namespace {

NFS_BIND_CODE(0x0050f8f0, nfs::shape13::BeginAndNotify);
NFS_DIAGNOSTIC_CODE(0x0050f8f0, nfs::shape13::BeginAndNotify);
NFS_BIND_CODE(0x0050f930, nfs::shape13::BeginAndNotify);
NFS_DIAGNOSTIC_CODE(0x0050f930, nfs::shape13::BeginAndNotify);

}  // namespace

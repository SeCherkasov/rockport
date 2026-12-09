#include "game/message/io_module.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"

// zMain.obj helpers next to init/mainhelpers.cpp.

namespace nfs::init {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00627A70, 8 bytes. Clears the byte at +0x00, then tail-jumps to
// 0x006279E0 with the same object. Thiscall, no stack words, bare `ret`
// (the callee's).
void NFS_THISCALL Reset_627a70(void* self) {
    auto* const module = static_cast<message::InputModule*>(self);
    module->SetEnabled(0);
    module->ClearDevices();
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627a70, nfs::init::Reset_627a70);
NFS_DIAGNOSTIC_CODE(0x00627a70, nfs::init::Reset_627a70);

#include "game/sim/cinematic_storage.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "core/field.h"
#include "game/frontend/packages/package_manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/frontend/legacy/cfeng.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PushModal, zFe.obj.

namespace nfs::sweep48 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x00542530 -- push a modal screen. ds:0x0091CAE4 counts how deep the stack
// already is and ds:0x0091CAE8 is the array it remembers the screens in; the
// screen is only recorded when the counter is not already positive with the
// flag at +4 clear, which is the case the original leaves alone.
// ---------------------------------------------------------------------
void NFS_THISCALL PushModal_542530(void* self, void* screen, void* first,
                                   void* second) {
    auto* const cfeng = static_cast<::nfs::frontend::cFEng*>(self);
    using MakeFn = void* NFS_THISCALL(void* self, void* screen, int kind,
                                      void* second);  // ret 0xc
    using Slot30Fn = void NFS_THISCALL(void* self);

    // The original reads the current manager before SetCurrentArgument rereads it.
    ::nfs::frontend::FEPackageManager::Current();
    ::nfs::frontend::FEPackageManager::SetCurrentArgument(
        reinterpret_cast<unsigned>(screen), reinterpret_cast<unsigned>(first));

    void* made = ::nfs::CodeAt<MakeFn>(0x005c4df0u)(At<void*>(self, 0x00),
                                                       screen, 0x69, second);
    At<unsigned char>(made, 0x18) = 1;
    At<unsigned char>(At<void*>(self, 0x00), 0x524c) = 1;

    if (::nfs::frontend::ReadModalPackageDepth() > 0 && cfeng->field_4 == 0) {
        cfeng->field_4 = 0;
        return;
    }

    cfeng->field_4 = 1;
    const int depth = ::nfs::frontend::ReadModalPackageDepth();
    void* watcher = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    reinterpret_cast<void**>(NFS_AT(bss_0091CAE8))[depth] = screen;
    ::nfs::frontend::ModalPackageDepthStorage() = static_cast<unsigned>(depth) + 1u;
    if (watcher != nullptr) {
        At<Slot30Fn*>(At<void*>(watcher, 0x00), 0x30)(watcher);
    }

    ::nfs::audio::SoundChannelFlags::Apply(
        1, 0x10, reinterpret_cast<const char*>(NFS_AT(rdata_0089CC18)));
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x00542530, nfs::sweep48::PushModal_542530);
NFS_DIAGNOSTIC_CODE(0x00542530, nfs::sweep48::PushModal_542530);

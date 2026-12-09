#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::shape3 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The sub-object at +0x5c carries its own vtable; slot four is called with one
// value fetched through the global and four constants around it.
template <unsigned Field, unsigned Second, unsigned Fourth, unsigned Fifth>
void NFS_THISCALL PlayWithGlobalCue(void* self) {
    unsigned cue = At<unsigned>(
        At<void*>(*reinterpret_cast<void**>(NFS_AT_INT(bss_0091CF90)), 0x10), Field);
    void* sub = static_cast<unsigned char*>(self) + 0x5c;
    void** vtable = *reinterpret_cast<void***>(sub);
    using Fn = void (NFS_THISCALL *)(void*, unsigned, unsigned, unsigned,
                                     unsigned, unsigned);
    reinterpret_cast<Fn>(vtable[4])(sub, Fifth, Fourth, Second, cue,
                                    0x43200000u);
}

// Five arguments come in and only the second is looked at: one value means the
// text is announced through the global, and every other value means nothing.
template <auto Text>
void NFS_STDCALL NotifyIfMagic(unsigned, unsigned key, unsigned, unsigned,
                               unsigned) {
    if (key != 0xc407210u) {
        return;
    }
    ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                     unsigned)>(
        *reinterpret_cast<void**>(NFS_AT_INT(publishedFrontendController)), Text.Address(), 0u, 0u, 0u);
}

}  // namespace nfs::shape3

namespace {

NFS_BIND_CODE(0x0050f250, nfs::shape3::PlayWithGlobalCue<0x5cu, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0050f250, nfs::shape3::PlayWithGlobalCue<0x5cu, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_BIND_CODE(0x0050f380, nfs::shape3::PlayWithGlobalCue<0x64u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0050f380, nfs::shape3::PlayWithGlobalCue<0x64u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_BIND_CODE(0x0050f4a0, nfs::shape3::PlayWithGlobalCue<0x50u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0050f4a0, nfs::shape3::PlayWithGlobalCue<0x50u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_BIND_CODE(0x0050f540, nfs::shape3::PlayWithGlobalCue<0x54u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0050f540, nfs::shape3::PlayWithGlobalCue<0x54u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_BIND_CODE(0x0050f5d0, nfs::shape3::PlayWithGlobalCue<0x58u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0050f5d0, nfs::shape3::PlayWithGlobalCue<0x58u, 0x3dcccccdu, 0x3f800000u, 0x0u>);
NFS_BIND_CODE(0x005262f0, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089CCA0)>);
NFS_DIAGNOSTIC_CODE(0x005262f0, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089CCA0)>);
NFS_BIND_CODE(0x00532080, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089D998)>);
NFS_DIAGNOSTIC_CODE(0x00532080, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089D998)>);
NFS_BIND_CODE(0x0053a500, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089DED4)>);
NFS_DIAGNOSTIC_CODE(0x0053a500, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089DED4)>);
NFS_BIND_CODE(0x0053a560, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089DEEC)>);
NFS_DIAGNOSTIC_CODE(0x0053a560, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089DEEC)>);
NFS_BIND_CODE(0x0053a640, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089D998)>);
NFS_DIAGNOSTIC_CODE(0x0053a640, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089D998)>);
NFS_BIND_CODE(0x0053cec0, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089DFF8)>);
NFS_DIAGNOSTIC_CODE(0x0053cec0, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089DFF8)>);
NFS_BIND_CODE(0x0053cf80, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089E024)>);
NFS_DIAGNOSTIC_CODE(0x0053cf80, nfs::shape3::NotifyIfMagic<NFS_COPY_LOCATION(rdata_0089E024)>);

}  // namespace

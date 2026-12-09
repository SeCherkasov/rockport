#include "game/frontend/screens/owned_dialog_session.h"
#include "game/string/string.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::frontend {
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* self);;
using feDialogConfig_feDialogConfigFn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// ShowDialog, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00598510, 115 bytes. Shows a formatted dialog: a dialog config on the
// frame (0x56c5e0, 0x240 bytes) gets its text formatted from the fourth
// argument and the argument list in the fifth (0x4643d0), the third
// argument at +0x200, the first two at +0x224 and +0x228, +0x22C and the
// byte +0x230 cleared, and is shown (0x5983c0), whose answer is kept in
// eax. Cdecl, five stack words, bare ret.
void* ShowDialog_598510(unsigned first, unsigned second, unsigned third,
                        const char* format, void* arguments) {
    using ConfigFn = void* NFS_THISCALL (void*);
    using FormatFn = int(char*, const char*, void*);
    using ShowFn = void*(void*);
    alignas(4) unsigned char config[0x240];
    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(config);
    ::nfs::Named<FormatFn>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(config), format,
                                  arguments);
    At<unsigned>(config, 0x200) = third;
    At<unsigned>(config, 0x22c) = 0;
    At<unsigned char>(config, 0x230) = 0;
    At<unsigned>(config, 0x224) = first;
    At<unsigned>(config, 0x228) = second;
    return ::nfs::frontend::OwnedDialogSession::ShowAs<ShowFn>(config);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00598620, 162 bytes. Shows a formatted two-button dialog: a dialog
// config on the frame (0x56c5e0, 0x240 bytes) gets its text formatted from
// the fourth argument and the argument list in the fifth (0x4643d0), the
// third argument at +0x200, buttons 0x417B2601 and 0x34DC1BEC at +0x204
// and +0x208, 0xB4EDEB6D at +0x21C, +0x220 cleared, the first two
// arguments at +0x224 and +0x228, 1 at +0x22C and the byte +0x230, and is
// shown (0x5983c0), whose answer is kept in eax.
// Cdecl, five stack words, bare ret.
void* ShowDialog_598620(unsigned first, unsigned second, unsigned third,
                        const char* format, void* arguments) {
    using ConfigFn = void NFS_THISCALL(void*);
    using FormatFn = int(char*, const char*, void*);
    using ShowFn = void*(void*);
    alignas(4) unsigned char config[0x240];
    ::nfs::Named<::nfs::frontend::feDialogConfig_feDialogConfigFn>(&::nfs::frontend::feDialogConfig_feDialogConfig)(config);
    ::nfs::Named<FormatFn>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(config), format,
                                  arguments);
    At<unsigned>(config, 0x200) = third;
    At<unsigned>(config, 0x22c) = 1;
    At<unsigned char>(config, 0x230) = 1;
    At<unsigned>(config, 0x204) = 0x417b2601u;
    At<unsigned>(config, 0x208) = 0x34dc1becu;
    At<unsigned>(config, 0x21c) = 0xb4edeb6du;
    At<unsigned>(config, 0x220) = 0;
    At<unsigned>(config, 0x224) = first;
    At<unsigned>(config, 0x228) = second;
    return ::nfs::frontend::OwnedDialogSession::ShowAs<ShowFn>(config);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598510, nfs::frontend::ShowDialog_598510);
NFS_DIAGNOSTIC_CODE(0x00598510, nfs::frontend::ShowDialog_598510);
NFS_BIND_CODE(0x00598620, nfs::frontend::ShowDialog_598620);
NFS_DIAGNOSTIC_CODE(0x00598620, nfs::frontend::ShowDialog_598620);
